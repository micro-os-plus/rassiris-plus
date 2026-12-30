/*
 * This file is part of the Felix C-256 simulator project.
 * Copyright (c) 2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

// ----------------------------------------------------------------------------

#include "cpu-support.h"
#include "felix/cpu.h"

#include <algorithm>
#include <optional>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The instructions on decimal numbers.
 * @details
 * The numbers are converted to binary integers, and the results back to
 * decimal.
 */

namespace felix
{
  namespace
  {
    /**
     * @brief An unsigned integer of 128 bits.
     * @details
     * It holds any decimal number of 31 digits, the longest one of the
     * machine (p. 203), and the sum of two such numbers. Both GCC and Clang
     * have it, as an extension.
     */
    __extension__ using uint128 = unsigned __int128;

    /**
     * @brief A decimal number.
     * @details
     * The sign is separate, because the machine distinguishes +0 from -0.
     */
    struct decimal_number
    {
      /**
       * @brief The absolute value.
       * @details
       * At most 31 digits, when it is read from the memory.
       */
      uint128 magnitude = 0;

      /**
       * @brief The sign.
       * @details
       * True for a negative number, including -0.
       */
      bool negative = false;
    };

    /**
     * @brief The place of a decimal number in the memory.
     * @details
     * The address is that of the leftmost byte (p. 202).
     */
    struct zone
    {
      /**
       * @brief The address of the leftmost byte, of 18 bits.
       * @details
       * Below 64 it stops the instruction.
       */
      std::uint32_t address;

      /**
       * @brief The length in bytes.
       * @details
       * From 1 to 16 for a packed number, and to 31 for a zoned one.
       */
      unsigned length;

      /**
       * @brief Tests if the zone starts in the registers.
       * @details
       * In this case the instruction stops before it does anything
       * (p. 203, 206, and 209).
       * @par Parameters
       *  None.
       * @return True if the address is below 64.
       */
      bool
      in_registers () const
      {
        return address < register_bytes;
      }

      /**
       * @brief Tests if the zone passes over the end of the memory.
       * @details
       * The next address is 0, a register, so the machine would stop in the
       * middle of the operation, with a result that the book does not give.
       * @par Parameters
       *  None.
       * @return True if the last byte is not in the memory.
       */
      bool
      crosses_end () const
      {
        return address + length > memory_size;
      }

      /**
       * @brief Gets the number of digits of a packed number.
       * @details
       * The last byte has one digit, and the sign.
       * @par Parameters
       *  None.
       * @return The number of digits, from 1 to 31.
       */
      unsigned
      packed_digits () const
      {
        return 2 * length - 1;
      }
    };

    /**
     * @brief Calculates a power of 10.
     * @details
     * The largest one that fits in 128 bits is 10 to the power 38.
     * @param [in] exponent The exponent, at most 38.
     * @return The power.
     */
    constexpr uint128
    power_of_10 (unsigned exponent)
    {
      uint128 value = 1;
      while (exponent-- > 0)
        value *= 10;
      return value;
    }

    /**
     * @brief Counts the digits of a number.
     * @details
     * The leading zeros are not counted.
     * @param [in] value The number.
     * @return The number of digits; 0 for the value 0.
     */
    constexpr unsigned
    count_digits (uint128 value)
    {
      unsigned count = 0;
      for (; value != 0; value /= 10)
        ++count;
      return count;
    }

    /**
     * @brief Interprets a sign.
     * @details
     * The table 3.9 (p. 202): A, C, E, and F are plus, B and D are minus.
     * @param [in] digit The hexadecimal digit.
     * @return True for minus, or nothing if the digit is not a sign.
     */
    constexpr std::optional<bool>
    negative_sign (unsigned digit)
    {
      if (digit < 10)
        return std::nullopt;
      return digit == 0xB || digit == 0xD;
    }

    /**
     * @brief Reads a packed number.
     * @details
     * Two digits in a byte; the last byte has a digit and the sign (p. 202).
     * @param [in] storage The memory.
     * @param [in] from The place of the number.
     * @return The number, or nothing if a digit or the sign is not valid.
     */
    std::optional<decimal_number>
    read_packed (const Storage& storage, const zone& from)
    {
      decimal_number number;
      for (unsigned i = 0; i < from.length; ++i)
        {
          const auto byte
              = static_cast<unsigned> (storage.read (from.address + i, 1));
          const unsigned high = byte >> 4;
          const unsigned low = byte & 15;
          if (high > 9)
            return std::nullopt;
          number.magnitude = number.magnitude * 10 + high;
          if (i + 1 < from.length)
            {
              if (low > 9)
                return std::nullopt;
              number.magnitude = number.magnitude * 10 + low;
              continue;
            }
          const auto negative = negative_sign (low);
          if (!negative)
            return std::nullopt;
          number.negative = *negative;
        }
      return number;
    }

    /**
     * @brief Reads a zoned number.
     * @details
     * One digit in a byte, in its right half. The left half of the last byte
     * is the sign; that of the others is ignored, as in the program of p. 51,
     * which simulates `PACK` (assumption A16).
     * @param [in] storage The memory.
     * @param [in] from The place of the number.
     * @return The number, or nothing if a digit or the sign is not valid.
     */
    std::optional<decimal_number>
    read_zoned (const Storage& storage, const zone& from)
    {
      decimal_number number;
      unsigned byte = 0;
      for (unsigned i = 0; i < from.length; ++i)
        {
          byte = static_cast<unsigned> (storage.read (from.address + i, 1));
          if ((byte & 15) > 9)
            return std::nullopt;
          number.magnitude = number.magnitude * 10 + (byte & 15);
        }
      const auto negative = negative_sign (byte >> 4);
      if (!negative)
        return std::nullopt;
      number.negative = *negative;
      return number;
    }

    /**
     * @brief Writes a packed number.
     * @details
     * The digits that do not fit are lost, and the places that remain at the
     * left are filled with zeros. The signs are always C and D (p. 202,
     * assumption A23).
     * @param [in, out] storage The memory.
     * @param [in] to The place of the number.
     * @param [in] number The number.
     * @par Returns
     *  Nothing.
     */
    void
    write_packed (Storage& storage, const zone& to, decimal_number number)
    {
      std::uint8_t bytes[16];
      auto next_digit = [&number]
        {
          const auto digit = static_cast<unsigned> (number.magnitude % 10);
          number.magnitude /= 10;
          return digit;
        };
      // The right half of the last byte is the sign, and that of the others
      // is a digit.
      unsigned right_half = number.negative ? 0xD : 0xC;
      for (unsigned i = to.length; i-- > 0;)
        {
          bytes[i]
              = static_cast<std::uint8_t> (next_digit () << 4 | right_half);
          right_half = next_digit ();
        }
      for (unsigned i = 0; i < to.length; ++i)
        storage.write (to.address + i, 1, bytes[i]);
    }

    /**
     * @brief Writes a zoned number.
     * @details
     * The left half of each byte is F, and that of the last one is the sign,
     * C or D (p. 202).
     * @param [in, out] storage The memory.
     * @param [in] to The place of the number.
     * @param [in] number The number.
     * @par Returns
     *  Nothing.
     */
    void
    write_zoned (Storage& storage, const zone& to, decimal_number number)
    {
      std::uint8_t bytes[32];
      for (unsigned i = to.length; i-- > 0; number.magnitude /= 10)
        {
          const unsigned left = i + 1 < to.length ? 0xF
                                : number.negative ? 0xD
                                                  : 0xC;
          bytes[i] = static_cast<std::uint8_t> (
              left << 4 | static_cast<unsigned> (number.magnitude % 10));
        }
      for (unsigned i = 0; i < to.length; ++i)
        storage.write (to.address + i, 1, bytes[i]);
    }

    /**
     * @brief Adds two numbers with their signs.
     * @details
     * The sign of a null sum is always plus (p. 210).
     * @param [in] x The first number.
     * @param [in] y The second number.
     * @return The sum.
     */
    decimal_number
    add_signed (const decimal_number& x, const decimal_number& y)
    {
      if (x.negative == y.negative)
        {
          const uint128 sum = x.magnitude + y.magnitude;
          return { sum, x.negative && sum != 0 };
        }
      if (x.magnitude == y.magnitude)
        return {};
      return x.magnitude > y.magnitude
                 ? decimal_number{ x.magnitude - y.magnitude, x.negative }
                 : decimal_number{ y.magnitude - x.magnitude, y.negative };
    }

    /**
     * @brief The message for a number with a digit or a sign that is wrong.
     * @details
     * It follows "the book does not define".
     */
    constexpr const char* bad_number = "a decimal number with a wrong digit "
                                       "or sign";
  } // namespace

  /**
   * @details
   * Figures 3.57 to 3.65. `C` is never changed. `S` is the sign of the
   * result, and it can be 1 for -0 (assumption A18); the callers for which a
   * null result is always positive give it as such. After an overflow, `Z` is
   * 0 even if the digits that remain are all 0. A trap follows if the mask
   * `DD` is 0.
   */
  StepResult
  Cpu::decimal_flags (bool zero, bool negative, bool overflow)
  {
    set_flag (flag::Z, zero && !overflow);
    set_flag (flag::S, negative);
    set_flag (flag::D, overflow);
    if (!overflow || masks.decimal)
      return {};
    return { Stop::trap, Trap::decimal_overflow, "decimal overflow" };
  }

  /**
   * @details
   * `PACK`, `UNPK`, `ZAD`, `ADD`, `SBD`, `CPD`, `MPD`, and `DVD`, p. 203 to
   * 214, and `LDDA`, p. 214. The first zone is at the calculated address,
   * with the length from the field Q; the second one is defined by
   * registers.
   *
   * The operands are read completely before the result is written, so they
   * may overlap; the program of p. 220 packs the numbers over themselves
   * (assumption A19). Nothing changes when a zone starts below 64
   * (assumption A20), and the zeros lost at the left are not an overflow
   * (assumption A17). `LDDA` clears the bits of the register that it does not
   * load (assumption A21).
   */
  StepResult
  Cpu::decimal (const Instruction& in, const Address& address)
  {
    if (in.indexed && !in.indirect)
      return undocumented (
          "a decimal instruction with a direct address and an index");

    const auto op = static_cast<Op> (in.code);
    const unsigned r = in.indirect ? in.r () : 0;
    const zone first{ address.a & address_mask, address.q ? address.q : 16 };
    if (op == Op::LDDA)
      {
        storage.set_reg (r, (address.q & 15) << 24 | first.address);
        return {};
      }

    const bool zoned = op == Op::PACK || op == Op::UNPK;
    if (zoned && (r & 1))
      return undocumented ("PACK and UNPK with an odd register");

    zone second{ storage.reg (r) & address_mask, 0 };
    if (zoned)
      {
        second.length = storage.reg (r + 1) & 31;
        if (second.length == 0)
          return {};
      }
    else
      {
        second.length = storage.reg (r) >> 24 & 15;
        if (second.length == 0)
          second.length = 16;
      }
    if (first.in_registers () || second.in_registers ())
      return {};
    if (first.crosses_end () || second.crosses_end ())
      return undocumented (
          "a decimal number that passes over the end of the memory");

    if (op == Op::PACK)
      {
        const auto number = read_zoned (storage, second);
        if (!number)
          return undocumented (bad_number);
        write_packed (storage, first, *number);
        return decimal_flags (number->magnitude == 0, number->negative,
                              count_digits (number->magnitude)
                                  > first.packed_digits ());
      }

    const auto x = read_packed (storage, first);
    if (!x)
      return undocumented (bad_number);
    if (op == Op::UNPK)
      {
        write_zoned (storage, second, *x);
        return decimal_flags (x->magnitude == 0, x->negative,
                              count_digits (x->magnitude) > second.length);
      }

    const unsigned capacity = second.packed_digits ();
    if (op == Op::ZAD)
      {
        write_packed (storage, second, *x);
        return decimal_flags (x->magnitude == 0, x->negative,
                              count_digits (x->magnitude) > capacity);
      }

    const auto y = read_packed (storage, second);
    if (!y)
      return undocumented (bad_number);

    switch (op)
      {
      case Op::ADD:
      case Op::SBD:
      case Op::CPD:
        {
          decimal_number term = *x;
          if (op != Op::ADD)
            term.negative = !term.negative;
          const decimal_number sum = add_signed (*y, term);
          const bool zero = sum.magnitude == 0;
          if (op == Op::CPD)
            return decimal_flags (zero, sum.negative, false);
          // If only zeros remain after an overflow, the stored sign is plus,
          // and the real one is only in S (p. 210).
          const uint128 kept = sum.magnitude % power_of_10 (capacity);
          write_packed (storage, second, { kept, sum.negative && kept != 0 });
          return decimal_flags (zero, sum.negative, kept != sum.magnitude);
        }
      case Op::MPD:
        {
          // The zeros at the left of the multiplicand must be at least as
          // many as the digits of the multiplier (p. 212). With one less, the
          // product may still fit, and the book is not clear.
          const unsigned digits
              = count_digits (x->magnitude) + count_digits (y->magnitude);
          if (digits > capacity)
            {
              const bool fits = y->magnitude == 0
                                || (digits == capacity + 1
                                    && x->magnitude * y->magnitude
                                           < power_of_10 (capacity));
              if (!fits)
                return decimal_flags (false, false, true);
              return undocumented (
                  "MPD with too few zeros before the multiplicand, when the "
                  "product fits");
            }
          const decimal_number product{ x->magnitude * y->magnitude,
                                        x->negative != y->negative };
          write_packed (storage, second, product);
          return decimal_flags (product.magnitude == 0, product.negative,
                                false);
        }
      default: // DVD
        {
          // The zone receives the quotient, and then the remainder, which has
          // the length of the divisor (p. 213).
          if (second.length <= first.length || x->magnitude == 0)
            return decimal_flags (false, false, true);
          const zone left{ second.address, second.length - first.length };
          const zone right{ second.address + left.length, first.length };
          const decimal_number quotient{ y->magnitude / x->magnitude,
                                         x->negative != y->negative };
          if (count_digits (quotient.magnitude) > left.packed_digits ())
            return decimal_flags (false, false, true);
          write_packed (storage, left, quotient);
          write_packed (storage, right,
                        { y->magnitude % x->magnitude, y->negative });
          return decimal_flags (quotient.magnitude == 0, quotient.negative,
                                false);
        }
      }
  }

  /**
   * @details
   * `SHD`, p. 207 to 209. The calculated address is not that of an operand:
   * its bit 21 is the direction, and its last 5 bits are the number of
   * digits (figure 3.59). The number is defined by one register, as the
   * second zone of the other decimal instructions.
   *
   * Figure 3.60 gives the flags for "the number to shift", but in all the
   * other cases they describe the result (p. 109). The two agree, unless a
   * shift to the right removes all the digits.
   */
  StepResult
  Cpu::decimal_shift (const Instruction& in, std::uint32_t a)
  {
    if (in.indexed && !in.indirect)
      return undocumented ("SHD with a direct address and an index");

    const std::uint32_t word = storage.reg (in.indirect ? in.r () : 0);
    const unsigned length = word >> 24 & 15;
    const zone place{ word & address_mask, length ? length : 16 };
    if (place.in_registers ())
      return undocumented ("SHD with a number in the registers");
    if (place.crosses_end ())
      return undocumented (
          "a decimal number that passes over the end of the memory");
    const auto number = read_packed (storage, place);
    if (!number)
      return undocumented (bad_number);

    const bool right = a >> 10 & 1;
    const unsigned capacity = place.packed_digits ();
    const unsigned count = std::min (a & 31, capacity);
    decimal_number shifted = *number;
    bool overflow = false;
    if (right)
      {
        shifted.magnitude /= power_of_10 (count);
        if (shifted.magnitude == 0 && number->magnitude != 0)
          return undocumented (
              "the flags of SHD when it removes all the digits");
      }
    else
      {
        const uint128 limit = power_of_10 (capacity - count);
        overflow = number->magnitude >= limit;
        shifted.magnitude = number->magnitude % limit * power_of_10 (count);
      }
    write_packed (storage, place, shifted);
    return decimal_flags (shifted.magnitude == 0, shifted.negative, overflow);
  }
} // namespace felix

// ----------------------------------------------------------------------------

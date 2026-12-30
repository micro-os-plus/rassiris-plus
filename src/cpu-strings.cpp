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

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The instructions on strings of characters.
 * @details
 * They are the member functions of `Cpu` for the section 3.5 of the book.
 */

namespace felix
{
  namespace
  {
    /**
     * @brief The string that an instruction processes.
     * @details
     * It is defined by a pair of registers, and its characters are taken
     * in the direction of the instruction (p. 169 and 170).
     */
    struct string_operand
    {
      /**
       * @brief The address of the first character processed.
       * @details
       * It is the right end of the string for the instructions that go to
       * the left. It has 18 bits.
       */
      std::uint32_t origin;

      /**
       * @brief The number of characters, from 0 to 65535.
       * @details
       * It is the right half of the second register.
       */
      std::uint32_t length;

      /**
       * @brief The direction, right to left when it is true.
       * @details
       * The even operation codes, whose mnemonics end with `L`, go to the
       * left.
       */
      bool left;

      /**
       * @brief Calculates the address after some characters.
       * @details
       * The result is cut to 18 bits, so the address that follows the end of
       * the memory is 0, a register, and stops the instruction.
       * @param [in] address The address from which to start.
       * @param [in] count The number of characters.
       * @return The address, in the direction of the string.
       */
      std::uint32_t
      advance (std::uint32_t address, std::uint32_t count) const
      {
        return (left ? address - count : address + count) & address_mask;
      }
    };

    /**
     * @brief Gets the string defined by a pair of registers.
     * @details
     * The left half of the second register must be 0; the caller verifies
     * it, because the book does not say what happens otherwise.
     * @param [in] storage The registers.
     * @param [in] r The number of the first register, which is even.
     * @param [in] code The operation code, which gives the direction.
     * @return The string.
     */
    string_operand
    string_in (const Storage& storage, unsigned r, unsigned code)
    {
      return { storage.reg (r) & address_mask, storage.reg (r + 1) & 0xFFFF,
               (code & 1) == 0 };
    }

    /**
     * @brief Tests if an address is that of a register.
     * @details
     * Such an address stops the instructions on strings (p. 169).
     * @param [in] address The address, of 18 bits.
     * @return True below 64.
     */
    constexpr bool
    is_register (std::uint32_t address)
    {
      return address < register_bytes;
    }
  } // namespace

  /**
   * @details
   * `MVSL`, `MVSR`, `CYBL`, and `CYBR`, p. 170 to 174. The characters are
   * moved one at a time. The machine moves two when the addresses have the
   * same parity, but the result is the same, even if the strings overlap.
   * `CYBL` and `CYBR` fill the string with the last byte of the calculated
   * address. The flags do not change.
   *
   * After an address below 64, the first register is unchanged, and the
   * second one has the number of the characters moved and that of the
   * remaining ones, as during the execution (figure 3.46, assumption A15).
   */
  StepResult
  Cpu::move_or_copy (const Instruction& in, std::uint32_t a)
  {
    const unsigned r = in.r ();
    if (r & 1)
      return undocumented ("a string instruction with an odd register");
    if (storage.reg (r + 1) >> 16)
      return undocumented (
          "a string instruction with a left half of R+1 that is not 0");

    const auto op = static_cast<Op> (in.code);
    const bool copy = op == Op::CYBL || op == Op::CYBR;
    const string_operand source = string_in (storage, r, in.code);
    const std::uint32_t length = source.length;
    if (length == 0)
      return {};

    for (std::uint32_t i = 0; i < length; ++i)
      {
        const std::uint32_t at = source.advance (source.origin, i);
        const std::uint32_t to = copy ? at : source.advance (a, i);
        if (is_register (at) || is_register (to))
          {
            if (i != 0)
              storage.set_reg (r + 1, i << 16 | (length - i));
            return {};
          }
        storage.write (to, 1, copy ? a : storage.read (at, 1));
      }
    storage.set_reg (r, source.advance (source.origin, length));
    storage.set_reg (r + 1, copy ? 0 : source.advance (a, length));
    return {};
  }

  /**
   * @details
   * `CPSL` and `CPSR`, p. 175 to 178. The comparison ends at the first
   * difference, but the first register advances with the whole length, as in
   * the example of p. 178. The second register receives the number of equal
   * characters. The flags are those of the last comparison of two characters,
   * also after an address below 64 (assumption A15).
   */
  StepResult
  Cpu::compare_strings (const Instruction& in, std::uint32_t a)
  {
    const unsigned r = in.r ();
    if (r & 1)
      return undocumented ("a string instruction with an odd register");
    if (storage.reg (r + 1) >> 16)
      return undocumented (
          "a string instruction with a left half of R+1 that is not 0");

    const string_operand first = string_in (storage, r, in.code);
    const std::uint32_t length = first.length;
    if (length == 0)
      return undocumented ("the comparison of two empty strings");

    std::uint32_t equal = 0;
    for (; equal < length; ++equal)
      {
        const std::uint32_t x = first.advance (first.origin, equal);
        const std::uint32_t y = first.advance (a, equal);
        if (is_register (x) || is_register (y))
          {
            if (equal != 0)
              storage.set_reg (r + 1, equal << 16 | (length - equal));
            return {};
          }
        compare_bytes (static_cast<std::uint32_t> (storage.read (x, 1)),
                       static_cast<std::uint32_t> (storage.read (y, 1)));
        if (!(flags_ & flag::Z))
          break;
      }
    storage.set_reg (r, first.advance (first.origin, length));
    storage.set_reg (r + 1, equal);
    return {};
  }

  /**
   * @details
   * `TRTL` and `TRTR`, p. 178 to 183. The string is always in `R0` and
   * `R1`. With the register 0, the characters are only tested; any other
   * register has the address of a translation table.
   *
   * The word at the calculated address has the parameters of figure 3.51.
   * When the test stops the instruction, the character that satisfied it
   * is processed only if the bit `F` is 1: it is translated, and counted.
   *
   * `D` is 1 when the test stopped the instruction before the last character;
   * `Z` and `C` are those of the last test (assumption A14). For an address
   * below 64, see the assumption A15.
   */
  StepResult
  Cpu::translate_and_test (const Instruction& in, std::uint32_t a)
  {
    const unsigned r = in.r ();
    if (r == 1)
      return undocumented ("a translation with the register 1");
    if (is_register (a & address_mask))
      return undocumented ("a translation with the parameters below 64");
    if (storage.reg (1) >> 16)
      return undocumented (
          "a string instruction with a left half of R1 that is not 0");

    const string_operand text = string_in (storage, 0, in.code);
    const std::uint32_t length = text.length;
    if (length == 0)
      return undocumented ("the test of an empty string");

    const auto parameters = static_cast<std::uint32_t> (storage.read (a, 4));
    auto bit = [parameters] (unsigned n)
      { return (parameters >> (31 - n) & 1) != 0; };
    const bool stop_if_equal = bit (4); // M1
    const bool stop_if_less = bit (7); // M4
    const bool give_stop_address = bit (12); // E
    const bool include_last = bit (13); // F
    const bool stop_if_false = bit (14); // G
    const bool test_translated = bit (15); // H
    const std::uint32_t mask = parameters >> 8 & 0xFF;
    const std::uint32_t criterion = parameters & 0xFF;
    const bool translate = r != 0;
    const std::uint32_t table = storage.reg (r);

    std::uint32_t done = 0; // The characters processed.
    bool stopped = false; // By the test, before the last character.
    for (bool found = false; !found && done < length;)
      {
        const std::uint32_t at = text.advance (text.origin, done);
        const auto character
            = is_register (at)
                  ? 0u
                  : static_cast<std::uint32_t> (storage.read (at, 1));
        const std::uint32_t entry = (table + character) & address_mask;
        if (is_register (at) || (translate && is_register (entry)))
          {
            if (done != 0)
              {
                storage.set_reg (1, done << 16 | (length - done));
                set_flag (flag::D, false);
              }
            return {};
          }
        const auto translated
            = translate ? static_cast<std::uint32_t> (storage.read (entry, 1))
                        : character;
        compare_bytes ((test_translated ? translated : character) & mask,
                       criterion & mask);
        const bool condition = ((flags_ & flag::Z) && stop_if_equal)
                               || ((flags_ & flag::C) && stop_if_less);
        found = condition != stop_if_false;
        stopped = found && done + 1 < length;
        if (found && !include_last)
          break;
        if (translate)
          storage.write (at, 1, translated);
        ++done;
      }
    set_flag (flag::D, stopped);
    storage.set_reg (0, give_stop_address ? text.advance (text.origin, done)
                                          : text.origin);
    storage.set_reg (1, give_stop_address ? length - done : done);
    return {};
  }
} // namespace felix

// ----------------------------------------------------------------------------

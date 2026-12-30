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

#include "constants.h"

#include "ebcdic.h"

#include <algorithm>
#include <bit>
#include <limits>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The conversion of the constants.
 * @details
 * The fractions are converted exactly, with integers of any length.
 */

namespace felix::assembler
{
  // --------------------------------------------------------------------------

  namespace
  {
    /**
     * @brief A natural number of any length.
     * @details
     * The conversion of the fractions must be exact, and the decimal exponent
     * can have two digits, so the standard types are too short.
     */
    class natural
    {
    public:
      /**
       * @brief Constructs a number from a small value.
       * @details
       * There are no leading zeros, so 0 has no digits.
       * @param [in] value The value.
       */
      explicit natural (std::uint32_t value = 0)
      {
        if (value)
          digits_.push_back (value);
      }

      /**
       * @brief Multiplies with a small number, and adds another one.
       * @details
       * It is enough to convert a decimal text.
       * @param [in] factor The factor.
       * @param [in] term The term.
       * @par Returns
       *  Nothing.
       */
      void
      multiply_add (std::uint32_t factor, std::uint32_t term)
      {
        std::uint64_t carry = term;
        for (std::uint32_t& digit : digits_)
          {
            carry += std::uint64_t{ digit } * factor;
            digit = static_cast<std::uint32_t> (carry);
            carry >>= 32;
          }
        if (carry)
          digits_.push_back (static_cast<std::uint32_t> (carry));
        trim ();
      }

      /**
       * @brief Multiplies with a power of 2.
       * @details
       * The digits are moved to the left.
       * @param [in] count The exponent.
       * @par Returns
       *  Nothing.
       */
      void
      shift_left (unsigned count)
      {
        for (; count >= 16; count -= 16)
          multiply_add (1u << 16, 0);
        multiply_add (1u << count, 0);
      }

      /**
       * @brief Counts the significant bits.
       * @details
       * The length of 0 is 0.
       * @par Parameters
       *  None.
       * @return The length of the number, in bits.
       */
      unsigned
      length () const
      {
        return digits_.empty () ? 0
                                : static_cast<unsigned> (
                                      32 * digits_.size ()
                                      - static_cast<unsigned> (
                                          std::countl_zero (digits_.back ())));
      }

      /**
       * @brief Gets a bit.
       * @details
       * The bits after the most significant one are 0.
       * @param [in] index The bit, where 0 is the least significant one.
       * @return The value of the bit.
       */
      bool
      bit (unsigned index) const
      {
        return index < length () && (digits_[index / 32] >> index % 32 & 1);
      }

      /**
       * @brief Gets the least significant part.
       * @details
       * The rest of the number is ignored.
       * @par Parameters
       *  None.
       * @return The last 64 bits.
       */
      std::uint64_t
      low () const
      {
        std::uint64_t value = 0;
        for (std::size_t i = std::min<std::size_t> (digits_.size (), 2); i--;)
          value = value << 32 | digits_[i];
        return value;
      }

      /**
       * @brief Tells whether a number is less than another one.
       * @details
       * Without leading zeros, the longer number is the greater one.
       * @param [in] other The number to compare with.
       * @retval true This number is less.
       * @retval false This number is equal or greater.
       */
      bool
      less (const natural& other) const
      {
        if (digits_.size () != other.digits_.size ())
          return digits_.size () < other.digits_.size ();
        return std::lexicographical_compare (
            digits_.rbegin (), digits_.rend (), other.digits_.rbegin (),
            other.digits_.rend ());
      }

      /**
       * @brief Subtracts a number that is not greater.
       * @details
       * The result is never negative.
       * @param [in] other The number to subtract.
       * @par Returns
       *  Nothing.
       */
      void
      subtract (const natural& other)
      {
        std::int64_t borrow = 0;
        for (std::size_t i = 0; i < digits_.size (); ++i)
          {
            std::int64_t digit = std::int64_t{ digits_[i] } - borrow;
            if (i < other.digits_.size ())
              digit -= other.digits_[i];
            borrow = digit < 0;
            digits_[i] = static_cast<std::uint32_t> (digit);
          }
        trim ();
      }

    private:
      /**
       * @brief Removes the leading zeros.
       * @details
       * The comparison depends on it.
       * @par Parameters
       *  None.
       * @par Returns
       *  Nothing.
       */
      void
      trim ()
      {
        while (!digits_.empty () && digits_.back () == 0)
          digits_.pop_back ();
      }

      /**
       * @brief The digits, in base 2^32.
       * @details
       * The least significant digit is the first one, and there are no leading
       * zeros.
       */
      std::vector<std::uint32_t> digits_;
    };

    /**
     * @brief Divides two numbers, and rounds the result to nearest.
     * @details
     * It calculates one bit at a time. A half is rounded up; see A6 in
     * `assumptions.h`.
     * @param [in] dividend The dividend.
     * @param [in] divisor The divisor, not 0.
     * @return The rounded quotient.
     */
    natural
    divide (const natural& dividend, const natural& divisor)
    {
      natural quotient;
      natural rest;
      for (unsigned i = dividend.length (); i--;)
        {
          rest.multiply_add (2, dividend.bit (i));
          const bool fits = !rest.less (divisor);
          if (fits)
            rest.subtract (divisor);
          quotient.multiply_add (2, fits);
        }
      rest.multiply_add (2, 0);
      if (!rest.less (divisor))
        quotient.multiply_add (1, 1);
      return quotient;
    }

    /**
     * @brief A decimal number with a fraction and exponents.
     * @details
     * The absolute value is `numerator / denominator`.
     */
    struct fraction
    {
      /**
       * @brief The number is negative.
       * @details
       * The numerator and the denominator have no sign.
       */
      bool negative = false;

      /**
       * @brief The numerator.
       * @details
       * It includes the positive decimal exponent.
       */
      natural numerator;

      /**
       * @brief The denominator.
       * @details
       * It includes the negative decimal exponent, and is never 0.
       */
      natural denominator{ 1 };

      /**
       * @brief The binary scale factor.
       * @details
       * It is the number after `B` in the constants `FX`, and is not included
       * in the numerator and in the denominator.
       */
      int scale = 0;
    };

    /**
     * @brief Tells whether a character is a decimal digit.
     * @details
     * The standard function depends on the locale.
     * @param [in] c The character.
     * @retval true It is a digit.
     * @retval false It is not a digit.
     */
    constexpr bool
    is_digit (char c)
    {
      return c >= '0' && c <= '9';
    }

    /**
     * @brief Reads an optional sign.
     * @details
     * The sign is removed from the text.
     * @param [in, out] text The text.
     * @retval true The sign was minus.
     * @retval false There was a plus, or no sign.
     */
    bool
    read_sign (std::string_view& text)
    {
      if (text.empty () || (text[0] != '-' && text[0] != '+'))
        return false;
      const bool negative = text[0] == '-';
      text.remove_prefix (1);
      return negative;
    }

    /**
     * @brief Reads the exponent, or the scale factor.
     * @details
     * It is an integer with one or two digits (p. 38), after a letter.
     * @param [in, out] text The text; what was read is removed.
     * @param [in] letter `E` or `B`.
     * @return The value, or 0 when the letter is not present.
     */
    int
    read_exponent (std::string_view& text, char letter)
    {
      if (text.empty () || text[0] != letter)
        return 0;
      text.remove_prefix (1);
      const bool negative = read_sign (text);
      int value = 0;
      std::size_t count = 0;
      for (; count < text.size () && is_digit (text[count]); ++count)
        if (count < 2)
          value = 10 * value + (text[count] - '0');
      if (count == 0 || count > 2)
        throw assembly_error (std::string{ "one or two digits must follow " }
                              + letter);
      text.remove_prefix (count);
      return negative ? -value : value;
    }

    /**
     * @brief Reads a number with a fraction.
     * @details
     * The form is mantissa, `E` and the exponent, `B` and the scale factor,
     * each with an optional sign.
     * @param [in] text The text.
     * @param [in] with_scale The scale factor is allowed.
     * @return The number.
     */
    fraction
    read_fraction (std::string_view text, bool with_scale)
    {
      fraction f;
      f.negative = read_sign (text);
      int decimals = 0;
      bool point = false;
      bool digits = false;
      while (!text.empty ()
             && (is_digit (text[0]) || (text[0] == '.' && !point)))
        {
          if (text[0] == '.')
            {
              point = true;
            }
          else
            {
              digits = true;
              decimals += point;
              f.numerator.multiply_add (
                  10, static_cast<std::uint32_t> (text[0] - '0'));
            }
          text.remove_prefix (1);
        }
      if (!digits)
        throw assembly_error ("the constant has no digits");
      int exponent = read_exponent (text, 'E') - decimals;
      if (with_scale)
        f.scale = read_exponent (text, 'B');
      if (!text.empty ())
        throw assembly_error ("unexpected characters in the constant");
      for (; exponent > 0; --exponent)
        f.numerator.multiply_add (10, 0);
      for (; exponent < 0; ++exponent)
        f.denominator.multiply_add (10, 0);
      return f;
    }

    /**
     * @brief Splits a number into bytes.
     * @details
     * The first byte is the most significant one.
     * @param [in] value The number.
     * @param [in] size How many bytes to return, at most 8.
     * @return The bytes.
     */
    std::vector<std::uint8_t>
    to_bytes (std::uint64_t value, std::size_t size)
    {
      std::vector<std::uint8_t> bytes (size);
      for (std::size_t i = size; i--; value >>= 8)
        bytes[i] = static_cast<std::uint8_t> (value);
      return bytes;
    }

    /**
     * @brief Converts a constant FX.
     * @details
     * The point is after the bit `B`, counted from the sign, which is the bit
     * 0. The integer part that does not fit is lost, as in the drawings of
     * p. 38 and 39.
     * @param [in] text The text.
     * @return The constant, on a word.
     */
    constant
    parse_fixed (std::string_view text)
    {
      fraction f = read_fraction (text, true);
      const int shift = 31 - f.scale;
      if (shift >= 0)
        f.numerator.shift_left (static_cast<unsigned> (shift));
      else
        f.denominator.shift_left (static_cast<unsigned> (-shift));
      const natural value = divide (f.numerator, f.denominator);

      constant c;
      c.type = constant_type::fixed;
      std::uint64_t word = value.low ();
      const bool minimum
          = f.negative && value.length () == 32 && word == 0x80000000;
      if (!minimum)
        {
          c.cut = value.length () > 31;
          word &= 0x7FFFFFFF;
        }
      c.bytes = to_bytes (f.negative ? 0 - word : word, 4);
      return c;
    }

    /**
     * @brief Converts a constant FS or FL.
     * @details
     * The base is 16, the characteristic is the exponent plus 64, and a
     * negative number is the complement of the positive one (p. 220 to 222).
     * @param [in] text The text.
     * @param [in] bits The length of the mantissa, 24 or 56 bits.
     * @return The constant, normalised, on one or two words.
     */
    constant
    parse_float (std::string_view text, unsigned bits)
    {
      const fraction f = read_fraction (text, false);
      constant c;
      c.type = bits == 24 ? constant_type::short_float
                          : constant_type::long_float;
      const std::size_t size = (bits + 8) / 8;
      if (f.numerator.length () == 0)
        {
          c.bytes.assign (size, 0);
          return c;
        }

      // The value is less than 16^exponent, and at least 16^(exponent - 1).
      auto below = [&f] (int exponent)
        {
          natural x = f.numerator;
          natural y = f.denominator;
          if (exponent >= 0)
            y.shift_left (static_cast<unsigned> (4 * exponent));
          else
            x.shift_left (static_cast<unsigned> (-4 * exponent));
          return x.less (y);
        };
      int exponent = (static_cast<int> (f.numerator.length ())
                      - static_cast<int> (f.denominator.length ()))
                     / 4;
      while (!below (exponent))
        ++exponent;
      while (below (exponent - 1))
        --exponent;

      natural x = f.numerator;
      natural y = f.denominator;
      const int shift = static_cast<int> (bits) - 4 * exponent;
      if (shift >= 0)
        x.shift_left (static_cast<unsigned> (shift));
      else
        y.shift_left (static_cast<unsigned> (-shift));
      std::uint64_t mantissa = divide (x, y).low ();
      if (mantissa >> bits)
        {
          mantissa >>= 4;
          ++exponent;
        }
      if (exponent < -64 || exponent > 63)
        throw assembly_error (
            "the floating point constant is too large or too small");
      const std::uint64_t value
          = static_cast<std::uint64_t> (exponent + 64) << bits | mantissa;
      c.bytes = to_bytes (f.negative ? 0 - value : value, size);
      return c;
    }

    /**
     * @brief Converts a constant I.
     * @details
     * The value is calculated on a double word (p. 35).
     * @param [in] text The digits, with an optional sign.
     * @return The constant.
     */
    constant
    parse_integer (std::string_view text)
    {
      constant c;
      c.negative = read_sign (text);
      natural value;
      for (const char digit : text)
        {
          if (!is_digit (digit))
            throw assembly_error ("a decimal digit is expected");
          value.multiply_add (10, static_cast<std::uint32_t> (digit - '0'));
        }
      if (text.empty ())
        throw assembly_error ("the constant has no digits");
      if (value.length () > 63)
        throw assembly_error ("the integer does not fit in a double word");
      c.bytes = to_bytes (value.low (), 8);
      c.has_length = false;
      return c;
    }

    /**
     * @brief Converts a constant X, S, or O.
     * @details
     * Each digit has a fixed number of bits, so the length is known: it is
     * also the length of a literal used by the string instructions.
     * @param [in] text The digits, at most 255 (p. 36).
     * @param [in] bits The bits of a digit, 4 or 3.
     * @return The constant.
     */
    constant
    parse_binary (std::string_view text, unsigned bits)
    {
      if (text.empty () || text.size () > 255)
        throw assembly_error ("the constant must have 1 to 255 digits");
      constant c;
      c.bytes.assign ((text.size () * bits + 7) / 8, 0);
      std::size_t position = 0;
      for (std::size_t i = text.size (); i--;)
        {
          const char digit = text[i];
          const unsigned value = is_digit (digit)
                                     ? static_cast<unsigned> (digit - '0')
                                 : digit >= 'A' && digit <= 'F'
                                     ? static_cast<unsigned> (digit - 'A' + 10)
                                     : 16u;
          if (value >> bits)
            throw assembly_error (bits == 4 ? "a hexadecimal digit is expected"
                                            : "an octal digit is expected");
          for (unsigned b = 0; b < bits; ++b, ++position)
            if (value >> b & 1)
              c.bytes[c.bytes.size () - 1 - position / 8]
                  |= static_cast<std::uint8_t> (1u << position % 8);
        }
      return c;
    }

    /**
     * @brief Converts a constant D.
     * @details
     * It has two digits in a byte, and the sign after the last digit: C for
     * plus, and D for minus (p. 37 and 202).
     * @param [in] text The digits, with the sign before or after them.
     * @return The constant.
     */
    constant
    parse_decimal (std::string_view text)
    {
      constant c;
      c.type = constant_type::decimal;
      const bool leading
          = !text.empty () && (text.front () == '-' || text.front () == '+');
      c.negative = read_sign (text);
      if (!leading && !text.empty ()
          && (text.back () == '-' || text.back () == '+'))
        {
          c.negative = text.back () == '-';
          text.remove_suffix (1);
        }
      if (text.empty () || text.size () > 31)
        throw assembly_error ("a decimal constant must have 1 to 31 digits");
      std::vector<unsigned> digits;
      if (text.size () % 2 == 0)
        digits.push_back (0);
      for (const char digit : text)
        {
          if (!is_digit (digit))
            throw assembly_error ("a decimal digit is expected");
          digits.push_back (static_cast<unsigned> (digit - '0'));
          // The other digits cannot bring it back in the range of a word.
          if (c.number <= std::numeric_limits<std::uint32_t>::max ())
            c.number = 10 * c.number + (digit - '0');
        }
      if (c.negative)
        c.number = -c.number;
      digits.push_back (c.negative ? 0xD : 0xC);
      for (std::size_t i = 0; i < digits.size (); i += 2)
        c.bytes.push_back (
            static_cast<std::uint8_t> (digits[i] << 4 | digits[i + 1]));
      return c;
    }
  } // namespace

  // --------------------------------------------------------------------------

  /**
   * @details
   * The indicator S is a synonym of X, and the sign of the constants X, S,
   * and O is not in the text (p. 36).
   */
  constant
  parse_constant (std::string_view indicator, std::string_view text)
  {
    if (indicator == "I")
      return parse_integer (text);
    if (indicator == "X" || indicator == "S")
      return parse_binary (text, 4);
    if (indicator == "O")
      return parse_binary (text, 3);
    if (indicator == "D")
      return parse_decimal (text);
    if (indicator == "FX")
      return parse_fixed (text);
    if (indicator == "FS")
      return parse_float (text, 24);
    if (indicator == "FL")
      return parse_float (text, 56);
    if (!indicator.empty () && indicator != "C")
      throw assembly_error ("unknown type of constant: "
                            + std::string{ indicator });

    if (text.empty () || text.size () > 256)
      throw assembly_error ("a text must have 1 to 256 characters");
    constant c;
    c.type = constant_type::character;
    for (const char character : text)
      {
        const auto code = to_ebcdic (character);
        if (!code)
          throw assembly_error ("a character has no code in EBCDIC");
        c.bytes.push_back (*code);
      }
    return c;
  }

  /**
   * @details
   * The expressions are calculated on words, in two's complement (p. 45). The
   * bits of a word are accepted for the positive integers, so `X'FFFFFFFF'`
   * is -1, but a negative integer cannot be less than -2^31. A text of at most
   * 4 characters is also used as a number, as in `LD1I,0 '0'` (p. 51).
   */
  std::int32_t
  to_number (const constant& c)
  {
    switch (c.type)
      {
      case constant_type::integer:
      case constant_type::character:
        {
          std::uint64_t value = 0;
          for (const std::uint8_t byte : c.bytes)
            {
              value = value << 8 | byte;
              if (value > 0xFFFFFFFF)
                throw assembly_error ("the constant does not fit in a word");
            }
          // Without a sign, all the bits of a word are accepted.
          if (c.negative && value > 0x80000000)
            throw assembly_error ("the constant does not fit in a word");
          return static_cast<std::int32_t> (
              static_cast<std::uint32_t> (c.negative ? 0 - value : value));
        }
      case constant_type::decimal:
        if (c.number > std::numeric_limits<std::int32_t>::max ()
            || c.number < std::numeric_limits<std::int32_t>::min ())
          throw assembly_error ("the constant does not fit in a word");
        return static_cast<std::int32_t> (c.number);
      case constant_type::fixed:
      case constant_type::short_float:
      case constant_type::long_float:
        break;
      }
    throw assembly_error (
        "the book does not define the value of FX, FS, and FL in expressions");
  }

  /**
   * @details
   * The value is at the right of the zone. An integer is extended with its
   * sign, and the others with zeros; a value that is too long loses its left
   * part (p. 35, 54, and 55). The constants FX and FS need a word, and FL a
   * double word (p. 54).
   */
  std::vector<std::uint8_t>
  represent (const constant& c, std::size_t size, bool& cut)
  {
    const bool real = c.type == constant_type::fixed
                      || c.type == constant_type::short_float
                      || c.type == constant_type::long_float;
    if (real && size != c.bytes.size ())
      throw assembly_error (c.type == constant_type::long_float
                                ? "a constant FL needs a double word"
                                : "a constant FX or FS needs a word");

    std::vector<std::uint8_t> zone (size, 0);
    const std::size_t kept = std::min (size, c.bytes.size ());
    std::copy_n (c.bytes.end () - static_cast<std::ptrdiff_t> (kept), kept,
                 zone.end () - static_cast<std::ptrdiff_t> (kept));
    cut = c.cut
          || std::any_of (c.bytes.begin (),
                          c.bytes.end () - static_cast<std::ptrdiff_t> (kept),
                          [] (std::uint8_t byte) { return byte != 0; });

    if (c.type == constant_type::integer && c.negative)
      {
        unsigned carry = 1;
        bool zero = true;
        for (std::size_t i = size; i--;)
          {
            zero = zero && zone[i] == 0;
            carry += static_cast<std::uint8_t> (~zone[i]);
            zone[i] = static_cast<std::uint8_t> (carry);
            carry >>= 8;
          }
        cut = cut || (!zero && !(zone[0] & 0x80));
      }
    return zone;
  }

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

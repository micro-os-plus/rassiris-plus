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

#ifndef FELIX_SRC_CONSTANTS_H_
#define FELIX_SRC_CONSTANTS_H_

// ----------------------------------------------------------------------------

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The constants of the ASSIRIS language.
 * @details
 * It is private to the library.
 */

namespace felix::assembler
{
  // --------------------------------------------------------------------------

  /**
   * @brief A mistake in the source text.
   * @details
   * It is thrown while a statement is analysed, and becomes a message with
   * the number of the line. It never leaves the assembler.
   */
  class assembly_error : public std::runtime_error
  {
  public:
    using std::runtime_error::runtime_error;
  };

  /**
   * @brief The types of the constants with an own value (p. 34 to 40).
   * @details
   * The address constants are not included, since their value depends on the
   * identifiers.
   */
  enum class constant_type : std::uint8_t
  {
    /** `I'-320'`, or `320`; also O, X, and S, with the sign outside. */
    integer,
    /** `D'1376-'`, packed decimal. */
    decimal,
    /** `FX'2.75B2'`, a fraction on one word. */
    fixed,
    /** `FS'3.14'`, floating point on one word. */
    short_float,
    /** `FL'3.14'`, floating point on two words. */
    long_float,
    /** `C'TEXT'`, or `'TEXT'`. */
    character,
  };

  /**
   * @brief The value of a constant.
   * @details
   * An integer is kept as sign and magnitude, since the length of its zone
   * depends on where it is used; the others have their final representation.
   */
  struct constant
  {
    /**
     * @brief The type of the constant.
     * @details
     * It decides how the constant is represented in a zone.
     */
    constant_type type = constant_type::integer;

    /**
     * @brief The number is negative.
     * @details
     * It is set for the integers and for the decimal constants. Only the
     * integers need it, since the other representations include the sign.
     */
    bool negative = false;

    /**
     * @brief The number of bytes follows from the text.
     * @details
     * It is false for the constants `I`, whose length depends on where they
     * are used.
     */
    bool has_length = true;

    /**
     * @brief The content, in the order of the memory.
     * @details
     * It is the magnitude of an integer, or the final representation of the
     * other constants.
     */
    std::vector<std::uint8_t> bytes;

    /**
     * @brief The value of a decimal constant.
     * @details
     * It is 0 for the other types. When the value does not fit in a word, it
     * is only a number that does not fit either.
     */
    std::int64_t number = 0;

    /**
     * @brief The value was too large for the representation.
     * @details
     * It can be true only for the constants `FX`, whose integer part was cut.
     */
    bool cut = false;
  };

  /**
   * @brief Converts the text of a constant.
   * @param [in] indicator The letters before the apostrophe; without them,
   *  the constant is of type C.
   * @param [in] text The characters between the apostrophes.
   * @return The value.
   * @throws assembly_error The text is not valid for this type.
   */
  constant
  parse_constant (std::string_view indicator, std::string_view text);

  /**
   * @brief Gets the number that a constant has in an expression.
   * @param [in] c The constant.
   * @return The value.
   * @throws assembly_error The value does not fit in a word, or the book does
   *  not define it.
   */
  std::int32_t
  to_number (const constant& c);

  /**
   * @brief Represents a constant in a zone of the memory.
   * @param [in] c The constant.
   * @param [in] size The length of the zone, in bytes.
   * @param [out] cut True if a significant part was lost, and false otherwise.
   * @return The content of the zone.
   * @throws assembly_error The type needs a zone with another length.
   */
  std::vector<std::uint8_t>
  represent (const constant& c, std::size_t size, bool& cut);

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

#endif // FELIX_SRC_CONSTANTS_H_

// ----------------------------------------------------------------------------

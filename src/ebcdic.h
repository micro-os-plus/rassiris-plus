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

#ifndef FELIX_SRC_EBCDIC_H_
#define FELIX_SRC_EBCDIC_H_

// ----------------------------------------------------------------------------

#include <cstdint>
#include <optional>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The character code of the machine.
 * @details
 * It is private to the library.
 */

namespace felix::assembler
{
  // --------------------------------------------------------------------------

  /**
   * @brief Converts a character to EBCDIC.
   * @param [in] c A character, in ISO 8859-1.
   * @return The code, or nothing when the table does not have the character.
   */
  std::optional<std::uint8_t>
  to_ebcdic (char c);

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

#endif // FELIX_SRC_EBCDIC_H_

// ----------------------------------------------------------------------------

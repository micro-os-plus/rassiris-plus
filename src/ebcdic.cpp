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

#include "ebcdic.h"

#include <string_view>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The table of the character code.
 * @details
 * The characters without a code in the book are not accepted.
 */

namespace felix::assembler
{
  // --------------------------------------------------------------------------

  /**
   * @details
   * It uses the table of annex 2 (p. 331), as a list of groups of characters
   * with consecutive codes. The table prints a vertical bar both at 4F and at
   * 5A; the second is considered to be the exclamation mark (assumption A13).
   */
  std::optional<std::uint8_t>
  to_ebcdic (char c)
  {
    // Characters with consecutive codes, and the code of the first one.
    struct run
    {
      std::uint8_t first;
      std::string_view characters;
    };
    static constexpr run runs[]{
      { 0x40, " " },         { 0x4A, "\xA2.<(+|" },  { 0x50, "&" },
      { 0x5A, "!$*);\xAC" }, { 0x60, "-/" },         { 0x6B, ",%_>?" },
      { 0x7A, ":#@'=\"" },   { 0x81, "abcdefghi" },  { 0x91, "jklmnopqr" },
      { 0xA2, "stuvwxyz" },  { 0xC1, "ABCDEFGHI" },  { 0xD1, "JKLMNOPQR" },
      { 0xE2, "STUVWXYZ" },  { 0xF0, "0123456789" },
    };
    for (const run& r : runs)
      if (const auto at = r.characters.find (c); at != std::string_view::npos)
        return static_cast<std::uint8_t> (r.first + at);
    return std::nullopt;
  }

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

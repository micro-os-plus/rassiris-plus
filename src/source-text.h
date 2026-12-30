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

#ifndef FELIX_SRC_SOURCE_TEXT_H_
#define FELIX_SRC_SOURCE_TEXT_H_

// ----------------------------------------------------------------------------

#include "felix/assembler.h"

#include <string>
#include <string_view>
#include <vector>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The statements of a source text.
 * @details
 * It is private to the library.
 */

namespace felix::assembler
{
  // --------------------------------------------------------------------------

  /**
   * @brief A statement of the source text, with its continuation lines.
   * @details
   * The zones are in ISO 8859-1, with one byte for each column; a character
   * outside this set is replaced by the control character 1A.
   */
  struct statement
  {
    /**
     * @brief The number of the first line.
     * @details
     * The first line of the source is 1.
     */
    unsigned line = 0;

    /**
     * @brief The original lines, for the listing.
     * @details
     * They are not converted, but the blanks at their end are removed.
     */
    std::vector<std::string> lines;

    /**
     * @brief It is a comment line, or an empty line.
     * @details
     * The zones are then empty.
     */
    bool comment = false;

    /**
     * @brief The label.
     * @details
     * It is empty when the column 1 is a blank.
     */
    std::string label;

    /**
     * @brief The command zone.
     * @details
     * It includes the parameters; see `name()`.
     */
    std::string command;

    /**
     * @brief The argument zone.
     * @details
     * It is also empty when there are more than 15 blanks after the command
     * (p. 49).
     */
    std::string argument;

    /**
     * @brief The problems of the format.
     * @details
     * They are reported when the statement is processed.
     */
    std::vector<message> problems;

    /**
     * @brief Gets the command without its parameters.
     * @par Parameters
     *  None.
     * @return The mnemonic, or the name of the directive.
     */
    std::string
    name () const;
  };

  /**
   * @brief Divides a source text into statements.
   * @param [in] source The text, encoded as UTF-8.
   * @return The statements, in order.
   */
  std::vector<statement>
  read_source (std::string_view source);

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

#endif // FELIX_SRC_SOURCE_TEXT_H_

// ----------------------------------------------------------------------------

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

#ifndef FELIX_TESTS_ASSEMBLER_SUPPORT_H_
#define FELIX_TESTS_ASSEMBLER_SUPPORT_H_

// ----------------------------------------------------------------------------

#include "felix/assembler.h"
#include "support.h"

#include <string>
#include <string_view>

// ----------------------------------------------------------------------------

namespace felix::tests
{
  // Assembles the statements, between CSECT and END.
  assembler::object
  assemble_lines (std::string_view lines,
                  const assembler::options& options = {});

  // The content of a module, in hexadecimal, without the parts that were not
  // generated.
  std::string
  content (const assembler::object& object, std::size_t module = 0);

  // The messages, separated by `; `, each with the number of its line.
  std::string
  messages (const assembler::object& object);

  // Assembles the statements, which must be valid, and checks the content.
  void
  expect_content (mt::test_case& t, std::string_view lines,
                  std::string_view expected,
                  const location& sl = location::current ());

  // Assembles the statements, and checks that the first message is an error
  // with this text; one more message can only be a consequence.
  void
  expect_error (mt::test_case& t, std::string_view lines,
                std::string_view expected,
                const location& sl = location::current ());

  // A statement with an argument of any length, on several cards.
  std::string
  long_statement (std::string_view command, std::string_view argument);

  // The value of an identifier; the test stops if it is not defined.
  std::int32_t
  value_of (mt::test_case& t, const assembler::object& object,
            std::string_view name, const location& sl = location::current ());
} // namespace felix::tests

// ----------------------------------------------------------------------------

#endif // FELIX_TESTS_ASSEMBLER_SUPPORT_H_

// ----------------------------------------------------------------------------

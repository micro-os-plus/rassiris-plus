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

#include "assembler-support.h"

#include <algorithm>
#include <cstdio>

// ----------------------------------------------------------------------------

namespace felix::tests
{
  assembler::object
  assemble_lines (std::string_view lines, const assembler::options& options)
  {
    std::string source = " CSECT\n";
    source += lines;
    source += "\n END\n";
    return assembler::assemble (source, options);
  }

  std::string
  content (const assembler::object& object, std::size_t module)
  {
    std::string text;
    if (module >= object.modules.size ())
      return "no module";
    const assembler::module& m = object.modules[module];
    for (const assembler::extent& e : m.extents)
      for (std::uint32_t i = e.begin; i < e.end; ++i)
        {
          char digits[3];
          std::snprintf (digits, sizeof (digits), "%02X", m.text[i]);
          text += digits;
        }
    return text;
  }

  std::string
  messages (const assembler::object& object)
  {
    std::string text;
    for (const assembler::message& m : object.messages)
      {
        if (!text.empty ())
          text += "; ";
        text += std::to_string (m.line) + ": " + m.text;
      }
    return text;
  }

  void
  expect_content (mt::test_case& t, std::string_view lines,
                  std::string_view expected, const location& sl)
  {
    const assembler::object object = assemble_lines (lines);
    t.expect (object.succeeded (), sl) << lines << messages (object);
    t.expect (mt::eq (content (object), expected), sl) << lines;
  }

  void
  expect_error (mt::test_case& t, std::string_view lines,
                std::string_view expected, const location& sl)
  {
    const assembler::object object = assemble_lines (lines);
    t.expect (!object.succeeded (), sl) << lines << "must have an error";
    const auto first
        = std::find_if (object.messages.begin (), object.messages.end (),
                        [] (const assembler::message& m)
      { return m.level == assembler::severity::error; });
    t.expect (
        mt::eq (first == object.messages.end () ? "" : first->text, expected),
        sl)
        << lines;
  }

  std::string
  long_statement (std::string_view command, std::string_view argument)
  {
    // The argument uses the columns 22 to 71 of each card.
    constexpr std::size_t columns = 50;
    std::string text = "         ";
    text += command;
    text.resize (21, ' ');
    for (; argument.size () > columns; argument.remove_prefix (columns))
      {
        text += argument.substr (0, columns);
        text += "*\n";
        text.append (21, ' ');
      }
    return text += argument;
  }

  std::int32_t
  value_of (mt::test_case& t, const assembler::object& object,
            std::string_view name, const location& sl)
  {
    const auto it = std::find_if (
        object.symbols.begin (), object.symbols.end (),
        [&] (const assembler::symbol& s) { return s.name == name; });
    t.require (it != object.symbols.end (), sl)
        << name << "is defined" << messages (object);
    return it->value;
  }
} // namespace felix::tests

// ----------------------------------------------------------------------------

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

#include "felix/assembler.h"
#include "felix/loader.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The command line of the ASSIRIS assembler.
 * @details
 * It assembles a source file, shows the messages and the listing, and writes
 * the program, ready to be executed, in the format of `felix-hex`.
 */

namespace
{
  // --------------------------------------------------------------------------

  /**
   * @brief The exit code when the source or the program is not valid.
   * @details
   * The source has errors, or the program cannot be loaded.
   */
  constexpr int exit_errors = 1;

  /**
   * @brief The exit code when the assembler cannot do its work.
   * @details
   * The command is not valid, or a file cannot be read or written.
   */
  constexpr int exit_usage = 2;

  /**
   * @brief Shows a message, and terminates the program.
   * @details
   * It is used for the problems not related to the source text.
   * @param [in] message The message.
   * @param [in] code The exit code.
   * @par Returns
   *  Does not return.
   */
  [[noreturn]] void
  fail (const std::string& message, int code = exit_usage)
  {
    std::cerr << "assiris: " << message << "\n";
    std::exit (code);
  }

  /**
   * @brief Formats a number in hexadecimal.
   * @details
   * It has leading zeros, up to the number of digits.
   * @param [in] value The number.
   * @param [in] digits The minimum number of digits.
   * @return The text.
   */
  std::string
  hex (std::uint32_t value, int digits)
  {
    char text[16];
    std::snprintf (text, sizeof text, "%0*X", digits, value);
    return text;
  }

  /**
   * @brief Writes a loaded program in the format of `felix-hex`.
   * @details
   * It writes the registers 14 and 15, the segment table, and the generated
   * words. The bytes of a word that were not generated are 0.
   * @param [in, out] out The destination.
   * @param [in] cpu The processor with the program.
   * @param [in] m The module.
   * @param [in] where The addresses.
   * @param [in] end The address where the execution must stop.
   * @par Returns
   *  Nothing.
   */
  void
  write_program (std::ostream& out, const felix::Cpu& cpu,
                 const felix::assembler::module& m,
                 const felix::loaded_program& where, std::uint32_t end)
  {
    const auto word = [&] (std::uint32_t address)
      {
        return hex (static_cast<std::uint32_t> (cpu.storage.read (address, 4)),
                    8);
      };
    out << "P=" << hex (where.start, 1) << " END=" << hex (end, 1) << "\n"
        << "@38 " << hex (cpu.storage.reg (14), 8) << " ; R14, the segment\n"
        << "@3C " << hex (cpu.storage.reg (15), 8)
        << " ; R15, the segment table\n"
        << "@" << hex (where.table, 1) << " " << word (where.table) << " "
        << word (where.table + 4) << " ; the segment table\n";
    std::uint32_t next = 0;
    for (const auto& e : m.extents)
      {
        std::uint32_t address = (where.segment + e.begin) & ~3u;
        if (address < next)
          address = next;
        else if (address != next || next == 0)
          out << "@" << hex (address, 1) << "\n";
        for (; address < where.segment + e.end; address += 4)
          out << word (address) << " ; " << hex (address, 1) << "\n";
        next = address;
      }
  }

  // --------------------------------------------------------------------------
} // namespace

// ----------------------------------------------------------------------------

/**
 * @brief The main function.
 * @details
 * The exit code is 0 for success, 1 when the source has errors or the program
 * cannot be loaded, and 2 when the command is not valid, or when a file cannot
 * be read or written.
 * @param [in] argc The number of arguments.
 * @param [in] argv The arguments.
 * @return The exit code.
 */
int
main (int argc, char* argv[])
{
  using namespace felix;

  const std::string usage
      = "usage: assiris [-l] [-a] [-b register] [-e identifier] "
        "[-o program.hex] source.asm";
  assembler::options options;
  bool listing = false;
  std::string source_path;
  std::string output_path;
  std::string end_name;
  for (int i = 1; i < argc; ++i)
    {
      const std::string argument = argv[i];
      const bool more = i + 1 < argc;
      if (argument == "-l")
        listing = true;
      else if (argument == "-a")
        options.absolute = true;
      else if (argument == "-b" && more)
        options.base
            = static_cast<unsigned> (std::strtoul (argv[++i], nullptr, 10));
      else if (argument == "-e" && more)
        end_name = argv[++i];
      else if (argument == "-o" && more)
        output_path = argv[++i];
      else if (source_path.empty () && argument[0] != '-')
        source_path = argument;
      else
        fail (usage);
    }
  if (source_path.empty ())
    fail (usage);
  if (options.base < 9 || options.base > 15)
    fail ("the base register must be from 9 to 15");

  std::ifstream input (source_path);
  if (!input)
    fail ("cannot open " + source_path);
  std::ostringstream source;
  source << input.rdbuf ();

  const assembler::object object
      = assembler::assemble (source.str (), options);
  if (listing)
    std::cout << object.listing;
  for (const auto& m : object.messages)
    std::cerr << source_path << ":" << m.line << ": "
              << (m.level == assembler::severity::error ? "error: "
                                                        : "warning: ")
              << m.text << "\n";
  if (!object.succeeded ())
    return exit_errors;
  if (output_path.empty ())
    return 0;

  Cpu cpu;
  const loaded_program program = load (object, cpu);
  if (!program.message.empty ())
    fail (program.message, exit_errors);

  std::uint32_t end = program.end;
  if (!end_name.empty ())
    {
      std::optional<std::uint32_t> address;
      for (const auto& s : object.symbols)
        if (s.name == end_name && s.module >= 0)
          address = program.segment + static_cast<std::uint32_t> (s.value);
      if (!address)
        fail ("the identifier " + end_name + " is not an address",
              exit_errors);
      end = *address;
    }

  std::ofstream output (output_path);
  output << "; Assembled from " << source_path << "\n";
  write_program (output, cpu, object.modules[0], program, end);
  if (!output)
    fail ("cannot write " + output_path);
  return 0;
}

// ----------------------------------------------------------------------------

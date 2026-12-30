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

#ifndef FELIX_TESTS_SUPPORT_H_
#define FELIX_TESTS_SUPPORT_H_

// ----------------------------------------------------------------------------

#include "felix/cpu.h"

#include <micro-os-plus/micro-test-plus.h>

#include <cstdint>
#include <initializer_list>
#include <set>
#include <string_view>

// ----------------------------------------------------------------------------

namespace mt = micro_os_plus::micro_test_plus;

extern mt::runner tr;

namespace felix::tests
{
  using location = mt::reflection::source_location;

  // The programs start at `program`, and register 14 is the base register of
  // the operands, which start at `data`.
  inline constexpr std::uint32_t program = 0x1000;
  inline constexpr std::uint32_t data = 0x1400;

  // The argument field of an instruction, `*Rb.D,X`.
  struct argument
  {
    std::uint32_t d = 0;
    unsigned base = 0; // The register number, 9 to 15, or 0 for none.
    int index = -1; // The register number, or -1 for none.
    bool indirect = false;
  };

  // `d,index`, with no base register.
  constexpr argument
  lit (std::uint32_t d, int index = -1)
  {
    return { d, 0, index, false };
  }

  // `14.offset,index`, an operand in the data area.
  constexpr argument
  at (std::uint32_t offset, int index = -1)
  {
    return { offset, 14, index, false };
  }

  // The same argument, with indirect addressing.
  constexpr argument
  indirect (argument a)
  {
    a.indirect = true;
    return a;
  }

  // Builds an instruction word.
  std::uint32_t
  code (Op op, unsigned q, argument a);

  // A processor with P at `program`, where the words are stored, R14 set to
  // `data`, and the binary overflow trap disabled.
  Cpu
  machine (std::initializer_list<std::uint32_t> words = {});

  void
  put (Cpu& cpu, std::uint32_t address,
       std::initializer_list<std::uint32_t> words);

  void
  put_half (Cpu& cpu, std::uint32_t address, std::uint32_t value);

  // Stores bytes, written in hexadecimal, for example "F1F2C3".
  void
  put_bytes (Cpu& cpu, std::uint32_t address, std::string_view digits);

  std::uint32_t
  reg (const Cpu& cpu, unsigned r);

  // An operand in the data area.
  std::uint64_t
  mem (const Cpu& cpu, std::uint32_t offset, unsigned size);

  // Executes one word, placed at `program`; it may stop.
  StepResult
  attempt (Cpu& cpu, std::uint32_t word);

  // Executes one word, which must complete.
  void
  run_one (mt::test_case& t, Cpu& cpu, std::uint32_t word,
           const location& sl = location::current ());

  // Executes one word, which must complete, and checks the flags, written as
  // in the book: Z, S, D, C, with N for unchanged.
  void
  step (mt::test_case& t, Cpu& cpu, std::uint32_t word, std::string_view flags,
        const location& sl = location::current ());

  // Runs the first `length` words from `program` to their end.
  void
  run_all (mt::test_case& t, Cpu& cpu, std::size_t length,
           const location& sl = location::current ());

  // Checks a value, and reports it in hexadecimal, as in the book.
  void
  expect_hex (mt::test_case& t, std::uint64_t actual, std::uint64_t expected,
              std::string_view what,
              const location& sl = location::current ());

  // Checks the bytes at an address, written in hexadecimal.
  void
  expect_bytes (mt::test_case& t, const Cpu& cpu, std::uint32_t address,
                std::string_view digits,
                const location& sl = location::current ());

  // Executes one word, which the book does not define; nothing may change.
  void
  expect_undocumented (mt::test_case& t, Cpu& cpu, std::uint32_t word,
                       std::string_view what,
                       const location& sl = location::current ());

  // The operation codes that the tests executed to completion on the
  // processors created by `machine()`.
  std::set<unsigned>&
  completed_codes ();
} // namespace felix::tests

// ----------------------------------------------------------------------------

#endif // FELIX_TESTS_SUPPORT_H_

// ----------------------------------------------------------------------------

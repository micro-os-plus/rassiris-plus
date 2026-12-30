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

#include "support.h"

#include <cstdio>
#include <string>
#include <vector>

// ----------------------------------------------------------------------------

namespace felix::tests
{
  namespace
  {
    std::string
    hex (std::uint64_t value)
    {
      char text[20];
      std::snprintf (text, sizeof (text), "%llX",
                     static_cast<unsigned long long> (value));
      return text;
    }
  } // namespace

  std::set<unsigned>&
  completed_codes ()
  {
    static std::set<unsigned> codes;
    return codes;
  }

  std::uint32_t
  code (Op op, unsigned q, argument a)
  {
    Instruction in;
    in.indirect = a.indirect;
    in.base = a.base ? a.base - 8 : 0;
    in.indexed = a.index >= 0;
    in.q = in.indexed ? static_cast<unsigned> (a.index) : q;
    in.code = static_cast<unsigned> (op);
    in.displacement = a.d;
    return in.encode ();
  }

  void
  put (Cpu& cpu, std::uint32_t address,
       std::initializer_list<std::uint32_t> words)
  {
    for (const std::uint32_t word : words)
      {
        cpu.storage.write (address, 4, word);
        address += 4;
      }
  }

  void
  put_half (Cpu& cpu, std::uint32_t address, std::uint32_t value)
  {
    cpu.storage.write (address, 2, value);
  }

  void
  put_bytes (Cpu& cpu, std::uint32_t address, std::string_view digits)
  {
    for (std::size_t i = 0; i + 1 < digits.size (); i += 2)
      cpu.storage.write (
          address++, 1,
          std::stoul (std::string{ digits.substr (i, 2) }, nullptr, 16));
  }

  std::uint32_t
  reg (const Cpu& cpu, unsigned r)
  {
    return cpu.storage.reg (r);
  }

  std::uint64_t
  mem (const Cpu& cpu, std::uint32_t offset, unsigned size)
  {
    return cpu.storage.read (data + offset, size);
  }

  Cpu
  machine (std::initializer_list<std::uint32_t> words)
  {
    Cpu cpu;
    cpu.masks.binary = true;
    cpu.storage.set_reg (14, data);
    put (cpu, program, words);
    cpu.set_p (program);
    cpu.on_step = [] (const StepRecord& record)
      {
        if (!record.result.completed ())
          return;
        completed_codes ().insert (record.instruction.code);
        if (record.execute_links)
          completed_codes ().insert (static_cast<unsigned> (Op::EXU));
      };
    return cpu;
  }

  StepResult
  attempt (Cpu& cpu, std::uint32_t word)
  {
    put (cpu, program, { word });
    cpu.set_p (program);
    return cpu.step ();
  }

  void
  run_one (mt::test_case& t, Cpu& cpu, std::uint32_t word, const location& sl)
  {
    const StepResult result = attempt (cpu, word);
    t.require (result.completed (), sl)
        << to_string (Instruction::decode (word)) << result.message;
  }

  void
  step (mt::test_case& t, Cpu& cpu, std::uint32_t word, std::string_view flags,
        const location& sl)
  {
    std::string expected{ flags };
    const std::string before = flags_to_string (cpu.flags ());
    for (std::size_t i = 0; i < expected.size (); ++i)
      if (expected[i] == 'N')
        expected[i] = before[i];

    run_one (t, cpu, word, sl);
    t.expect (mt::eq (flags_to_string (cpu.flags ()), expected), sl)
        << "ZSDC after " << to_string (Instruction::decode (word));
  }

  void
  run_all (mt::test_case& t, Cpu& cpu, std::size_t length, const location& sl)
  {
    const Cpu::RunResult run
        = cpu.run (program + static_cast<std::uint32_t> (4 * length), 100'000);
    t.require (run.reached_end, sl)
        << "the program reaches its end " << run.last.message;
  }

  void
  expect_hex (mt::test_case& t, std::uint64_t actual, std::uint64_t expected,
              std::string_view what, const location& sl)
  {
    t.expect (mt::eq (hex (actual), hex (expected)), sl) << what;
  }

  void
  expect_bytes (mt::test_case& t, const Cpu& cpu, std::uint32_t address,
                std::string_view digits, const location& sl)
  {
    std::string actual;
    for (std::uint32_t i = 0; i < digits.size () / 2; ++i)
      {
        char text[3];
        std::snprintf (
            text, sizeof (text), "%02X",
            static_cast<unsigned> (cpu.storage.read (address + i, 1)));
        actual += text;
      }
    t.expect (mt::eq (actual, std::string{ digits }), sl)
        << "bytes at " << hex (address);
  }

  void
  expect_undocumented (mt::test_case& t, Cpu& cpu, std::uint32_t word,
                       std::string_view what, const location& sl)
  {
    put (cpu, program, { word });
    cpu.set_p (program);
    std::vector<Write> writes;
    const auto previous = cpu.on_step;
    cpu.on_step = [&] (const StepRecord& record) { writes = record.writes; };
    const unsigned flags = cpu.flags ();
    const StepResult result = cpu.step ();
    cpu.on_step = previous;
    t.expect (result.stop == Stop::undocumented, sl) << what;
    t.expect (mt::eq (result.message.substr (0, 24),
                      std::string{ "the book does not define" }),
              sl)
        << what;
    t.expect (writes.empty () && cpu.flags () == flags && cpu.p () == program,
              sl)
        << what << "changes nothing";
  }
} // namespace felix::tests

// ----------------------------------------------------------------------------

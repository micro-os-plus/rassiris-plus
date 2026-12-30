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

#include "felix/loader.h"

#include <algorithm>
#include <span>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The implementation of the loader.
 * @details
 * It writes directly in the memory of the processor.
 */

namespace felix
{
  // --------------------------------------------------------------------------

  namespace
  {
    /**
     * @brief Increases an address to a multiple of 8.
     * @details
     * The segments, the zones, and the tables are aligned to double words.
     * @param [in] address The address.
     * @return The multiple.
     */
    constexpr std::uint32_t
    double_word (std::uint32_t address)
    {
      return (address + 7) & ~7u;
    }

    /**
     * @brief Adds a number to a field of the memory.
     * @details
     * The bytes before the field are not changed. The carry out of the field
     * is lost.
     * @param [in, out] memory The memory.
     * @param [in] last The address of the last byte of the field.
     * @param [in] bits The width of the field, a multiple of 8, at most 32.
     * @param [in] number The number to add.
     * @par Returns
     *  Nothing.
     */
    void
    add_to_field (std::span<std::uint8_t> memory, std::uint32_t last,
                  unsigned bits, std::uint32_t number)
    {
      std::uint32_t carry = 0;
      for (unsigned done = 0; done < bits; done += 8, --last)
        {
          carry += memory[last] + (number >> done & 0xFF);
          memory[last] = static_cast<std::uint8_t> (carry);
          carry >>= 8;
        }
    }
  } // namespace

  // --------------------------------------------------------------------------

  /**
   * @details
   * Everything is verified before the memory is changed. The content is
   * written directly, because the operands with an address below 64 are the
   * registers.
   */
  loaded_program
  load (const assembler::object& program, Cpu& cpu, const placement& where)
  {
    loaded_program result;
    const auto fail = [&result] (std::string message)
      {
        result = {};
        result.message = std::move (message);
        return result;
      };

    if (!program.succeeded ())
      return fail ("the program has errors");
    if (program.modules.size () != 1
        || program.modules[0].type != assembler::module_type::program)
      return fail ("only a program with a single module, of type P, can be "
                   "loaded in this version");
    const assembler::module& m = program.modules[0];
    for (const assembler::relocation& r : m.relocations)
      if (r.kind != assembler::relocation_kind::segment_address
          && r.kind != assembler::relocation_kind::segment_table)
        return fail ("the external reference " + r.name
                     + " needs a linkage editor");

    const auto length = static_cast<std::uint32_t> (m.text.size ());
    std::uint32_t information = where.information;
    if (program.used.absolute)
      {
        if (!m.extents.empty () && m.extents.front ().begin < register_bytes)
          return fail ("a program with absolute addresses must start after "
                       "the addresses of the registers, with ORG");
        information = double_word (length);
      }
    else
      {
        result.segment = where.segment;
      }
    result.table = information + information_size;
    constexpr std::uint32_t table_size = 8;

    if (information % 8 != 0 || result.segment % 8 != 0
        || information < register_bytes
        || (!program.used.absolute && result.segment < register_bytes))
      return fail (
          "the addresses must be multiples of 8, after the registers");
    if (result.table + table_size > memory_size
        || result.segment + length > memory_size)
      return fail ("the program does not fit in the memory");
    if (!program.used.absolute && result.segment < result.table + table_size
        && information < result.segment + length)
      return fail ("the segment overlaps the segment table");

    result.start = result.segment + m.instructions_begin;
    if (program.start)
      {
        if (program.start->external)
          return fail ("the start address " + program.start->name
                       + " is external");
        result.start = static_cast<std::uint32_t> (program.start->value)
                       + (program.start->module < 0 ? 0 : result.segment);
      }
    else if (m.instructions_end == 0)
      {
        return fail ("the program has no instructions");
      }
    result.end = result.segment + m.instructions_end;

    const std::span<std::uint8_t> memory = cpu.storage.memory ();
    for (const assembler::extent& e : m.extents)
      std::copy (m.text.begin () + e.begin, m.text.begin () + e.end,
                 memory.begin () + result.segment + e.begin);
    for (const assembler::relocation& r : m.relocations)
      {
        const bool table = r.kind == assembler::relocation_kind::segment_table;
        const std::uint32_t number = table ? 4 : result.segment;
        add_to_field (memory, result.segment + r.offset, r.bits,
                      r.negative ? 0 - number : number);
      }

    cpu.storage.write (result.table, 4, information);
    cpu.storage.write (result.table + 4, 4, result.segment);
    cpu.storage.set_reg (14, result.segment);
    cpu.storage.set_reg (15, result.table);
    cpu.set_p (result.start);
    return result;
  }

  // --------------------------------------------------------------------------
} // namespace felix

// ----------------------------------------------------------------------------

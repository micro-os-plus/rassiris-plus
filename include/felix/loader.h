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

#ifndef FELIX_LOADER_H_
#define FELIX_LOADER_H_

// ----------------------------------------------------------------------------

#include "felix/assembler.h"
#include "felix/cpu.h"

#include <cstdint>
#include <string>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The loader of the assembled programs.
 * @details
 * It copies an object of the assembler in the memory of a processor.
 */

namespace felix
{
  // --------------------------------------------------------------------------

  /**
   * @brief Where to place a program in the memory.
   * @details
   * The original addresses were chosen by the monitor, and the book does not
   * give them; the program must not depend on them.
   */
  struct placement
  {
    /**
     * @brief The address of the general information zone (ZIG).
     * @details
     * It must be a multiple of 8, after the addresses of the registers. The
     * segment table follows the zone.
     */
    std::uint32_t information = 0x1000;

    /**
     * @brief The address of the segment.
     * @details
     * It must be a multiple of 8, after the addresses of the registers, and
     * the segment must not overlap the zone and the table.
     */
    std::uint32_t segment = 0x2000;
  };

  /**
   * @brief The length reserved for the general information zone.
   * @details
   * Annex 3 (p. 333) describes the first 62 bytes, followed by the zone of
   * the user, whose length is not given. The segment table follows the zone.
   */
  inline constexpr std::uint32_t information_size = 256;

  /**
   * @brief The result of loading a program.
   * @details
   * When `message` is not empty, the program was not loaded.
   */
  struct loaded_program
  {
    /**
     * @brief Why the program cannot be loaded.
     * @details
     * It is empty when the program was loaded.
     */
    std::string message;

    /**
     * @brief The address of the segment.
     * @details
     * It is also in R14. It is 0 for a program with absolute addresses.
     */
    std::uint32_t segment = 0;

    /**
     * @brief The address of the segment table.
     * @details
     * It is also in R15.
     */
    std::uint32_t table = 0;

    /**
     * @brief The address of the first instruction to execute.
     * @details
     * It is also in P.
     */
    std::uint32_t start = 0;

    /**
     * @brief The address after the last machine instruction.
     * @details
     * It can be used as the end address of `Cpu::run()`, when the program does
     * not end in another place.
     */
    std::uint32_t end = 0;
  };

  /**
   * @brief Loads an assembled program in the memory of a processor.
   * @details
   * It does the work that the book divides between the linkage editor and the
   * loader, but only for a program with one program module, which becomes the
   * segment number 1, and with no external references.
   *
   * It prepares the segment table, and the registers 14, the base of the
   * segment, and 15, the address of the table (fig. 1.4, p. 27). The general
   * information zone is left unchanged.
   *
   * A program assembled with absolute addresses is loaded at 0, and the zone
   * and the table are placed after it, regardless of `where`.
   *
   * @param [in] program The result of the assembler.
   * @param [in, out] cpu The processor.
   * @param [in] where The addresses to use.
   * @return The addresses, or the reason of the failure.
   */
  loaded_program
  load (const assembler::object& program, Cpu& cpu,
        const placement& where = {});

  // --------------------------------------------------------------------------
} // namespace felix

// ----------------------------------------------------------------------------

#endif // FELIX_LOADER_H_

// ----------------------------------------------------------------------------

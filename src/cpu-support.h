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

#ifndef FELIX_CPU_SUPPORT_H_
#define FELIX_CPU_SUPPORT_H_

// ----------------------------------------------------------------------------

#include "felix/cpu.h"

#include <string>
#include <utility>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The declarations shared by the files that implement the processor.
 * @details
 * It is private to the library.
 */

namespace felix
{
  /**
   * @brief Makes the result of a step that the book does not define.
   * @details
   * The simulated program stops at the instruction, instead of continuing
   * with an invented result.
   * @param [in] what What is not defined, to follow "the book does not
   *  define".
   * @return The result, with `Stop::undocumented`.
   */
  inline StepResult
  undocumented (std::string what)
  {
    return { Stop::undocumented, Trap::none,
             "the book does not define " + std::move (what) };
  }
} // namespace felix

// ----------------------------------------------------------------------------

#endif // FELIX_CPU_SUPPORT_H_

// ----------------------------------------------------------------------------

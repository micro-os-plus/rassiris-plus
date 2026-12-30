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

// ----------------------------------------------------------------------------

mt::runner tr;

namespace
{
  // Every instruction that this version claims to execute must have been
  // executed by a test.
  bool
  all_instructions_executed ()
  {
    int implemented = 0;
    int missing = 0;
    for (const felix::OpInfo& info : felix::op_table ())
      {
        if (info.support != felix::Support::core)
          continue;
        ++implemented;
        const auto op = static_cast<unsigned> (info.op);
        if (!felix::tests::completed_codes ().contains (op))
          {
            ++missing;
            std::printf ("# error: no test executes %.*s\n",
                         static_cast<int> (info.name.size ()),
                         info.name.data ());
          }
      }
    std::printf ("# { %d instructions implemented, %d not executed }\n",
                 implemented, missing);
    return missing == 0;
  }
} // namespace

int
main (int argc, char* argv[])
{
  tr.initialise (argc, argv);

  const int status = tr.run_suites ();

  // The options may select only some of the tests, or none.
  if (argc == 1 && !all_instructions_executed ())
    return 1;

  return status;
}

// ----------------------------------------------------------------------------

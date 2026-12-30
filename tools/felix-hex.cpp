#include <cstdlib>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#include "felix/cpu.h"

/**
 * @file
 * @brief Runs a program written as hexadecimal words, and shows a trace.
 * @details
 * The assembler, `assiris`, writes such files; they can also be written by
 * hand. The command is:
 *
 * @code{.sh}
 * felix-hex [-q] [-m steps] program.hex
 * @endcode
 *
 * With `-q`, only the final state is shown. The option `-m` changes the
 * maximum number of instructions, which is 1000000.
 *
 * The file has items separated by blanks or by ends of line; everything after
 * a semicolon is a comment. All the numbers are hexadecimal:
 *
 * - `@1000`: store the following words from this address, initially 1000;
 *   the addresses below 40 are those of the registers;
 * - `0A8A0064`: a word;
 * - `P=1000`: the address where to start; without it, that of the first word;
 * - `END=1020`: the address where to stop; without it, the one after the last
 *   word;
 * - `DB=1`: the overflow mask `DB`, and similarly `DD`, `DS`, and `DI`;
 *   without them, the masks are 0, and an overflow causes a trap.
 */

namespace
{

  /**
   * @brief Shows a message, and terminates the program.
   * @details
   * The exit code is 2.
   * @param [in] message The message.
   * @par Returns
   *  Does not return.
   */
  [[noreturn]] void
  fail (const std::string& message)
  {
    std::cerr << "felix-hex: " << message << "\n";
    std::exit (2);
  }

  /**
   * @brief Converts a hexadecimal number.
   * @details
   * A text that is not a number of at most 32 bits terminates the program.
   * @param [in] text The text.
   * @param [in] line The number of the line, for the message.
   * @return The number.
   */
  std::uint32_t
  hex (const std::string& text, int line)
  {
    std::size_t used = 0;
    unsigned long value = 0;
    try
      {
        value = std::stoul (text, &used, 16);
      }
    catch (const std::exception&)
      {
        used = 0;
      }
    if (used == 0 || used != text.size () || value > 0xFFFFFFFF)
      fail ("line " + std::to_string (line)
            + ": not a hexadecimal word: " + text);
    return static_cast<std::uint32_t> (value);
  }

} // namespace

/**
 * @brief The main function.
 * @details
 * The exit code is 0 when the program reached its end, 1 when it was stopped
 * earlier, and 2 when the command or the file is not valid.
 * @param [in] argc The number of arguments.
 * @param [in] argv The arguments.
 * @return The exit code.
 */
int
main (int argc, char** argv)
{
  bool quiet = false;
  std::uint64_t max_steps = 1'000'000;
  std::string path;
  for (int i = 1; i < argc; ++i)
    {
      const std::string arg = argv[i];
      if (arg == "-q")
        {
          quiet = true;
        }
      else if (arg == "-m" && i + 1 < argc)
        {
          max_steps = std::strtoull (argv[++i], nullptr, 10);
        }
      else if (path.empty () && arg[0] != '-')
        {
          path = arg;
        }
      else
        {
          fail ("usage: felix-hex [-q] [-m steps] program.hex");
        }
    }
  if (path.empty ())
    fail ("usage: felix-hex [-q] [-m steps] program.hex");
  std::ifstream input (path);
  if (!input)
    fail ("cannot open " + path);

  felix::Cpu cpu;
  std::uint32_t address = 0x1000;
  std::optional<std::uint32_t> start, end;
  std::string line;
  for (int number = 1; std::getline (input, line); ++number)
    {
      std::istringstream words (line.substr (0, line.find (';')));
      for (std::string word; words >> word;)
        {
          auto after
              = [&] (std::size_t n) { return hex (word.substr (n), number); };
          if (word[0] == '@')
            {
              address = after (1);
            }
          else if (word.starts_with ("P="))
            {
              start = after (2);
            }
          else if (word.starts_with ("END="))
            {
              end = after (4);
            }
          else if (word.starts_with ("DB="))
            {
              cpu.masks.binary = after (3) != 0;
            }
          else if (word.starts_with ("DD="))
            {
              cpu.masks.decimal = after (3) != 0;
            }
          else if (word.starts_with ("DS="))
            {
              cpu.masks.float_over = after (3) != 0;
            }
          else if (word.starts_with ("DI="))
            {
              cpu.masks.float_under = after (3) != 0;
            }
          else
            {
              if (!start)
                start = address;
              cpu.storage.write (address, 4, hex (word, number));
              address += 4;
            }
        }
    }
  if (!start)
    fail ("no words in " + path);
  if (!end)
    end = address;

  cpu.set_p (*start);
  if (!quiet)
    cpu.on_step = [] (const felix::StepRecord& record)
      { std::cout << to_string (record) << "\n"; };
  const auto run = cpu.run (*end, max_steps);

  std::cout << "\n"
            << run.steps << " instructions, "
            << (run.reached_end         ? "reached the end"
                : run.last.completed () ? "step limit"
                                        : "stopped: " + run.last.message)
            << "\n";
  char text[32];
  std::snprintf (text, sizeof text, "P=%05X ZSDC=", cpu.p ());
  std::cout << text << felix::flags_to_string (cpu.flags ()) << "\n";
  for (unsigned r = 0; r < 16; ++r)
    {
      std::snprintf (text, sizeof text, "R%-2u=%08X%s", r, cpu.storage.reg (r),
                     r % 4 == 3 ? "\n" : "  ");
      std::cout << text;
    }
  return run.reached_end ? 0 : 1;
}

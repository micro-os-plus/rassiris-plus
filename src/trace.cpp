#include <cstdio>

#include "felix/cpu.h"

/**
 * @file
 * @brief The text of the trace.
 * @details
 * The functions only prepare the text; the programs that use the library
 * decide where to show it.
 */

namespace felix
{

  /**
   * @details
   * The order of the flags is that of the book.
   */
  std::string
  flags_to_string (unsigned flags)
  {
    std::string text;
    for (unsigned bit = 8; bit; bit >>= 1)
      text += flags & bit ? '1' : '0';
    return text;
  }

  namespace
  {

    /**
     * @brief Adds to a text the bytes written one by one.
     * @details
     * The bytes that an instruction writes in consecutive places of the
     * memory, in any direction, are shown as one value, for example
     * `01800=0012345C`, with the lowest address first. After 32 bytes, the
     * value is cut, and followed by three points.
     * @param [in, out] out The text.
     * @param [in] writes The changes made by the instruction.
     * @param [in] begin The index of the first change to show.
     * @return The index after the last change that belongs to the value.
     */
    std::size_t
    append_bytes (std::string& out, const std::vector<Write>& writes,
                  std::size_t begin)
    {
      constexpr std::size_t max_shown = 32;
      const bool left = begin + 1 < writes.size ()
                        && writes[begin + 1].address < writes[begin].address;
      std::size_t end = begin + 1;
      while (end < writes.size () && writes[end].size == 1
             && writes[end].address >= register_bytes
             && writes[end].address
                    == (left ? writes[end - 1].address - 1
                             : writes[end - 1].address + 1))
        ++end;

      const std::size_t count = end - begin;
      char text[16];
      std::snprintf (text, sizeof text,
                     "  %05X=", writes[left ? end - 1 : begin].address);
      out += text;
      for (std::size_t i = 0; i < count && i < max_shown; ++i)
        {
          std::snprintf (text, sizeof text, "%02X",
                         static_cast<unsigned> (
                             writes[left ? end - 1 - i : begin + i].value));
          out += text;
        }
      if (count > max_shown)
        out += "...";
      return end;
    }

  } // namespace

  /**
   * @details
   * The line has the address, the instruction, the calculated address, the
   * flags after the step, and the changes, for example:
   *
   * @code{.txt}
   * 01000  LD4,2 14.X'0100'         A=001100  ZSDC=0000  R2=00000064
   * @endcode
   *
   * A part of a register is shown with its first byte and its size, as in
   * `R2[0:1]`. At the end, there is the reason of a stop, or the next address,
   * when it is not that of the next word.
   */
  std::string
  to_string (const StepRecord& record)
  {
    char text[96];
    std::string out;
    std::snprintf (text, sizeof text, "%05X  %-24s A=%06X  ZSDC=%s",
                   record.address, to_string (record.instruction).c_str (),
                   record.effective, flags_to_string (record.flags).c_str ());
    out = text;
    if (record.execute_links)
      out += "  (by EXU)";
    for (std::size_t i = 0; i < record.writes.size ();)
      {
        const Write& w = record.writes[i];
        if (w.size == 1 && w.address >= register_bytes)
          {
            i = append_bytes (out, record.writes, i);
            continue;
          }
        ++i;
        const int digits = static_cast<int> (2 * w.size);
        if (w.address < register_bytes)
          {
            std::snprintf (text, sizeof text, "  R%u", w.address / 4);
            out += text;
            if (w.address % 4 || w.size < 4)
              {
                std::snprintf (text, sizeof text, "[%u:%u]", w.address % 4,
                               w.size);
                out += text;
              }
          }
        else
          {
            std::snprintf (text, sizeof text, "  %05X", w.address);
            out += text;
          }
        std::snprintf (text, sizeof text, "=%0*llX", digits,
                       static_cast<unsigned long long> (w.value));
        out += text;
      }
    if (!record.result.completed ())
      {
        out += "  STOP: " + record.result.message;
      }
    else if (record.next != ((record.address + 4) & address_mask))
      {
        std::snprintf (text, sizeof text, "  -> %05X", record.next);
        out += text;
      }
    return out;
  }

} // namespace felix

#include "felix/instruction.h"

#include <array>
#include <cstdio>

/**
 * @file
 * @brief The table of the operation codes, and the instruction word.
 * @details
 * The table says also which instructions are executed by this version.
 */

namespace felix
{

  namespace
  {

    /**
     * @brief A shorter name for `Support::core`.
     * @details
     * With it, each entry of the table fits on a line.
     */
    constexpr auto core = Support::core;

    /**
     * @brief A shorter name for `Support::planned`.
     * @details
     * It marks the input/output and the floating point instructions.
     */
    constexpr auto planned = Support::planned;

    /**
     * @brief A shorter name for `Support::privileged`.
     * @details
     * It marks `WT`, `LPK`, and `LPS`. The input/output instructions are also
     * privileged in the machine (annex 1), but they are marked as planned.
     */
    constexpr auto privileged = Support::privileged;

/**
 * @brief Defines an entry of the table of the operation codes.
 * @details
 * The mnemonic is the name of the enumerator, so it is written only once.
 * @param name The enumerator of `Op`.
 * @param support The value of `Support`.
 */
#define FELIX_OP(name, support) \
  OpInfo \
  { \
    Op::name, #name, support \
  }

    /**
     * @brief The table of the operation codes.
     * @details
     * It has the machine instructions in the order of their codes, and then
     * `CSV`, which is not an instruction of the machine.
     */
    constexpr std::array table{
      FELIX_OP (EX2, core),
      FELIX_OP (EX4, core),
      FELIX_OP (MG2, core),
      FELIX_OP (MG4, core),
      FELIX_OP (LDL2, core),
      FELIX_OP (LDH2, core),
      FELIX_OP (LD4, core),
      FELIX_OP (LD8, core),
      FELIX_OP (LAS, core),
      FELIX_OP (EO2, core),
      FELIX_OP (EO4, core),
      FELIX_OP (CP1, core),
      FELIX_OP (CP2, core),
      FELIX_OP (CP4, core),
      FELIX_OP (CP8, core),
      FELIX_OP (SBH2, core),
      FELIX_OP (SB4, core),
      FELIX_OP (SB8, core),
      FELIX_OP (LD1, core),
      FELIX_OP (LDC2, core),
      FELIX_OP (LDC4, core),
      FELIX_OP (LDC8, core),
      FELIX_OP (ADL2, core),
      FELIX_OP (ADH2, core),
      FELIX_OP (AD4, core),
      FELIX_OP (AD8, core),
      FELIX_OP (SH2, core),
      FELIX_OP (SH4, core),
      FELIX_OP (NF4, planned),
      FELIX_OP (CP1I, core),
      FELIX_OP (SB4I, core),
      FELIX_OP (AD4I, core),
      FELIX_OP (LD1I, core),
      FELIX_OP (LD2I, core),
      FELIX_OP (LD4I, core),
      FELIX_OP (LDDA, core),
      FELIX_OP (LDM, core),
      FELIX_OP (STM, core),
      FELIX_OP (MP2, core),
      FELIX_OP (MPU2, core),
      FELIX_OP (DV2, core),
      FELIX_OP (DVU2, core),
      FELIX_OP (BCF, core),
      FELIX_OP (BCT, core),
      FELIX_OP (BDF, core),
      FELIX_OP (BDT, core),
      FELIX_OP (BRU, core),
      FELIX_OP (BAL, core),
      FELIX_OP (EXU, core),
      FELIX_OP (ANALN, core),
      FELIX_OP (ANALD, core),
      FELIX_OP (STTM, core),
      FELIX_OP (LDTM, core),
      FELIX_OP (STC, core),
      FELIX_OP (LDC, core),
      FELIX_OP (STS2, core),
      FELIX_OP (LDS2, core),
      FELIX_OP (IC2, core),
      FELIX_OP (IC4, core),
      FELIX_OP (MVSL, core),
      FELIX_OP (MVSR, core),
      FELIX_OP (CYBL, core),
      FELIX_OP (CYBR, core),
      FELIX_OP (CPSL, core),
      FELIX_OP (CPSR, core),
      FELIX_OP (TRTL, core),
      FELIX_OP (TRTR, core),
      FELIX_OP (RD, planned),
      FELIX_OP (WD, planned),
      FELIX_OP (SIO, planned),
      FELIX_OP (HIO, planned),
      FELIX_OP (TIO, planned),
      FELIX_OP (TDV, planned),
      FELIX_OP (AIO, planned),
      FELIX_OP (WT, privileged),
      FELIX_OP (ST1, core),
      FELIX_OP (STH2, core),
      FELIX_OP (ST4, core),
      FELIX_OP (ST8, core),
      FELIX_OP (STPA, core),
      FELIX_OP (LPK, privileged),
      FELIX_OP (LPS, privileged),
      FELIX_OP (SHD, core),
      FELIX_OP (ZAD, core),
      FELIX_OP (ADD, core),
      FELIX_OP (SBD, core),
      FELIX_OP (CPD, core),
      FELIX_OP (MPD, core),
      FELIX_OP (DVD, core),
      FELIX_OP (PACK, core),
      FELIX_OP (UNPK, core),
      FELIX_OP (DV4, core),
      FELIX_OP (MP4, core),
      FELIX_OP (SH8, core),
      FELIX_OP (ADF4, planned),
      FELIX_OP (SBF4, planned),
      FELIX_OP (MPF4, planned),
      FELIX_OP (DVF4, planned),
      FELIX_OP (ADF8, planned),
      FELIX_OP (SBF8, planned),
      FELIX_OP (MPF8, planned),
      FELIX_OP (DVF8, planned),
      FELIX_OP (CSV, Support::monitor),
    };
#undef FELIX_OP

    /**
     * @brief The entries of the table, by their operation codes.
     * @details
     * The unused codes have null pointers.
     */
    constexpr auto by_code = []
      {
        std::array<const OpInfo*, 128> index{};
        for (const OpInfo& info : table)
          index[static_cast<unsigned> (info.op)] = &info;
        return index;
      }();

  } // namespace

  /**
   * @details
   * Any word can be decoded; the operation code is not verified.
   */
  Instruction
  Instruction::decode (std::uint32_t word)
  {
    return {
      .indirect = (word >> 31) != 0,
      .base = word >> 28 & 7,
      .q = word >> 24 & 15,
      .indexed = (word >> 23 & 1) != 0,
      .code = word >> 16 & 0x7F,
      .displacement = word & 0xFFFF,
    };
  }

  /**
   * @details
   * The bits that do not fit in a field are ignored.
   */
  std::uint32_t
  Instruction::encode () const
  {
    return std::uint32_t{ indirect } << 31 | (base & 7) << 28 | (q & 15) << 24
           | std::uint32_t{ indexed } << 23 | (code & 0x7F) << 16
           | (displacement & 0xFFFF);
  }

  /**
   * @details
   * The table is constant, and always available.
   */
  std::span<const OpInfo>
  op_table ()
  {
    return table;
  }

  /**
   * @details
   * The search is direct, with the code as an index. A code greater than 127
   * is accepted, and is not found.
   */
  const OpInfo*
  find_op (unsigned code)
  {
    return code < by_code.size () ? by_code[code] : nullptr;
  }

  /**
   * @details
   * With a direct address, the length is in the instruction (p. 104); with an
   * indirect one, it is in the last indirect word. `SHD` has no length
   * (p. 209).
   */
  bool
  has_decimal_length (Op op)
  {
    switch (op)
      {
      case Op::LDDA:
      case Op::ZAD:
      case Op::ADD:
      case Op::SBD:
      case Op::CPD:
      case Op::MPD:
      case Op::DVD:
      case Op::PACK:
      case Op::UNPK:
        return true;
      default:
        return false;
      }
  }

  /**
   * @details
   * The displacement is always hexadecimal, and the base and the asterisk of
   * the indirect address are shown only when they exist. An unused code is
   * shown as a question mark, followed by its value.
   */
  std::string
  to_string (const Instruction& in)
  {
    char text[64];
    std::string out;
    if (const OpInfo* info = find_op (in.code))
      {
        out = info->name;
      }
    else
      {
        std::snprintf (text, sizeof text, "?%02X", in.code);
        out = text;
      }
    // With a direct address, Q is the length of a decimal operand, and the
    // register is R0: `ZAD,0,10 A` (p. 104).
    if (has_decimal_length (static_cast<Op> (in.code)) && !in.indirect
        && !in.indexed)
      out += ",0," + std::to_string (in.q ? in.q : 16) + " ";
    else
      out += "," + std::to_string (in.r ()) + " ";
    if (in.indirect)
      out += "*";
    if (in.base)
      out += std::to_string (in.base + 8) + ".";
    std::snprintf (text, sizeof text, "X'%04X'", in.displacement);
    out += text;
    if (in.indexed)
      out += "," + std::to_string (in.q);
    return out;
  }

} // namespace felix

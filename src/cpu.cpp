#include "felix/cpu.h"

#include "cpu-support.h"
#include "felix/assumptions.h"

/**
 * @file
 * @brief The execution of the instructions.
 * @details
 * It has the calculation of the addresses, the steps, and all the
 * instructions, except those on strings (`cpu-strings.cpp`) and on decimal
 * numbers (`cpu-decimal.cpp`).
 */

namespace felix
{

  namespace
  {

    /**
     * @brief Makes a mask with the last bits equal to 1.
     * @details
     * The length 64 is separate, because a shift with 64 positions is not
     * defined in C++.
     * @param [in] bits The number of bits, from 0 to 64.
     * @return The mask.
     */
    constexpr std::uint64_t
    ones (unsigned bits)
    {
      return bits == 64 ? ~std::uint64_t{ 0 }
                        : (std::uint64_t{ 1 } << bits) - 1;
    }

    /**
     * @brief Gets the most significant bit of a value.
     * @details
     * It is the sign of the numbers in two's complement.
     * @param [in] value The value.
     * @param [in] bits The length of the value, from 1 to 64.
     * @retval true The bit is 1; the number is negative.
     * @retval false The bit is 0.
     */
    constexpr bool
    sign_bit (std::uint64_t value, unsigned bits)
    {
      return value >> (bits - 1) & 1;
    }

    /**
     * @brief Converts a value to a signed number.
     * @details
     * The sign is extended to 64 bits.
     * @param [in] value The value; the bits before its length must be 0.
     * @param [in] bits The length of the value, from 1 to 64.
     * @return The number.
     */
    constexpr std::int64_t
    to_signed (std::uint64_t value, unsigned bits)
    {
      if (sign_bit (value, bits))
        value |= ~ones (bits);
      return static_cast<std::int64_t> (value);
    }

    /**
     * @brief Calculates an absolute value.
     * @details
     * The result has no sign, so it is also correct for the smallest number,
     * whose opposite does not fit in 64 bits.
     * @param [in] value The number.
     * @return The absolute value.
     */
    constexpr std::uint64_t
    magnitude (std::int64_t value)
    {
      const auto bits = static_cast<std::uint64_t> (value);
      return value < 0 ? ~bits + 1 : bits;
    }

    /**
     * @brief Makes the result for too many levels of indirect addressing.
     * @details
     * It is used for the address of an instruction, and for that of an
     * instruction analysed by `ANALN` or `ANALD`.
     * @par Parameters
     *  None.
     * @return A trap.
     */
    StepResult
    too_many_levels ()
    {
      return { Stop::trap, Trap::indirect_levels,
               "more than 5 levels of indirect addressing" };
    }

  } // namespace

  /**
   * @details
   * The address is calculated as in the figures 3.2 and 3.4: the base and the
   * displacement, then up to 5 indirect levels, each with its own base, and
   * the index register last. For the length of the address in an indirect
   * word, see `assumptions::indirect_address_bits`.
   */
  std::optional<Cpu::Address>
  Cpu::effective_address (const Instruction& in) const
  {
    constexpr int max_levels = 5;
    constexpr auto indirect_mask = static_cast<std::uint32_t> (
        ones (assumptions::indirect_address_bits));

    auto based = [&] (unsigned base, std::uint32_t displacement)
      { return displacement + (base ? storage.reg (base + 8) : 0); };

    std::uint32_t a = based (in.base, in.displacement);
    unsigned q = in.q;
    bool indirect = in.indirect;
    for (int level = 1; indirect; ++level)
      {
        if (level > max_levels)
          return std::nullopt;
        const auto word = static_cast<std::uint32_t> (storage.read (a, 4));
        a = based (word >> 28 & 7, word & indirect_mask);
        q = word >> 24 & 15;
        indirect = (word >> 31) != 0;
      }
    if (in.indexed)
      a += storage.reg (in.q);
    return Address{ a & 0xFFFFFF, q };
  }

  /**
   * @details
   * It fetches the instruction at P, verifies its code, calculates its
   * address, and executes it. For `EXU`, the last three are repeated with the
   * instruction at the calculated address (p. 185).
   *
   * P is restored after a stop, since it is the address that the machine
   * records for a trap (p. 259). The registers, the memory, and the flags are
   * not restored.
   */
  StepResult
  Cpu::step ()
  {
    const std::uint32_t start = p_;
    StepRecord record;
    record.address = start;
    if (on_step)
      storage.log_writes_to (&record.writes);

    p_ = (start + 4) & address_mask;
    record.instruction = Instruction::decode (storage.fetch (start));

    StepResult result;
    for (;;)
      {
        const OpInfo* info = find_op (record.instruction.code);
        if (!info)
          {
            result = { Stop::trap, Trap::undefined_code,
                       "undefined operation code" };
            break;
          }
        if (info->support == Support::privileged)
          {
            result = undocumented ("the privileged mode and the complete "
                                   "status, which "
                                   + std::string (info->name) + " needs");
            break;
          }
        if (info->support != Support::core)
          {
            result = { Stop::not_implemented, Trap::none,
                       std::string (info->name)
                           + " is not implemented in this version" };
            break;
          }
        const auto a = effective_address (record.instruction);
        if (!a)
          {
            result = too_many_levels ();
            break;
          }
        record.effective = a->a;
        if (info->op != Op::EXU)
          {
            result = execute (record.instruction, *a);
            break;
          }
        // EXU runs the instruction at A in place of itself. P already points
        // after the first EXU, which is where a chain of them returns
        // (p. 185).
        if (++record.execute_links > assumptions::max_execute_chain)
          {
            result = undocumented ("an endless chain of EXU");
            break;
          }
        record.instruction = Instruction::decode (storage.fetch (a->a));
      }

    if (!result.completed ())
      p_ = start;
    if (on_step)
      {
        storage.log_writes_to (nullptr);
        record.flags = flags_;
        record.next = p_;
        record.result = result;
        on_step (record);
      }
    return result;
  }

  /**
   * @details
   * The end is verified before each step, so nothing is executed when the
   * program is already there. The limit protects against the endless loops.
   */
  Cpu::RunResult
  Cpu::run (std::uint32_t end, std::uint64_t max_steps)
  {
    RunResult run;
    while (p_ != end && run.steps < max_steps)
      {
        run.last = step ();
        if (!run.last.completed ())
          return run;
        ++run.steps;
      }
    run.reached_end = p_ == end;
    return run;
  }

  /**
   * @details
   * P already has the address of the next instruction. The instructions with a
   * longer description are in their own functions. A result that the book does
   * not define stops the program, before any register is changed.
   */
  StepResult
  Cpu::execute (const Instruction& in, const Address& address)
  {
    const std::uint32_t a = address.a;
    const unsigned r = in.r ();
    const bool odd = r & 1;
    const std::uint32_t at = 4 * r; // address of R as an operand
    const std::uint32_t reg = storage.reg (r);
    const std::uint32_t high = reg >> 16;
    const bool a_is_register = (a & address_mask) < register_bytes;

    auto memory = [&] (unsigned size) { return storage.read (a, size); };
    auto set_high
        = [&] (std::uint64_t value) { storage.write (at, 2, value); };
    auto set_word
        = [&] (std::uint64_t value) { storage.write (at, 4, value); };
    auto pair = [&] { return storage.read (at, 8); };
    auto set_pair
        = [&] (std::uint64_t value) { storage.write (at, 8, value); };

    // With an odd R the doubleword instructions work on one word.
    auto word_at_a = [&]
      {
        return storage.read (a & ~(assumptions::odd_register_alignment - 1),
                             4);
      };

    // The mask of LDS2 and STS2 is in the partner register. An odd R is its
    // own partner, which gives the special results the book lists for that
    // case.
    auto selection
        = [&] () -> std::uint64_t { return storage.reg (r | 1) >> 16; };

    switch (static_cast<Op> (in.code))
      {
      // ---- Loads -----------------------------------------------------------
      case Op::LD1:
        {
          const auto value = memory (1);
          storage.write (at, 1, value);
          set_zero_sign (value, 8);
          return {};
        }
      case Op::LDH2:
        {
          const auto value = memory (2);
          set_high (value);
          set_zero_sign (value, 16);
          return {};
        }
      case Op::LDL2:
        {
          const auto value = memory (2);
          set_word (value);
          set_zero_sign (value, 32);
          return {};
        }
      case Op::LD4:
        {
          const auto value = memory (4);
          set_word (value);
          set_zero_sign (value, 32);
          return {};
        }
      case Op::LD8:
        {
          const auto value = odd ? word_at_a () : memory (8);
          if (odd)
            set_word (value);
          else
            set_pair (value);
          set_zero_sign (value, odd ? 32 : 64);
          return {};
        }
      case Op::LAS:
        {
          const auto value = memory (4);
          set_word (value);
          set_zero_sign (value, 32);
          if (!a_is_register)
            storage.write (a, 4, value | 0x80000000);
          return {};
        }
      case Op::LDM:
        load_multiple (r, a);
        return {};
      case Op::LD1I:
        storage.write (at, 1, a);
        return {};
      case Op::LD2I:
        set_high (a);
        return {};
      case Op::LD4I:
        set_word (a);
        return {};
      case Op::LDC2:
        set_high (subtract (0, memory (2), 16));
        return overflow_check ();
      case Op::LDC4:
        set_word (subtract (0, memory (4), 32));
        return overflow_check ();
      case Op::LDC8:
        if (odd)
          set_word (subtract (0, word_at_a (), 32));
        else
          set_pair (subtract (0, memory (8), 64));
        return overflow_check ();
      case Op::LDS2:
        {
          const auto value
              = (memory (2) & selection ()) | (high & ~selection ());
          set_high (value);
          set_zero_sign (value, 16);
          return {};
        }

      // ---- Stores ----------------------------------------------------------
      case Op::ST1:
        storage.write (a, 1, reg >> 24);
        return {};
      case Op::STH2:
        storage.write (a, 2, high);
        return {};
      case Op::ST4:
        storage.write (a, 4, reg);
        return {};
      case Op::ST8:
        storage.write (a, 8, odd ? std::uint64_t{ reg } << 32 | reg : pair ());
        return {};
      case Op::STM:
        store_multiple (r, a);
        return {};
      case Op::STS2:
        storage.write (a, 2,
                       (high & selection ()) | (memory (2) & ~selection ()));
        return {};

      // ---- Binary arithmetic -----------------------------------------------
      case Op::ADH2:
        set_high (add (high, memory (2), 16));
        return overflow_check ();
      case Op::ADL2:
        set_word (add (reg, memory (2), 32));
        return overflow_check ();
      case Op::AD4:
        set_word (add (reg, memory (4), 32));
        return overflow_check ();
      case Op::AD4I:
        set_word (add (reg, a, 32));
        return overflow_check ();
      case Op::AD8:
        if (odd)
          set_word (add (reg, word_at_a (), 32));
        else
          set_pair (add (pair (), memory (8), 64));
        return overflow_check ();
      case Op::SBH2:
        set_high (subtract (high, memory (2), 16));
        return overflow_check ();
      case Op::SB4:
        set_word (subtract (reg, memory (4), 32));
        return overflow_check ();
      case Op::SB4I:
        set_word (subtract (reg, a, 32));
        return overflow_check ();
      case Op::SB8:
        if (odd)
          set_word (subtract (reg, word_at_a (), 32));
        else
          set_pair (subtract (pair (), memory (8), 64));
        return overflow_check ();
      case Op::IC2:
      case Op::IC4:
        {
          const unsigned size
              = in.code == static_cast<unsigned> (Op::IC2) ? 2 : 4;
          const auto value = add (memory (size), r, 8 * size);
          if (r != 0)
            storage.write (a, size, value); // adding 0 only sets the flags
          return assumptions::increment_overflow_traps ? overflow_check ()
                                                       : StepResult{};
        }

      // Signed products are fractions: the point follows the sign bit, so the
      // integer product moves one place left. Only (-1) x (-1) overflows.
      case Op::MP2:
        {
          const std::int64_t product
              = to_signed (high, 16) * to_signed (memory (2), 16);
          const std::uint64_t value
              = static_cast<std::uint64_t> (product) << 1 & ones (32);
          const bool overflow = product == std::int64_t{ 1 } << 30;
          set_word (value);
          set_zero_sign (value, 32);
          set_flag (flag::D, overflow);
          if (overflow)
            set_flag (flag::S, false);
          return overflow_check ();
        }
      case Op::MP4:
        {
          if (odd)
            return undocumented ("MP4 with an odd register");
          const std::int64_t product
              = to_signed (reg, 32) * to_signed (memory (4), 32);
          const std::uint64_t value = static_cast<std::uint64_t> (product)
                                      << 1;
          const bool overflow = product == std::int64_t{ 1 } << 62;
          set_pair (value);
          set_zero_sign (value, 64);
          set_flag (flag::D, overflow);
          if (overflow)
            set_flag (flag::S, false);
          return overflow_check ();
        }
      case Op::MPU2:
        {
          const std::uint64_t value = high * memory (2);
          set_word (value);
          set_flag (flag::Z, value == 0);
          return {};
        }
      case Op::DV2:
      case Op::DV4:
      case Op::DVU2:
        return divide (in, a);

      // ---- Comparisons: never trap -----------------------------------------
      case Op::CP1:
        compare_bytes (reg >> 24, static_cast<std::uint32_t> (memory (1)));
        return {};
      case Op::CP1I:
        compare_bytes (reg >> 24, a & 0xFF);
        return {};
      case Op::CP2:
        subtract (high, memory (2), 16);
        return {};
      case Op::CP4:
        subtract (reg, memory (4), 32);
        return {};
      case Op::CP8:
        if (odd)
          return undocumented ("CP8 with an odd register");
        subtract (pair (), memory (8), 64);
        return {};

      // ---- Logic -----------------------------------------------------------
      case Op::EX2:
      case Op::MG2:
      case Op::EO2:
        {
          const auto y = memory (2);
          const auto op = static_cast<Op> (in.code);
          const auto value = op == Op::EX2   ? high & y
                             : op == Op::MG2 ? high | y
                                             : high ^ y;
          set_high (value);
          set_zero_sign (value, 16);
          return {};
        }
      case Op::EX4:
      case Op::MG4:
      case Op::EO4:
        {
          const auto y = memory (4);
          const auto op = static_cast<Op> (in.code);
          const auto value = op == Op::EX4   ? reg & y
                             : op == Op::MG4 ? reg | y
                                             : reg ^ y;
          set_word (value);
          set_zero_sign (value, 32);
          return {};
        }

      // ---- Shifts ----------------------------------------------------------
      case Op::SH2:
        return shift (in, a, 16);
      case Op::SH4:
        return shift (in, a, 32);
      case Op::SH8:
        return shift (in, a, 64);

      // ---- Branches: flags unchanged ---------------------------------------
      case Op::BRU:
        jump (a);
        return {};
      case Op::BAL:
        set_word (p_);
        jump (a);
        return {};
      case Op::BCF:
        if ((r & flags_) == 0)
          jump (a);
        return {};
      case Op::BCT:
        if ((r & flags_) != 0)
          jump (a);
        return {};
      case Op::BDF:
        branch_decrement (r, a, false);
        return {};
      case Op::BDT:
        branch_decrement (r, a, true);
        return {};

      // ---- Analysis --------------------------------------------------------
      case Op::ANALN:
      case Op::ANALD:
        return analyse (in, a);

      // ---- Strings of characters -------------------------------------------
      case Op::MVSL:
      case Op::MVSR:
      case Op::CYBL:
      case Op::CYBR:
        return move_or_copy (in, a);
      case Op::CPSL:
      case Op::CPSR:
        return compare_strings (in, a);
      case Op::TRTL:
      case Op::TRTR:
        return translate_and_test (in, a);

      // ---- Status ----------------------------------------------------------
      // R is a mask that selects some of the 4 bits. An indexed instruction
      // selects none, so it has no effect (p. 195 to 199). The overflow masks
      // are in the left half of the byte, the flags in the right half.
      case Op::LDTM:
        masks.set_bits ((static_cast<unsigned> (memory (1)) >> 4 & r)
                        | (masks.bits () & ~r));
        return {};
      case Op::LDC:
        set_flags ((static_cast<unsigned> (memory (1)) & r) | (flags_ & ~r));
        return {};
      case Op::STTM:
        if (r != 0)
          storage.write (a, 1,
                         (masks.bits () & r) << 4 | (memory (1) & ~(r << 4)));
        return {};
      case Op::STC:
        if (r != 0)
          storage.write (a, 1,
                         (flags_ & r) | (memory (1) & ~std::uint64_t{ r }));
        return {};
      case Op::STPA:
        storage.write (a, 4, p_);
        return {};

      // ---- Decimal ---------------------------------------------------------
      case Op::LDDA:
      case Op::ZAD:
      case Op::ADD:
      case Op::SBD:
      case Op::CPD:
      case Op::MPD:
      case Op::DVD:
      case Op::PACK:
      case Op::UNPK:
        return decimal (in, address);
      case Op::SHD:
        return decimal_shift (in, a);

      default:
        break;
      }
    return { Stop::not_implemented, Trap::none,
             "marked as core but not executed: a simulator bug" };
  }

  /**
   * @details
   * The result is the address, the register, and, for `ANALD`, the length of
   * the operand of another instruction, which is not executed. That
   * instruction is always in the memory, even below 64 (p. 167 to 169).
   *
   * With an even register, the address and the length are in R, the number of
   * the register, multiplied by 4, is in R+1, and the flags are the four bits
   * of this number. With an odd register, only R changes, and receives the
   * calculated address of `ANALN` or `ANALD` itself (assumption A22).
   */
  StepResult
  Cpu::analyse (const Instruction& in, std::uint32_t a)
  {
    const unsigned r = in.r ();
    if (r & 1)
      {
        storage.set_reg (r, a & address_mask);
        return {};
      }

    const Instruction target = Instruction::decode (storage.fetch (a));
    const OpInfo* info = find_op (target.code);
    if (!info || info->support == Support::monitor)
      return undocumented ("the analysis of an undefined operation code");
    const bool with_length = has_decimal_length (info->op);
    if (static_cast<Op> (in.code) == Op::ANALD
            ? !with_length
            : with_length || info->op == Op::SHD)
      return undocumented ("the analysis of " + std::string (info->name)
                           + " by " + std::string (find_op (in.code)->name));
    if (with_length && target.indexed && !target.indirect)
      return undocumented (
          "a decimal instruction with a direct address and an index");

    const auto operand = effective_address (target);
    if (!operand)
      return too_many_levels ();

    const bool immediate_word
        = info->op == Op::LD4I || info->op == Op::AD4I || info->op == Op::SB4I;
    // The working register of a decimal instruction is R0, unless its address
    // is indirect; its field Q is then the length.
    const unsigned working = with_length && !target.indirect ? 0 : target.r ();
    storage.set_reg (
        r, (with_length ? operand->q << 24 : 0)
               | (immediate_word ? operand->a : operand->a & address_mask));
    storage.set_reg (r + 1, working << 2);
    set_flags (working);
    return {};
  }

  /**
   * @details
   * It ends at the first address below 64, so it has no effect between
   * registers, and it does not continue after the end of the memory.
   */
  void
  Cpu::load_multiple (unsigned last, std::uint32_t a)
  {
    for (unsigned i = 0; i <= last; ++i, a += 4)
      {
        if ((a & address_mask) < register_bytes)
          return;
        storage.set_reg (i, static_cast<std::uint32_t> (storage.read (a, 4)));
      }
  }

  /**
   * @details
   * It ends at the first address below 64, like `load_multiple()`.
   */
  void
  Cpu::store_multiple (unsigned last, std::uint32_t a)
  {
    for (unsigned i = 0; i <= last; ++i, a += 4)
      {
        // With last = 0 (also when indexed) this is an ordinary ST4 of R0, but
        // the book keeps the "no effect below 64" rule for it too.
        if ((a & address_mask) < register_bytes)
          return;
        storage.write (a, 4, storage.reg (i));
      }
  }

  /**
   * @details
   * The register has a decrement (the bits 0 to 3), a mask of flags (4 to 7),
   * and a count (8 to 31). When the condition of the flags is not satisfied,
   * nothing changes. Otherwise the count is decreased, on 24 bits, and the
   * branch is executed if the count was not less than the decrement.
   */
  void
  Cpu::branch_decrement (unsigned r, std::uint32_t a, bool wanted)
  {
    const std::uint32_t word = storage.reg (r);
    const std::uint32_t decrement = word >> 28;
    const std::uint32_t mask = word >> 24 & 15;
    const std::uint32_t count = word & 0xFFFFFF;
    if (((mask & flags_) != 0) != wanted)
      return;
    storage.set_reg (r,
                     (word & 0xFF000000) | ((count - decrement) & 0xFFFFFF));
    if (count >= decrement)
      jump (a);
  }

  /**
   * @details
   * `DV2` and `DV4` divide fractions, where the point follows the sign. As
   * integers, the quotient is therefore dividend / (2 x divisor). The
   * remainder has the sign of the dividend, and keeps only its last bits.
   * `DVU2` divides integers without sign.
   *
   * When the quotient does not fit, also after a division by 0, the registers
   * are unchanged, `D` is set, and `Z`, and for the signed divisions also `S`,
   * are cleared (assumption A3).
   */
  StepResult
  Cpu::divide (const Instruction& in, std::uint32_t a)
  {
    const unsigned r = in.r ();
    const auto op = static_cast<Op> (in.code);
    const bool is_word = op == Op::DV4;
    if (is_word && (r & 1))
      return undocumented ("DV4 with an odd register");

    const std::uint64_t dividend = storage.read (4 * r, is_word ? 8 : 4);
    const std::uint64_t divisor = storage.read (a, is_word ? 4 : 2);
    const unsigned bits
        = is_word ? 32 : 16; // of the divisor, quotient and remainder

    if (op == Op::DVU2)
      {
        if (divisor << 16 <= dividend)
          {
            set_flag (flag::Z, false);
            set_flag (flag::D, true);
            return overflow_check ();
          }
        const auto quotient = dividend / divisor;
        storage.write (4 * r, 4, quotient << 16 | dividend % divisor);
        set_flag (flag::Z, quotient == 0);
        set_flag (flag::D, false);
        return {};
      }

    const std::int64_t n = to_signed (dividend, 2 * bits);
    const std::int64_t d = to_signed (divisor, bits);
    if (magnitude (n) >= magnitude (d) << bits)
      {
        set_flag (flag::Z | flag::S, false);
        set_flag (flag::D, true);
        return overflow_check ();
      }
    const auto quotient
        = static_cast<std::uint64_t> (n / (2 * d)) & ones (bits);
    const auto remainder
        = static_cast<std::uint64_t> (n % (2 * d)) & ones (bits);
    storage.write (4 * r, is_word ? 8 : 4, quotient << bits | remainder);
    set_zero_sign (quotient, bits);
    set_flag (flag::D, false);
    return {};
  }

  /**
   * @details
   * The calculated address describes the shift (figure 3.33): the bit 20 is
   * the normalisation, 21 the direction to the right, 22 the numeric shift,
   * 23 the circular shift, and the bits 26 to 31 are the count. When the
   * bits 20, 22, and 23 are 0, the shift is logical.
   *
   * The normalisation shifts to the left until the first two bits differ, or
   * the count is exhausted. With an even register, the number of shifts not
   * done is stored in the left half of R+1; `C` is 1 if a number that is not 0
   * remains without normalisation.
   *
   * A numeric shift to the left keeps the sign, and sets `D` if a significant
   * bit is lost; for the trap, see `assumptions::shift_overflow_traps`.
   */
  StepResult
  Cpu::shift (const Instruction& in, std::uint32_t a, unsigned bits)
  {
    const unsigned r = in.r ();
    const bool normalise = a >> 11 & 1;
    const bool right = a >> 10 & 1;
    const bool numeric = a >> 9 & 1;
    const bool circular = a >> 8 & 1;
    const unsigned count = a & 63;
    const unsigned size = bits / 8;

    if (bits == 64 && (r & 1))
      return undocumented ("SH8 with an odd register");
    if (bits == 64 && normalise)
      return undocumented ("SH8 with normalisation");
    if (!normalise && numeric && circular)
      return undocumented ("a circular numeric shift");

    std::uint64_t value = storage.read (4 * r, size);
    const std::uint64_t sign = value & std::uint64_t{ 1 } << (bits - 1);
    const std::uint64_t body = ones (bits - 1);

    // One numeric step left: the sign stays, the bit after it is lost.
    auto next_differs
        = [&] { return sign_bit (value, bits) != sign_bit (value, bits - 1); };
    auto numeric_left = [&] { value = sign | (value << 1 & body); };

    if (normalise)
      {
        unsigned done = 0;
        while (done < count && !next_differs ())
          {
            numeric_left ();
            ++done;
          }
        const bool normalised = next_differs ();
        storage.write (4 * r, size, value);
        if (!(r & 1))
          storage.write (4 * (r + 1), 2, count - done);
        set_zero_sign (value, bits);
        set_flag (flag::C, value != 0 && !normalised);
        return {};
      }

    if (circular)
      {
        const unsigned left = (right ? bits - count % bits : count) % bits;
        if (left)
          value = (value << left | value >> (bits - left)) & ones (bits);
      }
    else if (numeric && right)
      {
        value
            = static_cast<std::uint64_t> (to_signed (value, bits)
                                          >> (count < bits ? count : bits - 1))
              & ones (bits);
      }
    else if (numeric)
      {
        bool overflow = false;
        for (unsigned i = 0; i < count; ++i)
          {
            overflow |= next_differs ();
            numeric_left ();
          }
        storage.write (4 * r, size, value);
        set_zero_sign (value, bits);
        set_flag (flag::D, overflow);
        return assumptions::shift_overflow_traps ? overflow_check ()
                                                 : StepResult{};
      }
    else
      {
        // A count above the operand's width leaves 0; it is at most 63, so the
        // 64-bit shift itself is always defined.
        value = right ? value >> count : value << count & ones (bits);
      }
    storage.write (4 * r, size, value);
    set_zero_sign (value, bits);
    return {};
  }

  /**
   * @details
   * It does not cause a trap; the callers use `overflow_check()`.
   */
  std::uint64_t
  Cpu::add (std::uint64_t x, std::uint64_t y, unsigned bits)
  {
    return add_with_carry (x, y, false, bits, false);
  }

  /**
   * @details
   * It adds the complement of the second number, and sets `C` to the borrow.
   * The comparisons use it too, and ignore the result.
   */
  std::uint64_t
  Cpu::subtract (std::uint64_t x, std::uint64_t y, unsigned bits)
  {
    return add_with_carry (x, ~y & ones (bits), true, bits, true);
  }

  /**
   * @details
   * The flags follow the rules of p. 110. `D` is 1 when the carry out of the
   * sign bit is different from the carry into it. `S` is the true sign, so it
   * is the opposite of the sign bit when `D` is 1. After a subtraction, `C` is
   * the borrow, the opposite of the carry.
   */
  std::uint64_t
  Cpu::add_with_carry (std::uint64_t x, std::uint64_t y, bool carry,
                       unsigned bits, bool borrow_flag)
  {
    const std::uint64_t sum = (x + y + carry) & ones (bits);
    const bool carry_in = sign_bit (x ^ y ^ sum, bits);
    const bool carry_out = sign_bit ((x & y) | ((x | y) & ~sum), bits);
    const bool overflow = carry_in != carry_out;
    set_flag (flag::Z, sum == 0);
    set_flag (flag::S, sign_bit (sum, bits) != overflow);
    set_flag (flag::D, overflow);
    set_flag (flag::C, carry_out != borrow_flag);
    return sum;
  }

  /**
   * @details
   * `Z` is 1 for equal bytes, and `C` when the first one is less. `S` and `D`
   * are unchanged.
   */
  void
  Cpu::compare_bytes (std::uint32_t x, std::uint32_t y)
  {
    set_flag (flag::Z, x == y);
    set_flag (flag::C, x < y);
  }

  /**
   * @details
   * `S` is the first bit of the result. `D` and `C` are unchanged.
   */
  void
  Cpu::set_zero_sign (std::uint64_t value, unsigned bits)
  {
    set_flag (flag::Z, value == 0);
    set_flag (flag::S, sign_bit (value, bits));
  }

  /**
   * @details
   * There is a trap when `D` is 1 and the mask `DB` is 0 (p. 109).
   */
  StepResult
  Cpu::overflow_check () const
  {
    if (!(flags_ & flag::D) || masks.binary)
      return {};
    return { Stop::trap, Trap::binary_overflow, "binary overflow" };
  }

} // namespace felix

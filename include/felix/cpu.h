#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "felix/instruction.h"
#include "felix/storage.h"

/**
 * @file
 * @brief The processor.
 * @details
 * It has the program status, the calculation of the addresses, the execution
 * of the instructions, and the record of each step, for the trace.
 */

/**
 * @brief The simulator of the Felix C-256.
 * @details
 * The names of the operation codes and of the flags are those of the book on
 * ASSIRIS from 1976, whose printed pages are given in the comments.
 */
namespace felix
{

  /**
   * @brief The condition flags.
   * @details
   * Each one is a bit of a mask, in the order used by the book: Z S D C.
   */
  namespace flag
  {
    /**
     * @var Z
     * @brief The flag `Z`, zero.
     * @details
     * It is 1 when the result is 0, or when the compared values are equal.
     */

    /**
     * @var S
     * @brief The flag `S`, sign.
     * @details
     * It is 1 for a negative result.
     */

    /**
     * @var D
     * @brief The flag `D`, overflow.
     * @details
     * The instructions that set it can also cause a trap; see
     * `OverflowMasks`.
     */

    /**
     * @var C
     * @brief The flag `C`, carry.
     * @details
     * After a subtraction or a comparison it is the borrow.
     */

    inline constexpr unsigned Z = 8, S = 4, D = 2, C = 1;
  } // namespace flag

  /**
   * @brief The overflow masks.
   * @details
   * A mask equal to 0 lets the overflow cause a trap, and 1 disables the trap
   * (p. 109). Initially all are 0.
   */
  struct OverflowMasks
  {
    /**
     * @brief The mask `DS`, for the floating point overflow.
     * @details
     * It can be loaded and stored, but no instruction of this version tests
     * it.
     */
    bool float_over = false;

    /**
     * @brief The mask `DI`, for the floating point underflow.
     * @details
     * It can be loaded and stored, but no instruction of this version tests
     * it.
     */
    bool float_under = false;

    /**
     * @brief The mask `DD`, for the decimal overflow.
     * @details
     * It is tested by the decimal instructions.
     */
    bool decimal = false;

    /**
     * @brief The mask `DB`, for the binary overflow.
     * @details
     * It is tested by the binary arithmetic instructions, and by the numeric
     * shifts to the left.
     */
    bool binary = false;

    /**
     * @brief Gets the four masks as a number.
     * @details
     * The order is that of the status and of the memory: DS, DI, DD, and DB,
     * where DB is the least significant bit.
     * @par Parameters
     *  None.
     * @return The masks, from 0 to 15.
     */
    unsigned
    bits () const
    {
      return (float_over ? 8u : 0u) | (float_under ? 4u : 0u)
             | (decimal ? 2u : 0u) | (binary ? 1u : 0u);
    }

    /**
     * @brief Changes the four masks.
     * @details
     * The order is that of `bits()`.
     * @param [in] bits The masks; only the last 4 bits count.
     * @par Returns
     *  Nothing.
     */
    void
    set_bits (unsigned bits)
    {
      float_over = bits & 8;
      float_under = bits & 4;
      decimal = bits & 2;
      binary = bits & 1;
    }
  };

  /**
   * @brief The reason for which an instruction stops the simulated program.
   * @details
   * It separates what the machine does from the limits of the simulator, and
   * from those of the book.
   */
  enum class Stop : std::uint8_t
  {
    /** The instruction was completed. */
    none,
    /** The machine itself would trap here ("derutare"). */
    trap,
    /** This version does not execute the instruction yet. */
    not_implemented,
    /** The book does not say what the machine does here. */
    undocumented,
  };

  /**
   * @brief The cause of a trap.
   * @details
   * It is meaningful only together with `Stop::trap`.
   */
  enum class Trap : std::uint8_t
  {
    /** There is no trap. */
    none,
    /** One of the 25 codes used neither by the machine, nor by `CSV`. */
    undefined_code,
    /** More than 5 levels of indirect addressing. */
    indirect_levels,
    /** `D` was set by a binary instruction, while the mask `DB` was 0. */
    binary_overflow,
    /** `D` was set by a decimal instruction, while the mask `DD` was 0. */
    decimal_overflow,
  };

  /**
   * @brief The result of the execution of an instruction.
   * @details
   * The library does not print, and does not exit; the program that uses it
   * decides what to do with the result.
   */
  struct StepResult
  {
    /**
     * @brief The reason of the stop.
     * @details
     * It is `Stop::none` when the program can continue.
     */
    Stop stop = Stop::none;

    /**
     * @brief The cause of the trap.
     * @details
     * It is `Trap::none` when the stop is not a trap.
     */
    Trap trap = Trap::none;

    /**
     * @brief The explanation of the stop.
     * @details
     * It is empty when the instruction was completed.
     */
    std::string message;

    /**
     * @brief Tells whether the instruction was completed.
     * @details
     * Otherwise the simulated program must not continue.
     * @par Parameters
     *  None.
     * @retval true The instruction was completed.
     * @retval false The instruction stopped the program.
     */
    bool
    completed () const
    {
      return stop == Stop::none;
    }
  };

  /**
   * @brief What one step did.
   * @details
   * It is prepared only when `Cpu::on_step` is set, and it is used by the
   * trace.
   */
  struct StepRecord
  {
    /**
     * @brief The address of the instruction.
     * @details
     * It is the value of P before the step. After an `EXU`, it is still the
     * address of the `EXU`.
     */
    std::uint32_t address = 0;

    /**
     * @brief The instruction that was executed.
     * @details
     * After an `EXU`, it is its target.
     */
    Instruction instruction;

    /**
     * @brief The number of `EXU` that led to the instruction.
     * @details
     * It is 0 for an instruction executed directly.
     */
    unsigned execute_links = 0;

    /**
     * @brief The calculated address.
     * @details
     * It has 24 bits. It remains 0, or that of the last `EXU`, when the
     * program stops before the calculation.
     */
    std::uint32_t effective = 0;

    /**
     * @brief The changes of the registers and of the memory.
     * @details
     * They are in the order of the execution.
     */
    std::vector<Write> writes;

    /**
     * @brief The condition flags after the step.
     * @details
     * They are combined as in `Cpu::flags()`.
     */
    unsigned flags = 0;

    /**
     * @brief The value of P after the step.
     * @details
     * It is equal to `address` when the instruction stopped the program.
     */
    std::uint32_t next = 0;

    /**
     * @brief The result of the step.
     * @details
     * It is the one returned by `Cpu::step()`.
     */
    StepResult result;
  };

  /**
   * @brief Formats a step, as a line of the trace.
   * @param [in] record What the step did.
   * @return The text, without an end of line.
   */
  std::string
  to_string (const StepRecord& record);

  /**
   * @brief Formats the condition flags.
   * @param [in] flags The flags; only the last 4 bits count.
   * @return Four binary digits, in the order Z S D C.
   */
  std::string
  flags_to_string (unsigned flags);

  /**
   * @brief The processor, with its memory and registers.
   * @details
   * A program is loaded in `storage`, then P receives its start address, and
   * then the program is executed with `step()` or with `run()`.
   */
  class Cpu
  {
  public:
    /**
     * @brief The memory and the general registers.
     * @details
     * It is public, so that the loaders and the tests can prepare a program,
     * and examine its results.
     */
    Storage storage;

    /**
     * @brief The overflow masks.
     * @details
     * They can also be changed by the program, with `LDTM`.
     */
    OverflowMasks masks;

    /**
     * @brief Gets the program counter, P.
     * @details
     * It is the address of the next instruction. After a stop, it is that of
     * the instruction that caused the stop.
     * @par Parameters
     *  None.
     * @return An address of 18 bits.
     */
    std::uint32_t
    p () const
    {
      return p_;
    }

    /**
     * @brief Changes the program counter, P.
     * @details
     * The address is cut to 18 bits. It is not aligned; the instruction is
     * fetched from the word that contains the address.
     * @param [in] address The address of the next instruction.
     * @par Returns
     *  Nothing.
     */
    void
    set_p (std::uint32_t address)
    {
      p_ = address & address_mask;
    }

    /**
     * @brief Gets the condition flags.
     * @details
     * It is a combination of `flag::Z`, `flag::S`, `flag::D`, and `flag::C`.
     * @par Parameters
     *  None.
     * @return The flags, from 0 to 15.
     */
    unsigned
    flags () const
    {
      return flags_;
    }

    /**
     * @brief Changes all the condition flags.
     * @details
     * The flags are combined as in `flags()`.
     * @param [in] flags The flags; only the last 4 bits count.
     * @par Returns
     *  Nothing.
     */
    void
    set_flags (unsigned flags)
    {
      flags_ = flags & 15;
    }

    /**
     * @brief Executes one instruction.
     * @par Parameters
     *  None.
     * @return The result; when it is not completed, P still has the address
     *  of the instruction that caused the stop.
     */
    StepResult
    step ();

    /**
     * @brief The result of the execution of several instructions.
     * @details
     * When the end was not reached, and the last step was completed, the
     * limit of the number of steps stopped the execution.
     */
    struct RunResult
    {
      /**
       * @brief The result of the last step.
       * @details
       * It is also completed when no instruction was executed.
       */
      StepResult last;

      /**
       * @brief The number of instructions that were completed.
       * @details
       * It does not include the one that stopped the program.
       */
      std::uint64_t steps = 0;

      /**
       * @brief The end address was reached.
       * @details
       * It is false after a stop. It can also be true without any step, when
       * the program was already at the end.
       */
      bool reached_end = false;
    };

    /**
     * @brief Executes instructions until an address, a stop, or a limit.
     * @param [in] end The address where the execution must end; the
     *  instruction at this address is not executed.
     * @param [in] max_steps The maximum number of instructions.
     * @return The number of steps, and why the execution ended.
     */
    RunResult
    run (std::uint32_t end, std::uint64_t max_steps = 1'000'000);

    /**
     * @brief The function called after each step.
     * @details
     * It is also called for the step that stops the program. When it is
     * empty, the steps are not recorded, and the execution is faster.
     */
    std::function<void (const StepRecord&)> on_step;

  private:
    /**
     * @brief A calculated address.
     * @details
     * The decimal instructions also need the field `Q` of the word that gave
     * the address, since it is the length of their operand (table 3.10,
     * p. 204).
     */
    struct Address
    {
      /**
       * @brief The address.
       * @details
       * It has 24 bits. The immediate instructions use them all, and the
       * others only the last 18.
       */
      std::uint32_t a = 0;

      /**
       * @brief The field `Q` of the word that gave the address.
       * @details
       * The word is the instruction, or, with indirect addressing, the last
       * indirect word.
       */
      unsigned q = 0;
    };

    /**
     * @brief Calculates the address of an instruction.
     * @param [in] in The instruction.
     * @return The address, or nothing when there are more than 5 levels of
     *  indirect addressing.
     */
    std::optional<Address>
    effective_address (const Instruction& in) const;

    /**
     * @brief Executes an instruction, after the calculation of its address.
     * @param [in] in The instruction, which is not `EXU`.
     * @param [in] address The calculated address.
     * @return The result.
     */
    StepResult
    execute (const Instruction& in, const Address& address);

    /**
     * @brief Executes `ANALN` or `ANALD`.
     * @param [in] in The instruction.
     * @param [in] a The address of the instruction to analyse.
     * @return The result.
     */
    StepResult
    analyse (const Instruction& in, std::uint32_t a);

    /**
     * @brief Executes `MVSL`, `MVSR`, `CYBL`, or `CYBR`.
     * @param [in] in The instruction.
     * @param [in] a The calculated address: that of the destination, or, for
     *  the last two, the character, in its last byte.
     * @return The result.
     */
    StepResult
    move_or_copy (const Instruction& in, std::uint32_t a);

    /**
     * @brief Executes `CPSL` or `CPSR`.
     * @param [in] in The instruction.
     * @param [in] a The address of the second string.
     * @return The result.
     */
    StepResult
    compare_strings (const Instruction& in, std::uint32_t a);

    /**
     * @brief Executes `TRTL` or `TRTR`.
     * @param [in] in The instruction.
     * @param [in] a The address of the parameters.
     * @return The result.
     */
    StepResult
    translate_and_test (const Instruction& in, std::uint32_t a);

    /**
     * @brief Executes a decimal instruction, except `SHD`.
     * @param [in] in The instruction.
     * @param [in] address The address of the first operand, and its length.
     * @return The result.
     */
    StepResult
    decimal (const Instruction& in, const Address& address);

    /**
     * @brief Executes `SHD`.
     * @param [in] in The instruction.
     * @param [in] a The calculated address, which describes the shift.
     * @return The result.
     */
    StepResult
    decimal_shift (const Instruction& in, std::uint32_t a);

    /**
     * @brief Sets the flags after a decimal instruction.
     * @param [in] zero The result is 0.
     * @param [in] negative The sign of the result is minus.
     * @param [in] overflow The result does not fit, or cannot be calculated.
     * @return The result of the instruction, which can be a trap.
     */
    StepResult
    decimal_flags (bool zero, bool negative, bool overflow);

    /**
     * @brief Executes `SH2`, `SH4`, or `SH8`.
     * @param [in] in The instruction.
     * @param [in] a The calculated address, which describes the shift.
     * @param [in] bits The length of the operand: 16, 32, or 64.
     * @return The result.
     */
    StepResult
    shift (const Instruction& in, std::uint32_t a, unsigned bits);

    /**
     * @brief Executes `DV2`, `DV4`, or `DVU2`.
     * @param [in] in The instruction.
     * @param [in] a The address of the divisor.
     * @return The result.
     */
    StepResult
    divide (const Instruction& in, std::uint32_t a);

    /**
     * @brief Loads the registers from consecutive words, for `LDM`.
     * @param [in] last The number of the last register; the first is R0.
     * @param [in] a The address of the first word.
     * @par Returns
     *  Nothing.
     */
    void
    load_multiple (unsigned last, std::uint32_t a);

    /**
     * @brief Stores the registers in consecutive words, for `STM`.
     * @param [in] last The number of the last register; the first is R0.
     * @param [in] a The address of the first word.
     * @par Returns
     *  Nothing.
     */
    void
    store_multiple (unsigned last, std::uint32_t a);

    /**
     * @brief Executes `BDF` or `BDT`.
     * @param [in] r The register with the decrement, the mask, and the count.
     * @param [in] a The address of the branch.
     * @param [in] wanted True for `BDT`, and false for `BDF`.
     * @par Returns
     *  Nothing.
     */
    void
    branch_decrement (unsigned r, std::uint32_t a, bool wanted);

    /**
     * @brief Adds two numbers, and sets the four flags.
     * @param [in] x The first number.
     * @param [in] y The second number.
     * @param [in] bits The length of the numbers: 16, 32, or 64.
     * @return The sum, cut to the length.
     */
    std::uint64_t
    add (std::uint64_t x, std::uint64_t y, unsigned bits);

    /**
     * @brief Subtracts two numbers, and sets the four flags.
     * @param [in] x The number from which to subtract.
     * @param [in] y The number to subtract.
     * @param [in] bits The length of the numbers: 16, 32, or 64.
     * @return The difference, cut to the length.
     */
    std::uint64_t
    subtract (std::uint64_t x, std::uint64_t y, unsigned bits);

    /**
     * @brief Adds two numbers and a carry, and sets the four flags.
     * @param [in] x The first number.
     * @param [in] y The second number.
     * @param [in] carry The carry to add.
     * @param [in] bits The length of the numbers: 16, 32, or 64.
     * @param [in] borrow_flag Set `C` to the opposite of the carry.
     * @return The sum, cut to the length.
     */
    std::uint64_t
    add_with_carry (std::uint64_t x, std::uint64_t y, bool carry,
                    unsigned bits, bool borrow_flag);

    /**
     * @brief Compares two bytes without sign, and sets `Z` and `C`.
     * @param [in] x The first byte.
     * @param [in] y The second byte.
     * @par Returns
     *  Nothing.
     */
    void
    compare_bytes (std::uint32_t x, std::uint32_t y);

    /**
     * @brief Changes some of the flags.
     * @details
     * The other flags remain as they are.
     * @param [in] mask The flags to change.
     * @param [in] on The new value.
     * @par Returns
     *  Nothing.
     */
    void
    set_flag (unsigned mask, bool on)
    {
      flags_ = on ? flags_ | mask : flags_ & ~mask;
    }

    /**
     * @brief Sets `Z` and `S` for a result.
     * @param [in] value The result.
     * @param [in] bits The length of the result: 8, 16, 32, or 64.
     * @par Returns
     *  Nothing.
     */
    void
    set_zero_sign (std::uint64_t value, unsigned bits);

    /**
     * @brief Verifies if the flag `D` must cause a trap.
     * @par Parameters
     *  None.
     * @return A trap, or the result of a completed instruction.
     */
    StepResult
    overflow_check () const;

    /**
     * @brief Continues the program from another address.
     * @details
     * The last bit of the address is ignored (p. 184).
     * @param [in] a The address, always in the memory.
     * @par Returns
     *  Nothing.
     */
    void
    jump (std::uint32_t a)
    {
      p_ = a & address_mask & ~1u;
    }

    /**
     * @brief The program counter, P.
     * @details
     * It has 18 bits. During a step it already has the address after the
     * instruction.
     */
    std::uint32_t p_ = 0;

    /**
     * @brief The condition flags.
     * @details
     * They are combined as in `flags()`.
     */
    unsigned flags_ = 0;
  };

} // namespace felix

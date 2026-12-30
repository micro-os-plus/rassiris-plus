#pragma once

/**
 * @file
 * @brief The choices that the book does not settle.
 * @details
 * If a better source is found, this is the first file to review. The evidence
 * for each choice is in `maintenance/docs/IMPLEMENTATION.md`.
 */

/**
 * @brief The choices that the book does not settle.
 * @details
 * Every point where the simulator or the assembler had to choose, because the
 * book is silent, ambiguous, or contradicts itself, has a number, used in the
 * other comments, in the tests, and in the documentation. Some of them are
 * constants, used by the code; the others are part of the structure of the
 * code, so they are only described here.
 *
 * @par The processor
 * - A1: see `indirect_address_bits`.
 * - A2: see `shift_overflow_traps` and `increment_overflow_traps`.
 * - A3: On a binary overflow trap, the result and the flags are already
 *   stored. P. 128 says that the sign is then given only by `S`, and p. 148
 *   prints such a result. The division is the exception: the book calls its
 *   result incorrect, so the registers are left unchanged, `D` is set, and
 *   `Z`, and for the signed divisions also `S`, are cleared.
 * - A4: see `max_execute_chain`.
 * - A5: see `odd_register_alignment`.
 *
 * @par The assembler
 * - A6: The constants `FX`, `FS`, and `FL` are rounded to nearest. The book
 *   does not say whether the assembler rounds or cuts them.
 * - A7: A machine instruction is aligned to a word, and its label has the
 *   aligned address. The book does not state it, but the program of p. 310
 *   has a text of 28 bytes at the address 3, followed by an instruction, and
 *   the absence of the alignment is mentioned as a particularity of `COM`
 *   (p. 59).
 * - A8: `EQU` can change the value of an identifier inside `DO`/`FIN`. Page
 *   62 forbids any change, but the example of p. 90, `I EQU I+1`, needs it.
 * - A9: In the zone of a literal of 3, 5, 6, or 7 bytes, extended to 4 or 8
 *   (p. 42), the value is at the left, because the address of the literal is
 *   that of the first byte, and the string instructions start from there.
 * - A10: The division in expressions ignores the remainder, so it rounds
 *   toward zero, like the instruction `DV4`. The book says only that the
 *   result is an integer (p. 45).
 * - A11: Without an expression in `END`, the program starts with the first
 *   machine instruction of the source.
 * - A12: The name of a control section can be used, without `REF`, in the
 *   other sections of the same module. Page 74 says only that the name is
 *   declared implicitly for the other sections, but the example of p. 86
 *   calls the section `SPR` from two sections that have no `REF`.
 * - A13: The code 5A is the exclamation mark. Annex 2 (p. 331) prints the
 *   vertical bar at both 4F and 5A. The value is not from the book, but from
 *   the EBCDIC of IBM.
 *
 * @par The strings, the decimal numbers, and the analysis
 * - A14: When a string ends without a stop by the test of `TRTL` or `TRTR`,
 *   `Z` and `C` keep the values of the last test. Figure 3.52 leaves them
 *   blank, but the program of p. 321 tests `Z` in this case.
 * - A15: An address below 64 in the middle of a string leaves the registers
 *   as they are during the execution: R unchanged, and in R+1 the number of
 *   characters done and remaining (p. 169, 170). `CPSL` and `CPSR` leave the
 *   flags of the last comparison; `TRTL` and `TRTR` also clear `D`, as there
 *   was no stop by the test. An address of the translation table below 64 is
 *   treated in the same way.
 * - A16: `PACK` ignores the left half of the bytes, except for the sign in
 *   the last one, like the program of p. 51 that simulates it.
 * - A17: The loss of zeros at the left is not a decimal overflow. The general
 *   rule (p. 203, 206) speaks only of numbers longer than the zone, but
 *   p. 205 says that the result is then correct, and the programs of p. 218
 *   and 219 lose such zeros with the trap enabled.
 * - A18: In the flag tables of the decimal instructions, a crossed zero means
 *   "any value", and not 0. `S` is therefore the sign of a null result too,
 *   except for `ADD`, `SBD`, and `CPD`, whose null result is always positive.
 * - A19: A decimal instruction reads the operands completely before it writes
 *   the result. The program of p. 220 packs numbers over themselves.
 * - A20: A decimal instruction with a zone that starts below 64 has no
 *   effect, and does not change the flags. The book says only that it stops.
 * - A21: `LDDA` clears the bits of the register that it does not load, as
 *   `ANALD` does (p. 169).
 * - A22: `ANALN` and `ANALD` with an odd register do not change the flags.
 *   The book gives only the registers (p. 168).
 * - A23: The signs of the results are always C and D, also for `PACK`, `ZAD`,
 *   and `SHD`, which only move the number. P. 202 says it for all the
 *   operations, but the program of p. 51 keeps the sign F.
 */
namespace felix::assumptions
{

  /**
   * @brief A1. The width of the address in an indirect word.
   * @details
   * Figure 3.2 draws 16 bits, but `BRU *4*R`, which returns to an address of
   * 18 bits (p. 184), and `PACK,0 *ADI,7` (p. 220) only work if the word has
   * a longer one.
   */
  inline constexpr int indirect_address_bits = 24;

  /**
   * @brief A2. A numeric shift to the left can cause an overflow trap.
   * @details
   * The book states the general rule, that an overflow with the mask `DB`
   * equal to 0 causes a trap (p. 109), but does not repeat it for the shifts.
   * The flag `D` is set regardless of this choice.
   */
  inline constexpr bool shift_overflow_traps = true;

  /**
   * @brief A2. `IC2` and `IC4` can cause an overflow trap.
   * @details
   * As for the shifts, the book does not repeat the general rule. The flag
   * `D` is set regardless of this choice.
   */
  inline constexpr bool increment_overflow_traps = true;

  /**
   * @brief A4. The maximum number of `EXU` in a chain.
   * @details
   * An `EXU` that reaches itself would never end. This is a limit of the
   * simulator, not of the machine; after it, the program is stopped.
   */
  inline constexpr int max_execute_chain = 1024;

  /**
   * @brief A5. The alignment of a double word, with an odd register.
   * @details
   * With an odd R, `LD8`, `LDC8`, `AD8`, and `SB8` become word operations
   * (p. 114, 130), so their address is aligned to 4, and not to 8.
   */
  inline constexpr unsigned odd_register_alignment = 4;

} // namespace felix::assumptions

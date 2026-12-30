#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

/**
 * @file
 * @brief The instruction word, and the table of the operation codes.
 * @details
 * It is used by the processor, by the trace, and by the assembler.
 */

namespace felix
{

  /**
   * @brief The fields of an instruction word.
   * @details
   * The bits are numbered as in the book, where the bit 0 is the most
   * significant one:
   *
   * @code{.txt}
   *   0   1..3   4..7   8   9..15   16..31
   *   I    B      Q     X     F       D
   * @endcode
   */
  struct Instruction
  {
    /**
     * @brief The indirect addressing, the bit `I`.
     * @details
     * When it is set, the word at the address is another address.
     */
    bool indirect = false;

    /**
     * @brief The base, the field `B`.
     * @details
     * It is 0 for no base; any other value names the register `B + 8`.
     */
    unsigned base = 0;

    /**
     * @brief The field `Q`.
     * @details
     * It is a register, an index register, a mask, a count, or a length,
     * depending on the instruction and on the bit `X`; see `r()`.
     */
    unsigned q = 0;

    /**
     * @brief The indexing, the bit `X`.
     * @details
     * When it is set, `Q` names the index register.
     */
    bool indexed = false;

    /**
     * @brief The operation code, the field `F`.
     * @details
     * It has 7 bits, and it can be one of the unused codes; see
     * `find_op()`.
     */
    unsigned code = 0;

    /**
     * @brief The displacement, the field `D`.
     * @details
     * It has 16 bits, without a sign.
     */
    std::uint32_t displacement = 0;

    /**
     * @brief Separates the fields of a word.
     * @param [in] word The instruction word.
     * @return The fields.
     */
    static Instruction
    decode (std::uint32_t word);

    /**
     * @brief Combines the fields into a word.
     * @par Parameters
     *  None.
     * @return The instruction word.
     */
    std::uint32_t
    encode () const;

    /**
     * @brief Gets the working register, the mask, or the count.
     * @details
     * An indexed instruction has no place for it, and behaves as if it were
     * 0 (p. 100).
     * @par Parameters
     *  None.
     * @return The field `Q`, or 0 when the instruction is indexed.
     */
    unsigned
    r () const
    {
      return indexed ? 0 : q;
    }

    /**
     * @brief Compares two instructions.
     * @details
     * They are equal when all the fields are equal. The parameter is the
     * instruction to compare with.
     * @retval true The instructions are equal.
     * @retval false The instructions are different.
     */
    bool
    operator== (const Instruction&) const
        = default;
  };

  /**
   * @brief The operation codes.
   * @details
   * The names are those of the book, in upper case. The values are those of
   * annex 1 (p. 326 to 329). R is the working register, A is the calculated
   * address, and "the operand" is what is stored at A.
   */
  enum class Op : std::uint8_t
  {
    /** Logical AND, on a halfword. */
    EX2 = 0x01,
    /** Logical AND, on a word. */
    EX4 = 0x02,
    /** Logical OR, on a halfword. */
    MG2 = 0x05,
    /** Logical OR, on a word. */
    MG4 = 0x06,
    /** Loads a halfword in the right half of R, and 0 in the left one. */
    LDL2 = 0x08,
    /** Loads a halfword in the left half of R. */
    LDH2 = 0x09,
    /** Loads a word. */
    LD4 = 0x0A,
    /** Loads a double word in R and R+1. */
    LD8 = 0x0B,
    /** Loads a word, and sets its first bit in the memory. */
    LAS = 0x0C,
    /** Logical exclusive OR, on a halfword. */
    EO2 = 0x0D,
    /** Logical exclusive OR, on a word. */
    EO4 = 0x0E,
    /** Compares two bytes, without sign. */
    CP1 = 0x10,
    /** Compares two halfwords, with sign. */
    CP2 = 0x11,
    /** Compares two words, with sign. */
    CP4 = 0x12,
    /** Compares two double words, with sign. */
    CP8 = 0x13,
    /** Subtracts a halfword from the left half of R. */
    SBH2 = 0x15,
    /** Subtracts a word. */
    SB4 = 0x16,
    /** Subtracts a double word from R and R+1. */
    SB8 = 0x17,
    /** Loads a byte in the first byte of R. */
    LD1 = 0x18,
    /** Loads the complement of a halfword in the left half of R. */
    LDC2 = 0x19,
    /** Loads the complement of a word. */
    LDC4 = 0x1A,
    /** Loads the complement of a double word in R and R+1. */
    LDC8 = 0x1B,
    /** Adds a halfword, without sign, to R. */
    ADL2 = 0x1C,
    /** Adds a halfword to the left half of R. */
    ADH2 = 0x1D,
    /** Adds a word. */
    AD4 = 0x1E,
    /** Adds a double word to R and R+1. */
    AD8 = 0x1F,
    /** Shifts the left half of R. */
    SH2 = 0x20,
    /** Shifts R. */
    SH4 = 0x21,
    /** Normalises a floating point number; not executed yet. */
    NF4 = 0x22,
    /** Compares the first byte of R with the last byte of A. */
    CP1I = 0x24,
    /** Subtracts A from R. */
    SB4I = 0x26,
    /** Adds A to R. */
    AD4I = 0x27,
    /** Loads the last byte of A in the first byte of R. */
    LD1I = 0x28,
    /** Loads the last two bytes of A in the left half of R. */
    LD2I = 0x29,
    /** Loads A in R. */
    LD4I = 0x2A,
    /** Loads in R the length and the address of a decimal operand. */
    LDDA = 0x2B,
    /** Loads the registers from R0 to R. */
    LDM = 0x2C,
    /** Stores the registers from R0 to R. */
    STM = 0x2D,
    /** Calls the monitor; not executed yet. */
    CSV = 0x2E,
    /** Multiplies two halfwords, as fractions with sign. */
    MP2 = 0x30,
    /** Multiplies two halfwords, as integers without sign. */
    MPU2 = 0x31,
    /** Divides a word by a halfword, as fractions with sign. */
    DV2 = 0x32,
    /** Divides a word by a halfword, as integers without sign. */
    DVU2 = 0x33,
    /** Branches if all the flags selected by the mask are 0. */
    BCF = 0x34,
    /** Branches if at least one flag selected by the mask is 1. */
    BCT = 0x35,
    /** Decrements a count, and branches, if the selected flags are 0. */
    BDF = 0x36,
    /** Decrements a count, and branches, if a selected flag is 1. */
    BDT = 0x37,
    /** Branches always. */
    BRU = 0x38,
    /** Branches, and keeps the return address in R. */
    BAL = 0x39,
    /** Executes the instruction at A. */
    EXU = 0x3A,
    /** Analyses the address of an instruction that is not decimal. */
    ANALN = 0x3C,
    /** Analyses the address and the length of a decimal instruction. */
    ANALD = 0x3D,
    /** Stores some of the overflow masks. */
    STTM = 0x40,
    /** Loads some of the overflow masks. */
    LDTM = 0x41,
    /** Stores some of the flags. */
    STC = 0x42,
    /** Loads some of the flags. */
    LDC = 0x43,
    /** Stores the bits of a halfword selected by a mask. */
    STS2 = 0x44,
    /** Loads the bits of a halfword selected by a mask. */
    LDS2 = 0x45,
    /** Adds a number from 0 to 15 to a halfword of the memory. */
    IC2 = 0x46,
    /** Adds a number from 0 to 15 to a word of the memory. */
    IC4 = 0x47,
    /** Moves a string, from right to left. */
    MVSL = 0x48,
    /** Moves a string, from left to right. */
    MVSR = 0x49,
    /** Fills a string with a character, from right to left. */
    CYBL = 0x4A,
    /** Fills a string with a character, from left to right. */
    CYBR = 0x4B,
    /** Compares two strings, from right to left. */
    CPSL = 0x4C,
    /** Compares two strings, from left to right. */
    CPSR = 0x4D,
    /** Translates and tests a string, from right to left. */
    TRTL = 0x4E,
    /** Translates and tests a string, from left to right. */
    TRTR = 0x4F,
    /** An input/output instruction, not executed yet. */
    RD = 0x50,
    /** An input/output instruction, not executed yet. */
    WD = 0x51,
    /** An input/output instruction, not executed yet. */
    SIO = 0x52,
    /** An input/output instruction, not executed yet. */
    HIO = 0x53,
    /** An input/output instruction, not executed yet. */
    TIO = 0x54,
    /** An input/output instruction, not executed yet. */
    TDV = 0x55,
    /** An input/output instruction, not executed yet. */
    AIO = 0x56,
    /** Waits for an interrupt; privileged, not executed. */
    WT = 0x57,
    /** Stores the first byte of R. */
    ST1 = 0x58,
    /** Stores the left half of R. */
    STH2 = 0x59,
    /** Stores R. */
    ST4 = 0x5A,
    /** Stores R and R+1. */
    ST8 = 0x5B,
    /** Stores the address of the next instruction. */
    STPA = 0x5C,
    /** Loads the protection keys; privileged, not executed. */
    LPK = 0x5D,
    /** Loads the status; privileged, not executed. */
    LPS = 0x5E,
    /** Shifts a decimal number. */
    SHD = 0x5F,
    /** Moves a decimal number to a zone of another length. */
    ZAD = 0x60,
    /** Adds two decimal numbers. */
    ADD = 0x61,
    /** Subtracts two decimal numbers. */
    SBD = 0x62,
    /** Compares two decimal numbers. */
    CPD = 0x63,
    /** Multiplies two decimal numbers. */
    MPD = 0x64,
    /** Divides two decimal numbers. */
    DVD = 0x65,
    /** Converts a decimal number from zoned to packed. */
    PACK = 0x66,
    /** Converts a decimal number from packed to zoned. */
    UNPK = 0x67,
    /** Divides a double word by a word, as fractions with sign. */
    DV4 = 0x68,
    /** Multiplies two words, as fractions with sign. */
    MP4 = 0x69,
    /** Shifts R and R+1. */
    SH8 = 0x6B,
    /** Adds two short floating point numbers; not executed yet. */
    ADF4 = 0x6C,
    /** Subtracts two short floating point numbers; not executed yet. */
    SBF4 = 0x6D,
    /** Multiplies two short floating point numbers; not executed yet. */
    MPF4 = 0x6E,
    /** Divides two short floating point numbers; not executed yet. */
    DVF4 = 0x6F,
    /** Adds two long floating point numbers; not executed yet. */
    ADF8 = 0x7C,
    /** Subtracts two long floating point numbers; not executed yet. */
    SBF8 = 0x7D,
    /** Multiplies two long floating point numbers; not executed yet. */
    MPF8 = 0x7E,
    /** Divides two long floating point numbers; not executed yet. */
    DVF8 = 0x7F,
  };

  /**
   * @brief How this version treats an operation code.
   * @details
   * Only the instructions of the first kind are executed; the others stop
   * the simulated program.
   */
  enum class Support : std::uint8_t
  {
    /** It is executed. */
    core,
    /** It is an instruction that is not executed yet. */
    planned,
    /** It needs parts of the status that the book does not describe. */
    privileged,
    /** It is not wired in the machine, but handled by the monitor (CSV). */
    monitor,
  };

  /**
   * @brief The description of an operation code.
   * @details
   * The table returned by `op_table()` has one for each code in use.
   */
  struct OpInfo
  {
    /**
     * @brief The operation code.
     * @details
     * Its value is that of the field `F` of the instruction word.
     */
    Op op;

    /**
     * @brief The mnemonic.
     * @details
     * It is the name of the enumerator, without the extended mnemonics of
     * the assembler.
     */
    std::string_view name;

    /**
     * @brief How this version treats the instruction.
     * @details
     * The processor verifies it before the calculation of the address.
     */
    Support support;
  };

  /**
   * @brief Gets the descriptions of the operation codes.
   * @par Parameters
   *  None.
   * @return The 102 machine instructions of annex 1, in the order of the
   *  codes, and then `CSV`.
   */
  std::span<const OpInfo>
  op_table ();

  /**
   * @brief Finds the description of an operation code.
   * @param [in] code The code, normally from 0 to 127.
   * @return A pointer to an entry of the table, or null when the code is not
   *  used.
   */
  const OpInfo*
  find_op (unsigned code);

  /**
   * @brief Tells whether the field `Q` can be the length of the operand.
   * @param [in] op The operation code.
   * @retval true It is a decimal instruction with a length.
   * @retval false It is another instruction, including `SHD`.
   */
  bool
  has_decimal_length (Op op);

  /**
   * @brief Formats an instruction, in a form similar to its source.
   * @param [in] in The instruction.
   * @return The text, for example `LD4,0 11.X'004C',7`.
   */
  std::string
  to_string (const Instruction& in);

} // namespace felix

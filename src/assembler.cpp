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

#include "felix/assembler.h"

#include "constants.h"
#include "felix/instruction.h"
#include "source-text.h"

#include <algorithm>
#include <bit>
#include <climits>
#include <cstdio>
#include <map>
#include <set>
#include <span>
#include <utility>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The implementation of the assembler.
 * @details
 * The format of the source text and the constants are in their own files.
 */

namespace felix::assembler
{
  // --------------------------------------------------------------------------

  namespace
  {
    // ------------------------------------------------------------------------
    // The machine instructions.

    /**
     * @brief The forms of the external format of an instruction.
     * @details
     * They differ in the parameters of the command, and in the fields that
     * the assembler completes (p. 102 to 106, and annex 1).
     */
    enum class form : std::uint8_t
    {
      /** `F,R *Rb.D,X` */
      ordinary,
      /** `F *Rb.D,X`, for BRU, EXU, and STPA. */
      no_register,
      /** `F,0,L Rb.D`, or the ordinary form with an indirect address. */
      decimal,
      /** `SHD,0 V`, or the ordinary form with an indirect address. */
      decimal_shift,
      /** `F,R V,X`, an extended mnemonic; the code of the shift is added. */
      shift,
      /** `F *Rb.D`, an extended mnemonic; the mask is added. */
      branch,
      /** `WT`, with no argument. */
      wait,
      /** `CSV exp1[,exp2]` */
      supervisor,
    };

    /**
     * @brief A mnemonic.
     * @details
     * Several mnemonics can have the same operation code (p. 106).
     */
    struct mnemonic
    {
      /**
       * @brief The name used in the command zone.
       * @details
       * It is in capital letters.
       */
      std::string_view name;

      /**
       * @brief The operation code.
       * @details
       * It is that of the equivalent machine instruction.
       */
      Op op;

      /**
       * @brief The external format.
       * @details
       * It decides how the parameters and the argument are interpreted.
       */
      form format;

      /**
       * @brief What an extended mnemonic adds.
       * @details
       * It is the mask of a branch, or the code of a shift; it is 0 for the
       * machine instructions.
       */
      unsigned extra;
    };

    /**
     * @brief The extended mnemonics.
     * @details
     * The table is on p. 329 and 330.
     */
    constexpr mnemonic extended_mnemonics[]{
      { "SLL2", Op::SH2, form::shift, 0x000 },
      { "SLA2", Op::SH2, form::shift, 0x200 },
      { "SLC2", Op::SH2, form::shift, 0x100 },
      { "SRA2", Op::SH2, form::shift, 0x600 },
      { "SRL2", Op::SH2, form::shift, 0x400 },
      { "SRC2", Op::SH2, form::shift, 0x500 },
      { "SN2", Op::SH2, form::shift, 0x800 },
      { "SLL4", Op::SH4, form::shift, 0x000 },
      { "SLA4", Op::SH4, form::shift, 0x200 },
      { "SLC4", Op::SH4, form::shift, 0x100 },
      { "SRA4", Op::SH4, form::shift, 0x600 },
      { "SRL4", Op::SH4, form::shift, 0x400 },
      { "SRC4", Op::SH4, form::shift, 0x500 },
      { "SN4", Op::SH4, form::shift, 0x800 },
      { "SLA8", Op::SH8, form::shift, 0x200 },
      { "SRA8", Op::SH8, form::shift, 0x600 },
      { "SLL8", Op::SH8, form::shift, 0x000 },
      { "SRL8", Op::SH8, form::shift, 0x400 },
      { "SLC8", Op::SH8, form::shift, 0x100 },
      { "SRC8", Op::SH8, form::shift, 0x500 },
      { "BZ", Op::BCT, form::branch, 8 },
      { "BNZ", Op::BCF, form::branch, 8 },
      { "BGZ", Op::BCF, form::branch, 12 },
      { "BGEZ", Op::BCF, form::branch, 4 },
      { "BLZ", Op::BCT, form::branch, 4 },
      { "BLEZ", Op::BCT, form::branch, 12 },
      { "BOV", Op::BCT, form::branch, 2 },
      { "BNOV", Op::BCF, form::branch, 2 },
      { "BC", Op::BCT, form::branch, 1 },
      { "BNC", Op::BCF, form::branch, 1 },
      { "NOP", Op::BCT, form::branch, 0 },
    };

    /**
     * @brief The macro-instructions used in the book.
     * @details
     * They are recognised only to explain why they are not accepted.
     */
    constexpr std::string_view macro_instructions[]{
      "ASSIGN", "CALL", "CB",      "CLOSE", "DLT", "EXUP", "GET",  "IOC",
      "OPEN",   "PUT",  "RELEASE", "RFCOM", "RPL", "RST",  "SFD",  "SXR",
      "TERM",   "TIME", "TWB",     "TYPE",  "UFD", "VXR",  "WAIT", "WFCOM",
    };

    /**
     * @brief Finds a mnemonic.
     * @details
     * The format of a machine instruction follows from its operation code.
     * @param [in] name The name.
     * @return The mnemonic, or nothing.
     */
    std::optional<mnemonic>
    find_mnemonic (std::string_view name)
    {
      for (const mnemonic& m : extended_mnemonics)
        if (m.name == name)
          return m;
      for (const OpInfo& info : op_table ())
        {
          if (info.name != name)
            continue;
          form format = form::ordinary;
          switch (info.op)
            {
            case Op::BRU:
            case Op::EXU:
            case Op::STPA:
              format = form::no_register;
              break;
            case Op::WT:
              format = form::wait;
              break;
            case Op::CSV:
              format = form::supervisor;
              break;
            case Op::ADD:
            case Op::SBD:
            case Op::MPD:
            case Op::DVD:
            case Op::CPD:
            case Op::ZAD:
            case Op::PACK:
            case Op::UNPK:
            case Op::LDDA:
              format = form::decimal;
              break;
            case Op::SHD:
              format = form::decimal_shift;
              break;
            default:
              break;
            }
          return mnemonic{ info.name, info.op, format, 0 };
        }
      return std::nullopt;
    }

    /**
     * @brief Gets the length of the operand of an instruction.
     * @details
     * It is also the length and the alignment of a literal (p. 42).
     * @param [in] op The operation code.
     * @return 1, 2, 4, or 8 bytes, or 0 for the other instructions, whose
     *  literals have the length of the constant.
     */
    unsigned
    operand_size (Op op)
    {
      switch (op)
        {
        case Op::LD1:
        case Op::CP1:
        case Op::ST1:
          return 1;
        case Op::LDL2:
        case Op::LDH2:
        case Op::LDC2:
        case Op::ADL2:
        case Op::ADH2:
        case Op::SBH2:
        case Op::CP2:
        case Op::EX2:
        case Op::MG2:
        case Op::EO2:
        case Op::MP2:
        case Op::MPU2:
        case Op::DV2:
        case Op::DVU2:
        case Op::STH2:
        case Op::IC2:
        case Op::LDS2:
        case Op::STS2:
          return 2;
        case Op::LD4:
        case Op::LAS:
        case Op::LDC4:
        case Op::AD4:
        case Op::SB4:
        case Op::CP4:
        case Op::EX4:
        case Op::MG4:
        case Op::EO4:
        case Op::LDM:
        case Op::STM:
        case Op::ST4:
        case Op::IC4:
        case Op::DV4:
        case Op::MP4:
        case Op::ADF4:
        case Op::SBF4:
        case Op::MPF4:
        case Op::DVF4:
          return 4;
        case Op::LD8:
        case Op::LDC8:
        case Op::AD8:
        case Op::SB8:
        case Op::CP8:
        case Op::ST8:
        case Op::ADF8:
        case Op::SBF8:
        case Op::MPF8:
        case Op::DVF8:
          return 8;
        default:
          return 0;
        }
    }

    // ------------------------------------------------------------------------
    // The text of the statements.

    /**
     * @brief Tells whether a character can be in an identifier.
     * @details
     * The percent sign is considered a letter (p. 30).
     * @param [in] c The character.
     * @retval true It is a capital letter, a digit, or `%`.
     * @retval false It is another character.
     */
    constexpr bool
    is_word (char c)
    {
      return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '%';
    }

    /**
     * @brief Tells whether a text is an identifier.
     * @details
     * It has 1 to 8 letters and digits, and starts with a letter (p. 31).
     * @param [in] text The text.
     * @retval true It is an identifier.
     * @retval false It is not an identifier.
     */
    bool
    is_identifier (std::string_view text)
    {
      return !text.empty () && text.size () <= 8
             && !(text[0] >= '0' && text[0] <= '9')
             && std::all_of (text.begin (), text.end (), is_word);
    }

    /**
     * @brief Skips a text between apostrophes.
     * @details
     * Two consecutive apostrophes represent one (p. 40).
     * @param [in] text The text.
     * @param [in] begin The position of the first apostrophe.
     * @return The position after the last apostrophe.
     */
    std::size_t
    skip_quoted (std::string_view text, std::size_t begin)
    {
      for (std::size_t i = begin + 1; i < text.size (); ++i)
        if (text[i] == '\'')
          {
            if (i + 1 < text.size () && text[i + 1] == '\'')
              ++i;
            else
              return i + 1;
          }
      throw assembly_error ("the closing apostrophe is missing");
    }

    /**
     * @brief Skips a text between parentheses.
     * @details
     * The parentheses in character constants do not count.
     * @param [in] text The text.
     * @param [in] begin The position of the first parenthesis.
     * @return The position after the last parenthesis.
     */
    std::size_t
    skip_parentheses (std::string_view text, std::size_t begin)
    {
      unsigned depth = 0;
      for (std::size_t i = begin; i < text.size ();)
        {
          if (text[i] == '\'')
            {
              i = skip_quoted (text, i);
              continue;
            }
          if (text[i] == '(')
            ++depth;
          else if (text[i] == ')' && --depth == 0)
            return i + 1;
          ++i;
        }
      throw assembly_error ("the closing parenthesis is missing");
    }

    /**
     * @brief Finds a character outside constants and literals.
     * @details
     * It is used for the commas and the points that separate the fields.
     * @param [in] text The text.
     * @param [in] wanted The character.
     * @return The position, or `npos`.
     */
    std::size_t
    find_outside (std::string_view text, char wanted)
    {
      for (std::size_t i = 0; i < text.size ();)
        {
          if (text[i] == wanted)
            return i;
          if (text[i] == '\'')
            i = skip_quoted (text, i);
          else if (text[i] == '(')
            i = skip_parentheses (text, i);
          else
            ++i;
        }
      return std::string_view::npos;
    }

    /**
     * @brief Splits a zone into fields.
     * @details
     * Each comma announces a field, which can be empty.
     * @param [in] text The zone.
     * @return The fields, at least one.
     */
    std::vector<std::string>
    split (std::string_view text)
    {
      std::vector<std::string> fields;
      for (;;)
        {
          const std::size_t comma = find_outside (text, ',');
          fields.emplace_back (text.substr (0, comma));
          if (comma == std::string_view::npos)
            return fields;
          text.remove_prefix (comma + 1);
        }
    }

    /**
     * @brief Tells whether a field has an indirect address.
     * @details
     * An asterisk is an indirect address when an identifier or a constant
     * follows; otherwise it is the location counter (table 1.1, p. 46).
     * @param [in] field The field.
     * @retval true The first character is the mark of the indirect address.
     * @retval false The address is direct.
     */
    bool
    is_indirect (std::string_view field)
    {
      return field.size () > 1 && field[0] == '*'
             && (is_word (field[1]) || field[1] == '\'');
    }

    /**
     * @brief Increases a number to a multiple of another one.
     * @details
     * A number that is already a multiple does not change.
     * @param [in] value The number.
     * @param [in] unit The unit, not 0.
     * @return The multiple.
     */
    constexpr std::uint32_t
    align_up (std::uint32_t value, std::uint32_t unit)
    {
      return (value + unit - 1) / unit * unit;
    }

    // ------------------------------------------------------------------------
    // The values.

    /**
     * @brief A term known only when the program is linked or loaded.
     * @details
     * It becomes a relocation of the field where it is used.
     */
    struct reference
    {
      /**
       * @brief What to add.
       * @details
       * It is copied in the relocation.
       */
      relocation_kind kind;

      /**
       * @brief The identifier.
       * @details
       * It is empty when the term refers to the current segment.
       */
      std::string name;

      /**
       * @brief The term must be subtracted.
       * @details
       * It changes when the expression is subtracted from another one.
       */
      bool negative = false;
    };

    /**
     * @brief The value of an expression.
     * @details
     * The value is the sum of a number, of the addresses where some sections
     * will be, and of some external values.
     */
    struct value
    {
      /**
       * @brief The number.
       * @details
       * It is not used when `single` has a constant.
       */
      std::int32_t number = 0;
      /**
       * @brief How many times each origin is added.
       * @details
       * The modules are identified by their index, and the dummy sections by
       * negative numbers; see `assembly::origin()`. The number of times can be
       * negative, but not 0.
       */
      std::map<int, int> origins;

      /**
       * @brief The external terms.
       * @details
       * They become relocations of the field where the value is used.
       */
      std::vector<reference> references;

      /**
       * @brief The index of the last dummy section used.
       * @details
       * It is -1 when no identifier of a dummy section was used.
       */
      int dummy = -1;

      /**
       * @brief The expression is only one term, from that dummy section.
       * @details
       * The term is an identifier, or the location counter. An absolute
       * identifier of a dummy section still needs the base register of the
       * section.
       */
      bool only_dummy = false;

      /**
       * @brief The base register given by the expression itself.
       * @details
       * It exists for the constants `BA`, `SG`, and `SD`, for `%`, and for the
       * names of the segments.
       */
      std::optional<unsigned> base;

      /**
       * @brief The expression is a constant `RA`.
       * @details
       * Its address is used without a base register.
       */
      bool unbased = false;

      /**
       * @brief An identifier is defined later in the source.
       * @details
       * Such a value cannot be used where the first pass needs the number.
       */
      bool forward = false;

      /**
       * @brief The constant, when the expression is only a constant.
       * @details
       * It keeps the type and the length, which are necessary in `DATA`, and
       * in the literals.
       */
      std::optional<constant> single;

      /**
       * @brief Tells whether the value does not depend on addresses.
       * @details
       * The numbers of the segments are also considered addresses.
       * @par Parameters
       *  None.
       * @retval true The value is absolute.
       * @retval false The value is relocatable or external.
       */
      bool
      absolute () const
      {
        return origins.empty () && references.empty () && !base && !unbased;
      }
    };

    /**
     * @brief An identifier of a section.
     * @details
     * The identifiers are kept between the two passes.
     */
    struct definition
    {
      /**
       * @brief The value.
       * @details
       * During the second pass, it is that of the first pass until the
       * definition is met again.
       */
      value content;

      /**
       * @brief The last pass in which it was defined.
       * @details
       * It detects the double definitions, and the references to identifiers
       * defined later.
       */
      int pass = 0;

      /**
       * @brief It can be defined again.
       * @details
       * It is the label of `EQU`, or of `DO`.
       */
      bool variable = false;
    };

    /**
     * @brief A literal in the table of a module.
     * @details
     * The addresses are relative to the table.
     */
    struct literal
    {
      /**
       * @brief The content.
       * @details
       * It includes the zeros of an extended zone.
       */
      std::vector<std::uint8_t> bytes;

      /**
       * @brief The alignment, in bytes.
       * @details
       * It is the length of the operand of the instruction, or 1 when this is
       * not fixed.
       */
      unsigned alignment;

      /**
       * @brief The address, relative to the table.
       * @details
       * It is a multiple of the alignment.
       */
      std::uint32_t offset;

      /**
       * @brief The source text.
       * @details
       * It is used by the listing, without the letter `L` and the parentheses.
       */
      std::string text;
    };

    /**
     * @brief A module, while it is assembled.
     * @details
     * The final module is in the object.
     */
    struct module_state
    {
      /**
       * @brief The type of the sections.
       * @details
       * It is compared with that of the next section.
       */
      module_type type = module_type::program;

      /**
       * @brief The location counter.
       * @details
       * It is shared by all the sections of the module.
       */
      std::uint32_t counter = 0;

      /**
       * @brief The greatest value of the location counter.
       * @details
       * It does not include the literals.
       */
      std::uint32_t length = 0;

      /**
       * @brief The address of the table of literals.
       * @details
       * It is known only after the first pass.
       */
      std::uint32_t literals_address = 0;

      /**
       * @brief The length of the table of literals.
       * @details
       * It increases during the second pass.
       */
      std::uint32_t literals_length = 0;

      /**
       * @brief The literals.
       * @details
       * They are in the order of their first use, in the second pass.
       */
      std::vector<literal> literals;
    };

    /**
     * @brief A section.
     * @details
     * The sections are created in the first pass, and used again, in the same
     * order, in the second.
     */
    struct section
    {
      /**
       * @brief The label.
       * @details
       * It is empty for a section without a label.
       */
      std::string name;

      /**
       * @brief The index of the module.
       * @details
       * It is -1 for a dummy section.
       */
      int module = -1;

      /**
       * @brief The location counter of a dummy section.
       * @details
       * A control section uses that of its module.
       */
      std::uint32_t counter = 0;

      /**
       * @brief The identifiers defined in the section.
       * @details
       * They are kept from the first pass to the second.
       */
      std::map<std::string, definition, std::less<>> identifiers;

      /**
       * @brief The names of the identifiers, in the order of their definition.
       * @details
       * It gives the order of `object::symbols`.
       */
      std::vector<std::string> order;

      /**
       * @brief The names declared with `DEF`.
       * @details
       * For a control section, its label is also included.
       */
      std::set<std::string, std::less<>> external_definitions;

      /**
       * @brief The names declared with `REF`, or with `ENTREF`.
       * @details
       * They are searched after the identifiers of the section.
       */
      std::set<std::string, std::less<>> external_references;

      /**
       * @brief The names declared with `SEGREF`.
       * @details
       * They can be used as addresses, and in the constants `SD`.
       */
      std::set<std::string, std::less<>> segments;

      /**
       * @brief The names declared with `ENTREF`.
       * @details
       * Only they can be used in the constants `SG` and `SE`.
       */
      std::set<std::string, std::less<>> entries;

      /**
       * @brief The base registers declared with `USD`.
       * @details
       * The key is the name of the dummy section.
       */
      std::map<std::string, unsigned, std::less<>> dummy_bases;
    };

    /**
     * @brief A command defined with COM.
     * @details
     * The expressions are kept as text, since they can refer to the fields
     * of the statement that uses the command (p. 59 to 61).
     */
    struct user_command
    {
      /**
       * @brief The widths of the fields.
       * @details
       * They are in bits, with a total of at most 64.
       */
      std::vector<unsigned> widths;

      /**
       * @brief The expressions, as text.
       * @details
       * There can be fewer than the fields; those missing are 0.
       */
      std::vector<std::string> expressions;

      /**
       * @brief The index of the section with the definition.
       * @details
       * The identifiers of the expressions are also searched there.
       */
      std::size_t home;
    };

    /**
     * @brief A sequence DO/FIN that is being repeated.
     * @details
     * The label has the value of the counter.
     */
    struct repetition
    {
      /**
       * @brief The index of the first statement of the sequence.
       * @details
       * `FIN` returns to it.
       */
      std::size_t first;

      /**
       * @brief How many times to repeat.
       * @details
       * It is from 1 to 127.
       */
      int count;

      /**
       * @brief The number of the current repetition.
       * @details
       * The first one is 1.
       */
      int current;

      /**
       * @brief The label of `DO`.
       * @details
       * It is empty when the statement has no label.
       */
      std::string label;
    };

    /**
     * @brief Gets the number of a value, on a double word.
     * @details
     * A field of GEN or COM can have 64 bits, more than an expression, so an
     * integer constant alone is not limited to a word. The other constants
     * are.
     * @param [in] v The value.
     * @return The number.
     */
    std::int64_t
    wide_number (const value& v)
    {
      if (!v.single)
        return v.number;
      if (v.single->type != constant_type::integer)
        return to_number (*v.single);
      bool cut = false;
      std::uint64_t number = 0;
      for (const std::uint8_t byte : represent (*v.single, 8, cut))
        number = number << 8 | byte;
      return static_cast<std::int64_t> (number);
    }

    // ------------------------------------------------------------------------
    // The assembler.

    /**
     * @brief The state of an assembly.
     * @details
     * The first pass finds the values of the identifiers, and the second one
     * generates the text and the messages. Both execute the same statements
     * in the same order, so the location counters are the same.
     *
     * The member functions throw `assembly_error` for a mistake in the source;
     * `attempt()` transforms it into a message.
     */
    class assembly
    {
    public:
      assembly (std::string_view source, const options& opts);

      object
      run ();

    private:
      // The passes.
      void
      run_pass (int pass);
      void
      resolve_forward ();
      void
      process (const statement& st);
      void
      execute (const statement& st);
      void
      finish ();

      // The messages and the listing.
      void
      report (severity level, const std::string& text);
      void
      list (const statement& st);
      template <typename F>
      bool
      attempt (F&& action);

      // The sections and the location counter.
      section&
      current ();
      std::uint32_t&
      counter ();
      int
      origin () const;
      value
      location ();
      void
      set_counter (std::int64_t address);
      void
      align (std::uint32_t unit);
      void
      enter_section (const statement& st, std::optional<module_type> type);
      void
      emit (const std::vector<std::uint8_t>& bytes);
      void
      store (module& m, std::uint32_t address,
             const std::vector<std::uint8_t>& bytes);
      void
      relocate (const value& v, std::uint32_t end, unsigned bits);

      // The identifiers.
      void
      define (const std::string& name, value content, bool variable = false);
      void
      define_label (const statement& st);
      std::optional<value>
      find (std::string_view name, std::size_t where);
      value
      look_up (std::string_view name);

      // The expressions.
      value
      evaluate (std::string_view text);
      value
      parse_sum (std::string_view text, std::size_t& i);
      value
      parse_product (std::string_view text, std::size_t& i);
      value
      parse_term (std::string_view text, std::size_t& i, bool first);
      value
      typed_constant (std::string_view indicator, std::string_view text);
      value
      literal_address (std::string_view text);
      std::int32_t
      absolute (std::string_view text, const char* what, std::int32_t min,
                std::int32_t max, bool calculable = false);
      unsigned
      base_of (const value& v);
      static std::int32_t
      number_of (const value& v);
      static void
      add (value& a, const value& b, int sign);

      // The instructions.
      void
      instruction (const statement& st, const mnemonic& m);
      std::uint32_t
      encode (const statement& st, const mnemonic& m);
      void
      address_field (std::string_view text, Instruction& in);

      // The directives.
      /**
       * @brief A member function that executes a directive.
       * @details
       * All of them have the same parameter, so they can be in a table.
       */
      using directive = void (assembly::*) (const statement&);

      static directive
      find_directive (std::string_view name);
      void
      data (const statement& st);
      std::vector<std::uint8_t>
      data_item (std::string_view text, unsigned size, unsigned alignment,
                 std::uint32_t address);
      void
      gen (const statement& st);
      void
      fields (const std::vector<unsigned>& widths,
              const std::vector<std::string>& expressions);
      void
      text (const statement& st);
      void
      com (const statement& st);
      void
      use_command (const statement& st, const user_command& command);
      std::string
      substitute (std::string_view text,
                  const std::vector<std::string>& commands,
                  const std::vector<std::string>& arguments);
      void
      equ (const statement& st);
      void
      res (const statement& st);
      void
      org (const statement& st);
      void
      bound (const statement& st);
      void
      csect (const statement& st);
      void
      dsect (const statement& st);
      void
      declare (const statement& st);
      void
      using_base (const statement& st);
      void
      go_to (const statement& st);
      void
      do_loop (const statement& st);
      /** @param [in] st The statement; it is not used. */
      void
      fin (const statement& st);
      void
      end (const statement& st);
      void
      paging (const statement& st);
      /** @param [in] st The statement; it is not used. */
      void
      fetchs (const statement& st);
      void
      skip_loop ();

      /**
       * @brief The options.
       * @details
       * They are also copied in the object.
       */
      options options_;

      /**
       * @brief The statements of the source.
       * @details
       * The passes use the same list, and refer to the statements by their
       * index.
       */
      std::vector<statement> statements_;

      /**
       * @brief The result.
       * @details
       * The modules are created in the first pass, and receive their content
       * in the second; at the end, it is moved to the caller.
       */
      object object_;

      /**
       * @brief The current pass.
       * @details
       * It is 1 or 2, or 0 before the first one.
       */
      int pass_ = 0;

      /**
       * @brief The index of the next statement.
       * @details
       * It is changed by `GOTO`, `DO`, and `FIN`.
       */
      std::size_t next_ = 0;

      /**
       * @brief The number of the current source line.
       * @details
       * It is used by the messages.
       */
      unsigned line_ = 0;

      /**
       * @brief The current pass must stop.
       * @details
       * The directive `END` was found, or the label of a `GOTO` was not.
       */
      bool ended_ = false;

      /**
       * @brief The sections.
       * @details
       * They are in the order of the source.
       */
      std::vector<section> sections_;

      /**
       * @brief The index of the current section.
       * @details
       * It has a meaning only after the first section was entered.
       */
      std::size_t section_ = 0;

      /**
       * @brief The number of sections found in this pass.
       * @details
       * It gives the index of the next section.
       */
      std::size_t entered_ = 0;

      /**
       * @brief The state of the modules.
       * @details
       * The indices are the same as in `object::modules`.
       */
      std::vector<module_state> modules_;

      /**
       * @brief The commands defined with `COM`.
       * @details
       * The key is the name of the command.
       */
      std::map<std::string, user_command, std::less<>> commands_;

      /**
       * @brief The active `DO`/`FIN` sequences.
       * @details
       * The last one is the innermost.
       */
      std::vector<repetition> loops_;

      /**
       * @brief A statement `EQU` with forward references.
       * @details
       * It has what is necessary to evaluate the expression later, as if it
       * were in the same place.
       */
      struct equation
      {
        /**
         * @brief The index of the section with the statement.
         * @details
         * The identifiers are searched from this section.
         */
        std::size_t where;

        /**
         * @brief The label.
         * @details
         * It is the identifier to define.
         */
        std::string label;

        /**
         * @brief The expression.
         * @details
         * It is the argument of the statement.
         */
        std::string text;

        /**
         * @brief The location counter at the statement.
         * @details
         * It is the value of an asterisk in the expression.
         */
        value counter;
      };

      /**
       * @brief The equations not solved in the first pass.
       * @details
       * They are solved between the passes, by `resolve_forward()`.
       */
      std::vector<equation> equations_;

      /**
       * @brief The location counter of the equation that is solved.
       * @details
       * It has no value during the passes, when the real counter is used.
       */
      std::optional<value> counter_value_;

      /**
       * @brief The section where a command was defined.
       * @details
       * It has a value only while a command defined with `COM` is used.
       */
      std::optional<std::size_t> home_;

      /**
       * @brief The length of the literal that can be used.
       * @details
       * It has a value only while an instruction is encoded, and only until
       * the first literal; 0 means that the length is given by the constant.
       */
      std::optional<unsigned> literal_size_;

      /**
       * @brief The address to list.
       * @details
       * It has no value for a statement without an address.
       */
      std::optional<std::uint32_t> listed_address_;

      /**
       * @brief The content to list.
       * @details
       * It is that generated by the current statement, or the value of `EQU`.
       */
      std::vector<std::uint8_t> listed_bytes_;

      /**
       * @brief The text listed after the current statement.
       * @details
       * It has the messages, and the empty lines of `SPACE`.
       */
      std::string listed_messages_;

      /**
       * @brief The listing is active.
       * @details
       * It is suspended by `NLIST`, and resumed by `LIST`.
       */
      bool listing_ = true;

      /**
       * @brief The title of the pages.
       * @details
       * It is given by `TITLE`, and it is empty when there is no title.
       */
      std::string title_;

      /**
       * @brief Something was already listed on the current page.
       * @details
       * It avoids a new page before the first line.
       */
      bool page_used_ = false;
    };

    // ------------------------------------------------------------------------

    /**
     * @brief Prepares an assembly.
     * @details
     * The source is divided into statements only once.
     * @param [in] source The source text.
     * @param [in] opts The options.
     */
    assembly::assembly (std::string_view source, const options& opts)
        : options_{ opts }, statements_{ read_source (source) }
    {
      object_.used = opts;
    }

    /**
     * @brief Formats an address, and the bytes that follow.
     * @details
     * The result has always the same length, so that what follows is aligned.
     * @param [in] address The address of the first byte, or nothing.
     * @param [in] bytes The bytes.
     * @param [in, out] shown The number of the bytes already listed; it is
     *  increased by those in the result, at most 8.
     * @return The text.
     */
    std::string
    list_bytes (std::optional<std::uint32_t> address,
                std::span<const std::uint8_t> bytes, std::size_t& shown)
    {
      constexpr std::size_t bytes_on_line = 8;
      char buffer[16];
      std::string text (6, ' ');
      if (address)
        {
          std::snprintf (buffer, sizeof buffer, "%05X ",
                         *address + static_cast<unsigned> (shown));
          text = buffer;
        }
      for (std::size_t k = 0; k < bytes_on_line; ++k)
        {
          if (k == 4)
            text += ' ';
          if (shown < bytes.size ())
            {
              std::snprintf (buffer, sizeof buffer, "%02X", bytes[shown++]);
              text += buffer;
            }
          else
            {
              text += "  ";
            }
        }
      return text;
    }

    /**
     * @brief Executes the assembly.
     * @details
     * The table of literals of each module starts at the first double word
     * after the module (p. 42), so its address is known after the first pass.
     * @par Parameters
     *  None.
     * @return The result.
     */
    object
    assembly::run ()
    {
      run_pass (1);
      resolve_forward ();
      for (module_state& m : modules_)
        m.literals_address = align_up (m.length, 8);
      run_pass (2);
      finish ();
      return std::move (object_);
    }

    /**
     * @brief Executes one pass.
     * @details
     * The commands defined with `COM` are valid from the place where they
     * appear, so they are discarded at the beginning of a pass; the values of
     * the identifiers remain, for the forward references.
     * @param [in] pass The number of the pass.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::run_pass (int pass)
    {
      pass_ = pass;
      next_ = 0;
      ended_ = false;
      entered_ = 0;
      commands_.clear ();
      loops_.clear ();
      listing_ = true;
      title_.clear ();
      for (module_state& m : modules_)
        m.counter = 0;
      while (!ended_ && next_ < statements_.size ())
        process (statements_[next_++]);
      if (!ended_)
        report (severity::error, "the directive END is missing");
    }

    /**
     * @brief Solves the equations with forward references.
     * @details
     * An equation can depend on another one, so they are tried again as long
     * as at least one is solved. Those that remain are reported in the second
     * pass.
     * @par Parameters
     *  None.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::resolve_forward ()
    {
      for (bool progress = true; progress;)
        {
          progress = false;
          for (auto it = equations_.begin (); it != equations_.end ();)
            {
              section_ = it->where;
              counter_value_ = it->counter;
              const bool solved = attempt ([&]
                {
                  value v = evaluate (it->text);
                  v.number = number_of (v);
                  v.single.reset ();
                  v.forward = true;
                  define (it->label, std::move (v), true);
                });
              it = solved ? equations_.erase (it) : it + 1;
              progress = progress || solved;
            }
        }
      counter_value_.reset ();
    }

    /**
     * @brief Processes a statement, and lists it.
     * @details
     * The first pass does not list, and does not report messages, because the
     * second one finds the same problems.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::process (const statement& st)
    {
      listed_address_.reset ();
      listed_bytes_.clear ();
      listed_messages_.clear ();
      const bool listing = listing_;
      for (const message& problem : st.problems)
        {
          line_ = problem.line;
          report (problem.level, problem.text);
        }
      line_ = st.line;
      if (!st.comment)
        attempt ([&] { execute (st); });
      if (pass_ == 2 && (listing || listing_ || !listed_messages_.empty ()))
        list (st);
    }

    /**
     * @brief Executes a statement.
     * @details
     * The commands are searched first in the table of those defined with COM,
     * then between the ordinary ones, and then between the macro-instructions
     * (p. 61).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::execute (const statement& st)
    {
      if (st.command.empty ())
        throw assembly_error ("the command is missing");
      if (!st.label.empty () && !is_identifier (st.label))
        report (severity::error, "the label is not an identifier");

      const std::string name = st.name ();
      const directive action = find_directive (name);
      const bool needs_section
          = action != &assembly::csect && action != &assembly::dsect
            && action != &assembly::end && action != &assembly::paging;
      if (needs_section && entered_ == 0)
        {
          report (severity::error,
                  "the source must start with CSECT or DSECT");
          enter_section ({}, module_type::program);
        }

      if (const auto it = commands_.find (name); it != commands_.end ())
        {
          use_command (st, it->second);
          return;
        }
      if (action != nullptr)
        {
          (this->*action) (st);
          return;
        }
      if (const auto m = find_mnemonic (name))
        {
          instruction (st, *m);
          return;
        }
      if (name == "BSG")
        throw assembly_error (
            "the book does not give the operation code of BSG");
      if (std::find (std::begin (macro_instructions),
                     std::end (macro_instructions), name)
          != std::end (macro_instructions))
        throw assembly_error ("the macro-instruction " + name
                              + " is not implemented in this version");
      throw assembly_error ("unknown command: " + name);
    }

    /**
     * @brief Completes the object.
     * @details
     * It adds the literals, also to the listing, verifies the identifiers
     * declared with `DEF`, adds the list of identifiers, and sorts the
     * messages.
     * @par Parameters
     *  None.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::finish ()
    {
      for (std::size_t i = 0; i < modules_.size (); ++i)
        {
          const module_state& state = modules_[i];
          module& m = object_.modules[i];
          const std::uint32_t length
              = state.literals.empty ()
                    ? state.length
                    : align_up (state.literals_address + state.literals_length,
                                8);
          if (length > 0x10000)
            report (severity::error,
                    "the module is longer than 64 K, the limit of a segment");
          m.text.resize (std::max<std::size_t> (m.text.size (), length));
          for (const literal& l : state.literals)
            {
              const std::uint32_t address = state.literals_address + l.offset;
              store (m, address, l.bytes);
              if (!listing_)
                continue;
              std::size_t shown = 0;
              object_.listing += list_bytes (address, l.bytes, shown)
                                 + "        L(" + l.text + ")\n";
              while (shown < l.bytes.size ())
                object_.listing += list_bytes (address, l.bytes, shown) + "\n";
            }
        }

      for (const section& s : sections_)
        {
          if (s.module < 0)
            continue;
          for (const std::string& name : s.external_definitions)
            {
              const auto it = s.identifiers.find (name);
              if (it == s.identifiers.end ())
                report (severity::error,
                        "the identifier " + name
                            + ", declared with DEF, is not defined");
              else if (it->second.content.forward)
                report (severity::error,
                        "the definition of " + name
                            + ", declared with DEF, has a forward reference");
            }
          for (const std::string& name : s.order)
            {
              const value& v = s.identifiers.find (name)->second.content;
              if (v.origins.size () > 1 || !v.references.empty () || v.base)
                continue;
              object_.symbols.push_back (
                  { name, number_of (v),
                    v.origins.empty () ? -1 : v.origins.begin ()->first,
                    s.external_definitions.contains (name) });
            }
        }
      object_.listing += listed_messages_;
      std::stable_sort (object_.messages.begin (), object_.messages.end (),
                        [] (const message& a, const message& b)
        { return a.line < b.line; });
    }

    // ------------------------------------------------------------------------

    /**
     * @brief Adds a message.
     * @details
     * It has the number of the current line. The messages of the first pass
     * are ignored.
     * @param [in] level The gravity.
     * @param [in] text The explanation.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::report (severity level, const std::string& text)
    {
      if (pass_ != 2)
        return;
      object_.messages.push_back ({ level, line_, text });
      listed_messages_
          += (level == severity::error ? "***** error: " : "***** warning: ")
             + text + "\n";
    }

    /**
     * @brief Executes an action, and reports its error.
     * @details
     * The rest of the statement is abandoned.
     * @tparam F The type of the action.
     * @param [in] action The action, a function without parameters.
     * @retval true The action was completed.
     * @retval false There was an error.
     */
    template <typename F>
    bool
    assembly::attempt (F&& action)
    {
      try
        {
          action ();
          return true;
        }
      catch (const assembly_error& error)
        {
          report (severity::error, error.what ());
          return false;
        }
    }

    /**
     * @brief Lists a statement.
     * @details
     * A line has the address, up to 8 bytes in hexadecimal, the number of the
     * line, and the source text. The format is that of this project, since
     * the book does not show a listing.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::list (const statement& st)
    {
      const std::string name = st.comment ? std::string{} : st.name ();
      const auto new_page = [&]
        {
          if (page_used_)
            object_.listing += '\f';
          if (!title_.empty ())
            object_.listing += title_ + "\n\n";
          page_used_ = false;
        };
      if (name == "PAGE" || name == "CSECT" || name == "DSECT")
        new_page ();

      std::size_t shown = 0;
      for (std::size_t i = 0;
           i < st.lines.size () || shown < listed_bytes_.size (); ++i)
        {
          const bool addressed = i == 0 || shown < listed_bytes_.size ();
          std::string text
              = list_bytes (addressed ? listed_address_ : std::nullopt,
                            listed_bytes_, shown);
          if (i < st.lines.size ())
            {
              char buffer[16];
              std::snprintf (buffer, sizeof buffer, "%6u  ",
                             st.line + static_cast<unsigned> (i));
              text += buffer + st.lines[i];
            }
          text.resize (text.find_last_not_of (' ') + 1);
          object_.listing += text + "\n";
        }
      object_.listing += listed_messages_;
      listed_messages_.clear ();
      page_used_ = true;
      if (name == "TITLE")
        new_page ();
    }

    // ------------------------------------------------------------------------

    /**
     * @brief Gets the current section.
     * @details
     * There is always one, because `execute()` creates it if necessary.
     * @par Parameters
     *  None.
     * @return A reference to the section.
     */
    section&
    assembly::current ()
    {
      return sections_[section_];
    }

    /**
     * @brief Gets the location counter.
     * @details
     * The sections of the same module share it.
     * @par Parameters
     *  None.
     * @return A reference to the counter.
     */
    std::uint32_t&
    assembly::counter ()
    {
      section& s = current ();
      return s.module < 0
                 ? s.counter
                 : modules_[static_cast<std::size_t> (s.module)].counter;
    }

    /**
     * @brief Gets the identification of the origin of the addresses.
     * @details
     * See `value::origins`.
     * @par Parameters
     *  None.
     * @return The index of the module, or a negative number.
     */
    int
    assembly::origin () const
    {
      const section& s = sections_[section_];
      return s.module < 0 ? -1 - static_cast<int> (section_) : s.module;
    }

    /**
     * @brief Gets the value of the location counter.
     * @details
     * It is relocatable.
     * @par Parameters
     *  None.
     * @return The value.
     */
    value
    assembly::location ()
    {
      if (counter_value_)
        return *counter_value_;
      value v;
      v.number = static_cast<std::int32_t> (counter ());
      v.origins[origin ()] = 1;
      if (current ().module < 0)
        {
          v.dummy = static_cast<int> (section_);
          v.only_dummy = true;
        }
      return v;
    }

    /**
     * @brief Changes the location counter.
     * @details
     * The length of the module is the greatest value of its counter.
     * @param [in] address The new value.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::set_counter (std::int64_t address)
    {
      if (address < 0 || address > 0xFFFFFF)
        throw assembly_error ("the location counter would be out of range");
      counter () = static_cast<std::uint32_t> (address);
      if (current ().module >= 0)
        {
          module_state& m
              = modules_[static_cast<std::size_t> (current ().module)];
          m.length = std::max (m.length, m.counter);
        }
    }

    /**
     * @brief Increases the location counter to a multiple.
     * @details
     * The places skipped are not generated.
     * @param [in] unit The unit.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::align (std::uint32_t unit)
    {
      set_counter (align_up (counter (), unit));
    }

    /**
     * @brief Enters a new section.
     * @details
     * The sections of the same type must be consecutive, except the dummy
     * ones, and continue the same module, at a multiple of 8. A common
     * section always has its own module (p. 71 and 72). The declarations of
     * the first pass are discarded, since the second one repeats them.
     * @param [in] st The statement, for the label.
     * @param [in] type The type, or nothing for a dummy section.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::enter_section (const statement& st,
                             std::optional<module_type> type)
    {
      if (!loops_.empty ())
        throw assembly_error ("a section cannot start inside DO/FIN");
      const std::size_t index = entered_++;
      if (pass_ == 1)
        {
          section s;
          s.name = st.label;
          if (type)
            {
              const bool same = !modules_.empty ()
                                && modules_.back ().type == *type
                                && *type != module_type::common;
              if (!same)
                {
                  modules_.emplace_back ().type = *type;
                  module& m = object_.modules.emplace_back ();
                  m.type = *type;
                  m.name = st.label;
                }
              s.module = static_cast<int> (modules_.size ()) - 1;
            }
          sections_.push_back (std::move (s));
        }
      section_ = index;
      section& s = current ();
      s.counter = 0;
      s.external_definitions.clear ();
      s.external_references.clear ();
      s.segments.clear ();
      s.entries.clear ();
      s.dummy_bases.clear ();
      if (type)
        {
          align (8);
          for (int i = 0; i < s.module; ++i)
            if (*type != module_type::common
                && modules_[static_cast<std::size_t> (i)].type == *type)
              report (severity::error,
                      "the sections of the same type must be consecutive");
          if (!st.label.empty ())
            s.external_definitions.insert (st.label);
        }
      define_label (st);
      listed_address_ = counter ();
    }

    /**
     * @brief Generates content at the location counter.
     * @details
     * The addresses of the generated text must be ascending (p. 65).
     * @param [in] bytes The content.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::emit (const std::vector<std::uint8_t>& bytes)
    {
      const std::uint32_t address = counter ();
      const int index = current ().module;
      if (index < 0)
        throw assembly_error ("a dummy section cannot generate content");
      set_counter (std::int64_t{ address }
                   + static_cast<std::int64_t> (bytes.size ()));
      if (pass_ != 2)
        return;
      if (!listed_address_)
        listed_address_ = address;
      listed_bytes_.insert (listed_bytes_.end (), bytes.begin (),
                            bytes.end ());
      store (object_.modules[static_cast<std::size_t> (index)], address,
             bytes);
    }

    /**
     * @brief Stores content in a module.
     * @details
     * Consecutive contents are joined in one extent.
     * @param [in, out] m The module.
     * @param [in] address The address in the module.
     * @param [in] bytes The content.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::store (module& m, std::uint32_t address,
                     const std::vector<std::uint8_t>& bytes)
    {
      if (bytes.empty ())
        return;
      const auto end = address + static_cast<std::uint32_t> (bytes.size ());
      if (!m.extents.empty () && address < m.extents.back ().end)
        throw assembly_error (
            "the addresses of the generated text must be ascending");
      if (m.extents.empty () || address != m.extents.back ().end)
        m.extents.push_back ({ address, end });
      else
        m.extents.back ().end = end;
      if (m.text.size () < end)
        m.text.resize (end);
      std::copy (bytes.begin (), bytes.end (), m.text.begin () + address);
    }

    /**
     * @brief Records the terms of a field that are not final.
     * @details
     * The relocatable addresses with a base register do not change, because
     * the module is the only one of its segment.
     * @param [in] v The value of the field.
     * @param [in] end The address after the last byte of the field.
     * @param [in] bits The width of the field.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::relocate (const value& v, std::uint32_t end, unsigned bits)
    {
      if (pass_ != 2 || current ().module < 0)
        return;
      module& m
          = object_.modules[static_cast<std::size_t> (current ().module)];
      for (const reference& r : v.references)
        m.relocations.push_back (
            { r.kind, end - 1, bits, r.name, r.negative });
    }

    // ------------------------------------------------------------------------

    /**
     * @brief Defines an identifier in the current section.
     * @details
     * An identifier can be defined only once, or again with EQU, but with the
     * same value (p. 62). The example of p. 90 changes the value inside
     * DO/FIN, so this is accepted there; see A8 in `assumptions.h`. A name
     * that is not an identifier is ignored, since it was already reported.
     * @param [in] name The identifier.
     * @param [in] content The value.
     * @param [in] variable The identifier can be defined again.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::define (const std::string& name, value content, bool variable)
    {
      if (name.empty () || !is_identifier (name))
        return;
      section& s = current ();
      const auto [it, added] = s.identifiers.try_emplace (name);
      definition& d = it->second;
      if (added)
        s.order.push_back (name);
      if (!added && d.pass == pass_)
        {
          const bool same = d.content.number == content.number
                            && d.content.origins == content.origins;
          if (!d.variable || !variable || (!same && loops_.empty ()))
            throw assembly_error ("the identifier " + name
                                  + " is already defined");
        }
      d.content = std::move (content);
      d.pass = pass_;
      d.variable = variable;
    }

    /**
     * @brief Defines the label of a statement.
     * @details
     * Its value is that of the location counter. An error is reported here, so
     * that the statement is still executed.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::define_label (const statement& st)
    {
      if (!st.label.empty ())
        attempt ([&] { define (st.label, location ()); });
    }

    /**
     * @brief Finds an identifier visible in a section.
     * @details
     * These are, in this order, the local ones, those declared with REF or
     * ENTREF, those declared with SEGREF, those of the dummy sections, which
     * are global (p. 70 to 77), and the names of the other control sections of
     * the same module (assumption A12).
     * @param [in] name The identifier.
     * @param [in] where The index of the section.
     * @return The value, or nothing.
     */
    std::optional<value>
    assembly::find (std::string_view name, std::size_t where)
    {
      const auto get = [&] (std::size_t index) -> std::optional<value>
        {
          const section& s = sections_[index];
          const auto it = s.identifiers.find (name);
          if (it == s.identifiers.end ())
            return std::nullopt;
          value v = it->second.content;
          v.forward = v.forward || it->second.pass != pass_;
          if (s.module < 0)
            {
              v.dummy = static_cast<int> (index);
              v.only_dummy = true;
            }
          return v;
        };

      if (auto v = get (where))
        return v;
      const section& s = sections_[where];
      if (s.external_references.contains (name))
        {
          for (std::size_t i = 0; i < sections_.size (); ++i)
            if (i != where && s.module >= 0 && sections_[i].module == s.module
                && sections_[i].external_definitions.contains (name))
              if (auto v = get (i))
                return v;
          value v;
          v.references.push_back (
              { relocation_kind::external, std::string{ name } });
          return v;
        }
      if (s.segments.contains (name))
        {
          value v;
          v.base = 15;
          v.references.push_back (
              { relocation_kind::segment_name, std::string{ name } });
          return v;
        }
      for (std::size_t i = 0; i < sections_.size (); ++i)
        if (i != where && sections_[i].module < 0)
          if (auto v = get (i))
            return v;
      // The names of the control sections (assumption A12).
      for (std::size_t i = 0; i < sections_.size (); ++i)
        if (i != where && s.module >= 0 && sections_[i].module == s.module
            && sections_[i].name == name)
          return get (i);
      return std::nullopt;
    }

    /**
     * @brief Gets the value of an identifier.
     * @details
     * The identifier `%` is the displacement of the current segment in the
     * segment table, whose address is in R15 (p. 81). The identifiers used in
     * a definition COM can be those of the section with the definition.
     * @param [in] name The identifier.
     * @return The value.
     */
    value
    assembly::look_up (std::string_view name)
    {
      if (name == "%")
        {
          value v;
          v.base = 15;
          v.references.push_back ({ relocation_kind::segment_table, {} });
          return v;
        }
      if (name.size () > 8)
        throw assembly_error ("the identifier " + std::string{ name }
                              + " is longer than 8 characters");
      if (auto v = find (name, section_))
        return *std::move (v);
      if (home_)
        if (auto v = find (name, *home_))
          return *std::move (v);
      throw assembly_error ("the identifier " + std::string{ name }
                            + " is not defined");
    }

    // ------------------------------------------------------------------------

    /**
     * @brief Gets the number of a value.
     * @details
     * The number of a constant is calculated only when it is necessary, since
     * a long constant is valid in `DATA`.
     * @param [in] v The value.
     * @return The number.
     */
    std::int32_t
    assembly::number_of (const value& v)
    {
      return v.single ? to_number (*v.single) : v.number;
    }

    /**
     * @brief Adds or subtracts a value.
     * @details
     * The calculations are done on words (p. 45). The relocatable terms with
     * contrary signs cancel each other (p. 47).
     * @param [in, out] a The first term, and the result.
     * @param [in] b The second term.
     * @param [in] sign 1 to add, or -1 to subtract.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::add (value& a, const value& b, int sign)
    {
      const auto x = static_cast<std::uint32_t> (number_of (a));
      const auto y = static_cast<std::uint32_t> (number_of (b));
      const bool special = a.base || a.unbased || b.base || b.unbased;
      if (special && (!b.absolute () || (a.absolute () && sign < 0))
          && !(a.absolute () && sign > 0))
        throw assembly_error (
            "an address constant can only be added to an absolute value");
      a.number = static_cast<std::int32_t> (sign > 0 ? x + y : x - y);
      a.single.reset ();
      for (const auto& [origin, count] : b.origins)
        if ((a.origins[origin] += sign * count) == 0)
          a.origins.erase (origin);
      for (reference r : b.references)
        {
          r.negative = r.negative != (sign < 0);
          a.references.push_back (std::move (r));
        }
      if (b.dummy >= 0)
        a.dummy = b.dummy;
      a.only_dummy = false;
      if (b.base)
        a.base = b.base;
      a.unbased = a.unbased || b.unbased;
      a.forward = a.forward || b.forward;
    }

    /**
     * @brief Evaluates an expression.
     * @details
     * There are no parentheses, and no consecutive signs (p. 46). An empty
     * expression is 0.
     * @param [in] text The expression.
     * @return The value.
     */
    value
    assembly::evaluate (std::string_view text)
    {
      if (text.empty ())
        return {};
      std::size_t i = 0;
      value v = parse_sum (text, i);
      if (i != text.size ())
        throw assembly_error (
            text[i] == ':' ? "the operator : is not defined in expressions"
                           : "unexpected characters in the expression: "
                                 + std::string{ text.substr (i) });
      return v;
    }

    /**
     * @brief Evaluates additions and subtractions.
     * @details
     * The change of the sign has a lower priority than the multiplication,
     * so it applies to the first product.
     * @param [in] text The expression.
     * @param [in, out] i The position.
     * @return The value.
     */
    value
    assembly::parse_sum (std::string_view text, std::size_t& i)
    {
      const auto is_sign = [&]
        { return i < text.size () && (text[i] == '+' || text[i] == '-'); };
      const auto product = [&]
        {
          if (is_sign ())
            throw assembly_error ("two consecutive operators");
          return parse_product (text, i);
        };

      value v;
      if (is_sign ())
        {
          const bool negative = text[i++] == '-';
          v = product ();
          if (negative && v.single && v.single->type == constant_type::integer)
            {
              v.single->negative = !v.single->negative;
            }
          else if (negative)
            {
              value zero;
              add (zero, v, -1);
              v = std::move (zero);
            }
        }
      else
        {
          v = product ();
        }
      while (is_sign ())
        {
          const int sign = text[i++] == '-' ? -1 : 1;
          add (v, product (), sign);
        }
      return v;
    }

    /**
     * @brief Evaluates multiplications and divisions.
     * @details
     * The operands must be absolute (p. 47). The division ignores the
     * remainder; see A10 in `assumptions.h`.
     * @param [in] text The expression.
     * @param [in, out] i The position.
     * @return The value.
     */
    value
    assembly::parse_product (std::string_view text, std::size_t& i)
    {
      value v = parse_term (text, i, true);
      while (i < text.size () && (text[i] == '*' || text[i] == '/'))
        {
          const bool division = text[i++] == '/';
          const value w = parse_term (text, i, false);
          if (!v.absolute () || !w.absolute ())
            throw assembly_error (
                "only absolute values can be multiplied or divided");
          const std::int64_t x = number_of (v);
          const std::int64_t y = number_of (w);
          if (division && y == 0)
            throw assembly_error ("division by zero");
          v.number = static_cast<std::int32_t> (division ? x / y : x * y);
          v.single.reset ();
          v.forward = v.forward || w.forward;
          v.only_dummy = false;
        }
      return v;
    }

    /**
     * @brief Evaluates an operand.
     * @details
     * It is the location counter, a number, a constant, a literal, or an
     * identifier.
     * @param [in] text The expression.
     * @param [in, out] i The position.
     * @param [in] first The operand is not after `*` or `/`, so an asterisk
     *  can be the location counter.
     * @return The value.
     */
    value
    assembly::parse_term (std::string_view text, std::size_t& i, bool first)
    {
      if (i == text.size ())
        throw assembly_error ("an operand is missing in the expression");

      if (text[i] == '*' && first)
        {
          ++i;
          if (i < text.size () && text[i] != '+' && text[i] != '-')
            throw assembly_error (
                "only + or - can follow the location counter");
          return location ();
        }

      const std::size_t begin = i;
      while (i < text.size () && is_word (text[i]))
        ++i;
      const std::string_view word = text.substr (begin, i - begin);

      if (i < text.size () && text[i] == '\'')
        {
          const std::size_t quoted = i;
          i = skip_quoted (text, i);
          return typed_constant (word,
                                 text.substr (quoted + 1, i - quoted - 2));
        }
      if (word == "L" && i < text.size () && text[i] == '(')
        {
          const std::size_t open = i;
          i = skip_parentheses (text, i);
          return literal_address (text.substr (open + 1, i - open - 2));
        }
      if (word.empty ())
        throw assembly_error (text[i] == '('
                                  ? "the expressions cannot have parentheses"
                                  : "unexpected characters in the expression: "
                                        + std::string{ text.substr (i) });
      if (word[0] >= '0' && word[0] <= '9')
        {
          value v;
          v.single = parse_constant ("I", word);
          return v;
        }
      return look_up (word);
    }

    /**
     * @brief Evaluates a constant with an indicator.
     * @details
     * The address constants are described on p. 43, 44, 82, and 93.
     * @param [in] indicator The letters before the apostrophe.
     * @param [in] text The characters between the apostrophes.
     * @return The value.
     */
    value
    assembly::typed_constant (std::string_view indicator,
                              std::string_view text)
    {
      value v;
      const std::string name{ text };
      if (indicator == "RA")
        {
          v = evaluate (text);
          if (v.base || v.unbased || v.absolute ())
            throw assembly_error ("RA needs an address");
          for (const auto& [origin, count] : v.origins)
            if (origin < 0)
              throw assembly_error ("RA has no meaning for a dummy section");
          v.unbased = true;
          v.only_dummy = false;
          return v;
        }
      if (indicator == "BA")
        {
          v = evaluate (text);
          if (v.unbased)
            throw assembly_error ("BA needs an address");
          v.base = base_of (v);
          v.number = number_of (v);
          v.single.reset ();
          v.origins.clear ();
          v.only_dummy = false;
          return v;
        }
      if (indicator == "SG" || indicator == "SE")
        {
          if (!current ().entries.contains (name))
            throw assembly_error ("the entry point " + name
                                  + " is not declared with ENTREF");
          if (indicator == "SG")
            v.base = 15;
          v.references.push_back ({ indicator == "SG"
                                        ? relocation_kind::entry_segment
                                        : relocation_kind::entry_number,
                                    name });
          return v;
        }
      if (indicator == "SD")
        {
          if (!current ().segments.contains (name))
            throw assembly_error ("the segment " + name
                                  + " is not declared with SEGREF");
          v.base = 15;
          v.references.push_back ({ relocation_kind::data_segment, name });
          return v;
        }

      std::string characters;
      for (std::size_t k = 0; k < text.size (); ++k)
        {
          characters += text[k];
          if (text[k] == '\'')
            ++k;
        }
      v.single = parse_constant (indicator, characters);
      return v;
    }

    /**
     * @brief Finds or adds a literal.
     * @details
     * The length and the alignment follow from the instruction. When the
     * instruction has no fixed length, those of the constant are used, and
     * the zone of 3, 5, 6, or 7 characters is extended (p. 42). The literals
     * of up to 8 bytes are not repeated (p. 43).
     *
     * See A9 in `assumptions.h` for the place of the value in an extended
     * zone.
     * @param [in] text The expression in parentheses.
     * @return The address, which is relocatable.
     */
    value
    assembly::literal_address (std::string_view text)
    {
      if (!literal_size_)
        throw assembly_error ("a literal is not allowed here");
      const unsigned size = *std::exchange (literal_size_, std::nullopt);
      const value v = evaluate (text);
      if (text.empty () || !v.absolute ())
        throw assembly_error ("the value of a literal must be absolute");

      constant c;
      if (v.single)
        c = *v.single;
      else
        c = parse_constant ("I", std::to_string (v.number));
      literal l{ {}, size == 0 ? 1 : size, 0, std::string{ text } };
      if (size == 0)
        {
          if (!c.has_length)
            throw assembly_error (
                "the book does not define the length of this literal");
          bool cut = false;
          l.bytes = represent (c, c.bytes.size (), cut);
          if (l.bytes.size () == 3)
            l.bytes.resize (4);
          else if (l.bytes.size () >= 5 && l.bytes.size () <= 7)
            l.bytes.resize (8);
        }
      else
        {
          bool cut = false;
          l.bytes = represent (c, size, cut);
          if (cut)
            report (severity::warning, "the value of the literal was cut");
        }

      const int index = current ().module;
      if (index < 0)
        throw assembly_error ("a dummy section cannot have literals");
      module_state& m = modules_[static_cast<std::size_t> (index)];
      const auto same = std::find_if (m.literals.begin (), m.literals.end (),
                                      [&] (const literal& other)
        {
          return l.bytes.size () <= 8 && other.bytes == l.bytes
                 && other.alignment == l.alignment;
        });
      if (same != m.literals.end ())
        {
          l.offset = same->offset;
        }
      else
        {
          l.offset = align_up (m.literals_length, l.alignment);
          m.literals_length
              = l.offset + static_cast<std::uint32_t> (l.bytes.size ());
          m.literals.push_back (l);
        }

      value address;
      address.number
          = static_cast<std::int32_t> (m.literals_address + l.offset);
      address.origins[index] = 1;
      return address;
    }

    /**
     * @brief Evaluates an expression that must be a number.
     * @details
     * An expression is calculable if it has no external references, and no
     * identifiers defined later (p. 45).
     * @param [in] text The expression.
     * @param [in] what The name of the parameter, for the message.
     * @param [in] min The minimum value.
     * @param [in] max The maximum value.
     * @param [in] calculable The value is necessary in the first pass.
     * @return The number.
     */
    std::int32_t
    assembly::absolute (std::string_view text, const char* what,
                        std::int32_t min, std::int32_t max, bool calculable)
    {
      const value v = evaluate (text);
      if (!v.absolute ())
        throw assembly_error (std::string{ what } + " must be absolute");
      if (calculable && v.forward)
        throw assembly_error (std::string{ what }
                              + " uses an identifier defined later");
      const std::int32_t number = number_of (v);
      if (number < min || number > max)
        throw assembly_error (std::string{ what } + " must be from "
                              + std::to_string (min) + " to "
                              + std::to_string (max));
      return number;
    }

    /**
     * @brief Finds the base register of an address.
     * @details
     * It applies the rules of p. 47, 48, and 92: the register of the option
     * `BPG`, normally 14, for the relocatable and the external addresses, or
     * none with the option `ABS`; that declared with USD for the dummy
     * sections; and 8, which means no register, for the absolute values.
     * @param [in] v The address.
     * @return The number of the register, from 8 to 15.
     */
    unsigned
    assembly::base_of (const value& v)
    {
      const auto dummy_base = [&]
        {
          const std::string& name
              = sections_[static_cast<std::size_t> (v.dummy)].name;
          const auto& bases = current ().dummy_bases;
          const auto it = bases.find (name);
          if (name.empty () || it == bases.end ())
            throw assembly_error (
                "the dummy section " + name
                + " has no base register; the directive USD is missing");
          return it->second;
        };
      if (v.base)
        return *v.base;
      const unsigned relocatable = options_.absolute ? 8 : options_.base;
      if (v.origins.size () > 1
          || (v.origins.size () == 1 && v.origins.begin ()->second != 1))
        throw assembly_error (
            "the relocatable terms of the expression are not in pairs");
      if (!v.references.empty ())
        return relocatable;
      if (!v.origins.empty ())
        return v.dummy >= 0 ? dummy_base () : relocatable;
      return v.only_dummy ? dummy_base () : 8;
    }

    // ------------------------------------------------------------------------

    /**
     * @brief Assembles a machine instruction.
     * @details
     * It is aligned to a word; see A7 in `assumptions.h`. A wrong instruction
     * is replaced by 0, so that the next addresses are correct.
     * @param [in] st The statement.
     * @param [in] m The mnemonic.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::instruction (const statement& st, const mnemonic& m)
    {
      align (4);
      define_label (st);
      std::uint32_t word = 0;
      if (pass_ == 2)
        {
          literal_size_ = operand_size (m.op);
          attempt ([&] { word = encode (st, m); });
          literal_size_.reset ();
        }
      emit ({ static_cast<std::uint8_t> (word >> 24),
              static_cast<std::uint8_t> (word >> 16),
              static_cast<std::uint8_t> (word >> 8),
              static_cast<std::uint8_t> (word) });
      if (pass_ == 2)
        {
          module& target
              = object_.modules[static_cast<std::size_t> (current ().module)];
          if (target.instructions_end == 0)
            target.instructions_begin = counter () - 4;
          target.instructions_end = counter ();
        }
    }

    /**
     * @brief Encodes a machine instruction.
     * @details
     * The parameters that are missing are 0 (table 3.1, p. 103), except for
     * the length of a decimal operand, which is mandatory.
     * @param [in] st The statement.
     * @param [in] m The mnemonic.
     * @return The word.
     */
    std::uint32_t
    assembly::encode (const statement& st, const mnemonic& m)
    {
      const std::vector<std::string> parameters = split (st.command);
      const std::vector<std::string> arguments = split (st.argument);
      Instruction in;
      in.code = static_cast<unsigned> (m.op);

      if (m.format == form::supervisor)
        {
          if (parameters.size () > 1 || arguments.size () > 2
              || arguments[0].empty ())
            throw assembly_error ("the format is CSV exp1[,exp2]");
          const auto first = static_cast<std::uint32_t> (
              absolute (arguments[0], "the first argument", 0, 0xFF));
          const auto second
              = arguments.size () < 2
                    ? 0u
                    : static_cast<std::uint32_t> (absolute (
                          arguments[1], "the second argument", 0, 0xFFFF));
          return first << 24 | static_cast<std::uint32_t> (m.op) << 16
                 | second;
        }
      if (m.format == form::wait)
        {
          if (parameters.size () > 1 || !st.argument.empty ())
            throw assembly_error ("WT has no parameters");
          return in.encode ();
        }

      const bool indirect = is_indirect (arguments[0]);
      // Annex 1 gives a length to SHD too, but not p. 209 and 219. It is
      // accepted, although the machine does not use it (p. 208).
      const bool with_length = !indirect
                               && (m.format == form::decimal
                                   || (m.format == form::decimal_shift
                                       && parameters.size () > 2));
      const bool with_register
          = m.format == form::ordinary || m.format == form::shift
            || m.format == form::decimal || m.format == form::decimal_shift;
      // The register is then R0, and there is no index (p. 104 and 208).
      const bool direct_decimal
          = (m.format == form::decimal || m.format == form::decimal_shift)
            && !indirect;
      if (parameters.size () > (with_length ? 3u : with_register ? 2u : 1u))
        throw assembly_error ("too many parameters after "
                              + std::string{ m.name });
      if (arguments.size () > 2)
        throw assembly_error ("too many arguments");

      unsigned r = m.format == form::branch ? m.extra : 0;
      if (parameters.size () > 1)
        r = static_cast<unsigned> (
            absolute (parameters[1], "the register or the mask", 0, 15));
      if (direct_decimal && r != 0)
        throw assembly_error ("with a direct address, the register must be 0");
      if (with_length)
        {
          if (parameters.size () < 3)
            throw assembly_error ("the length of the operand is missing");
          // The length 16 is represented as 0 (p. 203).
          r = static_cast<unsigned> (
                  absolute (parameters[2], "the length", 1, 16))
              & 15;
        }
      in.q = r;
      if (arguments.size () == 2)
        {
          if (direct_decimal)
            throw assembly_error (
                "a decimal instruction with a direct address has no index");
          const auto index = static_cast<unsigned> (
              absolute (arguments[1], "the index register", 0, 15));
          if (r != 0 && m.format == form::branch)
            throw assembly_error (std::string{ m.name }
                                  + " cannot be indexed");
          if (r != 0)
            report (severity::error,
                    "an indexed instruction must have the register 0");
          in.indexed = true;
          in.q = index;
        }

      if (m.format == form::shift)
        {
          if (indirect)
            throw assembly_error (std::string{ m.name }
                                  + " cannot have an indirect address");
          in.displacement = m.extra
                            + static_cast<std::uint32_t> (
                                absolute (arguments[0], "the count", 0, 63));
          return in.encode ();
        }
      in.indirect = indirect;
      address_field (std::string_view{ arguments[0] }.substr (indirect), in);
      return in.encode ();
    }

    /**
     * @brief Encodes the base and the displacement.
     * @details
     * A negative displacement is kept on 16 bits, as in `LD4I,0 -1`, whose
     * result is 0000FFFF (p. 314).
     * @param [in] text The field `Rb.D`.
     * @param [in, out] in The instruction.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::address_field (std::string_view text, Instruction& in)
    {
      const std::size_t point = find_outside (text, '.');
      std::optional<unsigned> base;
      if (point != std::string_view::npos)
        {
          base = static_cast<unsigned> (
              absolute (text.substr (0, point), "the base register", 8, 15));
          text.remove_prefix (point + 1);
        }
      const value v = evaluate (text);
      if (v.unbased)
        throw assembly_error (
            "a constant RA does not fit in the displacement");
      in.base = (base ? *base : base_of (v)) - 8;
      const std::int32_t number = number_of (v);
      if (number > 0xFFFF || number < (v.absolute () ? -0x8000 : 0))
        throw assembly_error ("the displacement does not fit in 16 bits");
      in.displacement = static_cast<std::uint32_t> (number) & 0xFFFF;
      relocate (v, counter () + 4, 16);
    }

    // ------------------------------------------------------------------------

    /**
     * @brief Finds a directive.
     * @details
     * The names use the letter O, which the book prints with a slash.
     * @param [in] name The name.
     * @return The function that executes it, or null.
     */
    assembly::directive
    assembly::find_directive (std::string_view name)
    {
      static constexpr std::pair<std::string_view, directive> table[]{
        { "DATA", &assembly::data },        { "GEN", &assembly::gen },
        { "TEXT", &assembly::text },        { "TEXTC", &assembly::text },
        { "COM", &assembly::com },          { "EQU", &assembly::equ },
        { "RES", &assembly::res },          { "ORG", &assembly::org },
        { "BOUND", &assembly::bound },      { "FETCHS", &assembly::fetchs },
        { "CSECT", &assembly::csect },      { "DSECT", &assembly::dsect },
        { "DEF", &assembly::declare },      { "REF", &assembly::declare },
        { "SEGREF", &assembly::declare },   { "ENTREF", &assembly::declare },
        { "USING", &assembly::using_base }, { "USD", &assembly::using_base },
        { "GOTO", &assembly::go_to },       { "DO", &assembly::do_loop },
        { "FIN", &assembly::fin },          { "END", &assembly::end },
        { "TITLE", &assembly::paging },     { "PAGE", &assembly::paging },
        { "SPACE", &assembly::paging },     { "LIST", &assembly::paging },
        { "NLIST", &assembly::paging },
      };
      for (const auto& [key, action] : table)
        if (key == name)
          return action;
      return nullptr;
    }

    /**
     * @brief The directive `DATA[,n[,m]] exp1,exp2,...`
     * @details
     * It generates each value on n bytes, starting with a multiple of m
     * (p. 53 to 56).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::data (const statement& st)
    {
      const std::vector<std::string> parameters = split (st.command);
      if (parameters.size () > 3)
        throw assembly_error ("the format is DATA[,n[,m]]");
      const auto parameter = [&] (std::size_t i, const char* what, int max)
        {
          return parameters.size () > i && !parameters[i].empty ()
                     ? static_cast<unsigned> (
                           absolute (parameters[i], what, 1, max, true))
                     : 1u;
        };
      const unsigned size = parameter (1, "the length", 256);
      const unsigned alignment = parameter (2, "the alignment", 8);
      if (!std::has_single_bit (alignment))
        throw assembly_error ("the alignment must be 1, 2, 4, or 8");
      if (st.argument.empty ())
        throw assembly_error ("the values are missing");

      align (alignment);
      define_label (st);
      const std::vector<std::string> items = split (st.argument);
      std::vector<std::uint8_t> bytes;
      const std::uint32_t begin = counter ();
      for (const std::string& item : items)
        {
          std::vector<std::uint8_t> zone (size, 0);
          if (pass_ == 2)
            attempt ([&]
              {
                zone = data_item (
                    item, size, alignment,
                    begin + static_cast<std::uint32_t> (bytes.size ()));
              });
          bytes.insert (bytes.end (), zone.begin (), zone.end ());
        }
      emit (bytes);
    }

    /**
     * @brief Generates a value of DATA.
     * @details
     * A relocatable value is a constant RA, on at least 3 bytes, and a based
     * one is a constant BA, on a word (p. 54 and 55). A constant SE needs only
     * 2 bytes.
     * @param [in] text The expression.
     * @param [in] size The length of the zone.
     * @param [in] alignment The alignment of the zone.
     * @param [in] address The address of the zone.
     * @return The content of the zone.
     */
    std::vector<std::uint8_t>
    assembly::data_item (std::string_view text, unsigned size,
                         unsigned alignment, std::uint32_t address)
    {
      value v = evaluate (text);
      bool cut = false;
      std::vector<std::uint8_t> zone;
      if (v.single)
        {
          const constant_type type = v.single->type;
          if ((type == constant_type::fixed
               || type == constant_type::short_float
               || type == constant_type::long_float)
              && size != alignment)
            throw assembly_error (
                "this constant needs a length equal to the alignment");
          zone = represent (*v.single, size, cut);
        }
      else if (v.absolute ())
        {
          constant c = parse_constant ("I", std::to_string (v.number));
          zone = represent (c, size, cut);
        }
      else if (v.base)
        {
          if (size != 4 || alignment != 4)
            throw assembly_error ("a constant BA needs DATA,4,4");
          const std::uint32_t word
              = (*v.base - 8) << 28
                | (static_cast<std::uint32_t> (v.number) & 0xFFFF);
          constant c = parse_constant ("I", std::to_string (word));
          zone = represent (c, size, cut);
          relocate (v, address + size, 16);
        }
      else
        {
          if (!v.origins.empty () && v.origins.begin ()->first < 0)
            throw assembly_error (
                "an address of a dummy section needs a constant BA");
          base_of (v);
          const bool entry
              = v.references.size () == 1
                && v.references[0].kind == relocation_kind::entry_number;
          if (size < (entry ? 2u : 3u))
            throw assembly_error ("an address needs at least 3 bytes");
          if (!v.origins.empty ())
            v.references.push_back ({ relocation_kind::segment_address, {} });
          constant c = parse_constant ("I", std::to_string (v.number));
          zone = represent (c, size, cut);
          relocate (v, address + size, entry ? 16 : 24);
        }
      if (cut)
        report (severity::warning, "the value was cut to the length");
      return zone;
    }

    /**
     * @brief The directive `GEN,n1,n2,... exp1,exp2,...`
     * @details
     * It has at most 8 fields, with a total of at most 64 bits, a multiple
     * of 8 (p. 56).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::gen (const statement& st)
    {
      std::vector<std::string> parameters = split (st.command);
      parameters.erase (parameters.begin ());
      if (parameters.empty () || parameters.size () > 8)
        throw assembly_error ("GEN must have 1 to 8 fields");
      std::vector<unsigned> widths;
      unsigned total = 0;
      for (const std::string& p : parameters)
        {
          widths.push_back (static_cast<unsigned> (
              absolute (p, "the width of a field", 0, 64, true)));
          total += widths.back ();
        }
      if (total == 0 || total > 64 || total % 8 != 0)
        throw assembly_error (
            "the total width must be a multiple of 8, at most 64");
      define_label (st);
      fields (widths, split (st.argument));
    }

    /**
     * @brief Generates a list of binary fields.
     * @details
     * The missing expressions are 0, and the total is rounded up to a
     * multiple of 8, with zeros at the right. Each value is cut to its width.
     * @param [in] widths The widths, in bits, with a total of at most 64.
     * @param [in] expressions The expressions.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::fields (const std::vector<unsigned>& widths,
                      const std::vector<std::string>& expressions)
    {
      unsigned total = 0;
      for (const unsigned width : widths)
        total += width;
      const unsigned bytes = (total + 7) / 8;
      std::vector<std::uint8_t> zone (bytes, 0);
      if (pass_ == 2)
        attempt ([&]
          {
            if (expressions.size () > widths.size ())
              throw assembly_error ("there are more expressions than fields");
            unsigned end = 0;
            for (std::size_t i = 0; i < widths.size (); ++i)
              {
                end += widths[i];
                const value v = i < expressions.size ()
                                    ? evaluate (expressions[i])
                                    : value{};
                std::int64_t number = wide_number (v);
                if (v.base)
                  number
                      = std::int64_t{ *v.base - 8 } << 28 | (number & 0xFFFF);
                else if (!v.origins.empty ())
                  throw assembly_error (
                      "a relocatable value needs a constant BA, or DATA");
                if (!v.references.empty ())
                  {
                    if (end % 8 != 0 || widths[i] < 16)
                      throw assembly_error (
                          "an external value needs a field of at least 16 "
                          "bits, which ends with a byte");
                    relocate (v, counter () + end / 8, 16);
                  }
                if (widths[i] < 64 && number >> widths[i] != 0
                    && number >> widths[i] != -1)
                  report (severity::warning,
                          "the value was cut to the width of the field");
                for (unsigned b = 0; b < widths[i]; ++b)
                  if (number >> std::min (b, 63u) & 1)
                    zone[(end - 1 - b) / 8] |= static_cast<std::uint8_t> (
                        0x80u >> (end - 1 - b) % 8);
              }
          });
      emit (zone);
    }

    /**
     * @brief The directives `TEXT` and `TEXTC`.
     * @details
     * They generate a text in EBCDIC; for TEXTC, the first byte is the length
     * (p. 57 and 58). The maximum length given for TEXTC, 256, does not fit
     * in one byte, so it is not accepted.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::text (const statement& st)
    {
      define_label (st);
      const value v = evaluate (st.argument);
      if (!v.single || v.single->type != constant_type::character)
        throw assembly_error ("a text between apostrophes is expected");
      std::vector<std::uint8_t> bytes = v.single->bytes;
      if (st.name () == "TEXTC")
        {
          if (bytes.size () > 255)
            throw assembly_error (
                "the length of the text does not fit in one byte");
          bytes.insert (bytes.begin (),
                        static_cast<std::uint8_t> (bytes.size ()));
        }
      emit (bytes);
    }

    /**
     * @brief The directive `COM`, which defines a command.
     * @details
     * The command has at most 16 fields, with a total of at most 64 bits. It
     * is valid in all the sections (p. 59 to 61).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::com (const statement& st)
    {
      if (st.label.empty () || st.label.size () > 4)
        throw assembly_error ("COM needs a label of 1 to 4 characters");
      std::vector<std::string> parameters = split (st.command);
      parameters.erase (parameters.begin ());
      if (parameters.empty () || parameters.size () > 16)
        throw assembly_error ("COM must have 1 to 16 fields");
      user_command command;
      unsigned total = 0;
      for (const std::string& p : parameters)
        {
          command.widths.push_back (static_cast<unsigned> (
              absolute (p, "the width of a field", 0, 64, true)));
          total += command.widths.back ();
        }
      if (total == 0 || total > 64)
        throw assembly_error ("the total width must be from 1 to 64 bits");
      command.expressions = split (st.argument);
      command.home = section_;
      if (commands_.contains (st.label))
        throw assembly_error ("the command " + st.label
                              + " is already defined");
      commands_.emplace (st.label, std::move (command));
    }

    /**
     * @brief Assembles a command defined with COM.
     * @details
     * The location counter is not aligned (p. 59).
     * @param [in] st The statement.
     * @param [in] command The definition.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::use_command (const statement& st, const user_command& command)
    {
      define_label (st);
      std::vector<std::string> expressions;
      attempt ([&]
        {
          const std::vector<std::string> commands = split (st.command);
          const std::vector<std::string> arguments = split (st.argument);
          home_ = command.home;
          if (pass_ == 2)
            for (const std::string& e : command.expressions)
              expressions.push_back (substitute (e, commands, arguments));
        });
      fields (command.widths, expressions);
      home_.reset ();
    }

    /**
     * @brief Replaces the functions CF, AF, and AFA.
     * @details
     * CF(k) is the element k of the command zone, where the first one is the
     * command itself, AF(k) is an element of the argument zone, without its
     * asterisk, and AFA(k) is 1 if there is an asterisk (p. 60). A missing
     * element is 0. The replacement is textual, also inside the address
     * constants, as in `BA'AF(1)'`.
     * @param [in] text The expression of the definition.
     * @param [in] commands The elements of the command zone.
     * @param [in] arguments The elements of the argument zone.
     * @return The expression to evaluate.
     */
    std::string
    assembly::substitute (std::string_view text,
                          const std::vector<std::string>& commands,
                          const std::vector<std::string>& arguments)
    {
      std::string out;
      for (std::size_t i = 0; i < text.size ();)
        {
          const std::size_t begin = i;
          while (i < text.size () && is_word (text[i]))
            ++i;
          const std::string_view word = text.substr (begin, i - begin);
          if (i < text.size () && text[i] == '('
              && (word == "AF" || word == "CF" || word == "AFA"))
            {
              const std::size_t open = i;
              i = skip_parentheses (text, i);
              const auto rank = static_cast<std::size_t> (
                  absolute (text.substr (open + 1, i - open - 2),
                            "the rank of an element", 1, 255));
              const auto& list = word == "CF" ? commands : arguments;
              std::string element
                  = rank <= list.size () ? list[rank - 1] : std::string{};
              const bool asterisk = is_indirect (element);
              if (word == "AFA")
                element = asterisk ? "1" : "0";
              else if (asterisk)
                element.erase (0, 1);
              out += element.empty () ? "0" : element;
              continue;
            }
          out += word;
          if (i == text.size ())
            break;
          if (text[i] == '\'')
            {
              const std::size_t quoted = i;
              i = skip_quoted (text, i);
              const std::string_view inside
                  = text.substr (quoted + 1, i - quoted - 2);
              if (word == "SD" && inside.find ("AF(") != inside.npos)
                throw assembly_error ("AF is not allowed in SD (p. 61)");
              const bool address = word == "RA" || word == "BA" || word == "SG"
                                   || word == "SE";
              out += '\'';
              out += address ? substitute (inside, commands, arguments)
                             : std::string{ inside };
              out += '\'';
            }
          else
            {
              out += text[i++];
            }
        }
      return out;
    }

    /**
     * @brief The directive `EQU`, which gives a value to its label.
     * @details
     * The value cannot be external. In a dummy section, it must fit in a
     * halfword (p. 62).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::equ (const statement& st)
    {
      if (st.label.empty ())
        throw assembly_error ("EQU needs a label");
      if (st.argument.empty ())
        throw assembly_error ("EQU needs an expression");
      if (pass_ == 1)
        {
          bool known = false;
          attempt ([&]
            {
              value v = evaluate (st.argument);
              v.number = number_of (v);
              v.single.reset ();
              known = true;
              define (st.label, std::move (v), true);
            });
          if (!known)
            equations_.push_back (
                { section_, st.label, st.argument, location () });
          return;
        }

      value v = evaluate (st.argument);
      if (!v.references.empty ())
        throw assembly_error ("EQU cannot have external references");
      v.number = number_of (v);
      v.single.reset ();
      if (current ().module < 0 && (v.number > 0xFFFF || v.number < -0x8000))
        throw assembly_error (
            "in a dummy section, the value must fit in a halfword");
      const auto number = static_cast<std::uint32_t> (v.number);
      listed_bytes_ = { static_cast<std::uint8_t> (number >> 24),
                        static_cast<std::uint8_t> (number >> 16),
                        static_cast<std::uint8_t> (number >> 8),
                        static_cast<std::uint8_t> (number) };
      define (st.label, std::move (v), true);
    }

    /**
     * @brief The directive `RES[,n] m`, which reserves m units of n bytes.
     * @details
     * The number of units can be negative (p. 63 and 64).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::res (const statement& st)
    {
      const std::vector<std::string> parameters = split (st.command);
      if (parameters.size () > 2)
        throw assembly_error ("the format is RES[,n] m");
      const int unit = parameters.size () == 2 && !parameters[1].empty ()
                           ? absolute (parameters[1], "the unit", 1, 8, true)
                           : 1;
      if (!std::has_single_bit (static_cast<unsigned> (unit)))
        throw assembly_error ("the unit must be 1, 2, 4, or 8");
      align (static_cast<std::uint32_t> (unit));
      define_label (st);
      listed_address_ = counter ();
      if (st.argument.empty ())
        throw assembly_error ("the number of units is missing");
      set_counter (std::int64_t{ counter () }
                   + std::int64_t{ unit }
                         * absolute (st.argument, "the number of units",
                                     -0xFFFFFF, 0xFFFFFF, true));
    }

    /**
     * @brief The directive `ORG`, which sets the location counter.
     * @details
     * The expression can be absolute, or an address of the same module. The
     * label has the new value (p. 65).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::org (const statement& st)
    {
      if (st.argument.empty ())
        throw assembly_error ("ORG needs an expression");
      const value v = evaluate (st.argument);
      if (v.forward)
        throw assembly_error ("the address uses an identifier defined later");
      if (!v.absolute ()
          && (!v.references.empty () || v.base || v.unbased
              || v.origins != std::map<int, int>{ { origin (), 1 } }))
        throw assembly_error (
            "the address must be absolute, or in the same module");
      set_counter (number_of (v));
      listed_address_ = counter ();
      define_label (st);
    }

    /**
     * @brief The directive `BOUND`, which aligns the location counter.
     * @details
     * The label has the new value, as in the example of p. 323, where it is
     * used as the address of a list of words.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::bound (const statement& st)
    {
      const auto unit = static_cast<std::uint32_t> (
          absolute (st.argument, "the alignment", 1, 8, true));
      if (!std::has_single_bit (unit))
        throw assembly_error ("the alignment must be 1, 2, 4, or 8");
      align (unit);
      listed_address_ = counter ();
      define_label (st);
    }

    /**
     * @brief The directive `CSECT`, which starts a control section.
     * @details
     * The types are P, the default, D, and C (p. 72).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::csect (const statement& st)
    {
      module_type type = module_type::program;
      if (st.argument == "D")
        type = module_type::data;
      else if (st.argument == "C")
        type = module_type::common;
      else if (!st.argument.empty () && st.argument != "P")
        report (severity::error, "the type of the section must be P, D, or C");
      enter_section (st, type);
    }

    /**
     * @brief The directive `DSECT`, which starts a dummy section.
     * @details
     * It only describes a zone of the memory (p. 72 and 73).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::dsect (const statement& st)
    {
      enter_section (st, std::nullopt);
    }

    /**
     * @brief The directives `DEF`, `REF`, `SEGREF`, and `ENTREF`.
     * @details
     * The declarations are valid until the end of the section (p. 74 to 83).
     * The names of the entry points are also external references.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::declare (const statement& st)
    {
      define_label (st);
      section& s = current ();
      const std::string name = st.name ();
      if (s.module < 0)
        throw assembly_error (name + " is not allowed in a dummy section");
      for (const std::string& item : split (st.argument))
        {
          if (!is_identifier (item))
            throw assembly_error ("an identifier is expected");
          if (name == "DEF")
            s.external_definitions.insert (item);
          else if (name == "SEGREF")
            s.segments.insert (item);
          else
            s.external_references.insert (item);
          if (name == "ENTREF")
            s.entries.insert (item);
        }
    }

    /**
     * @brief The directives `USD,name exp` and `USING,name exp`.
     * @details
     * They give the base register of a dummy section (p. 85), or of an
     * external segment (p. 83). The assembler does not know which external
     * identifiers belong to a segment, so `USING` is only verified, and has no
     * effect.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::using_base (const statement& st)
    {
      define_label (st);
      const std::vector<std::string> parameters = split (st.command);
      if (parameters.size () != 2)
        throw assembly_error ("the format is " + parameters[0] + ",name exp");
      const std::string& name = parameters[1];
      const auto base = static_cast<unsigned> (
          absolute (st.argument, "the base register", 8, 15, true));
      if (parameters[0] == "USING")
        {
          if (!current ().segments.contains (name))
            throw assembly_error ("the segment " + name
                                  + " is not declared with SEGREF");
          return;
        }
      const bool exists = std::any_of (sections_.begin (), sections_.end (),
                                       [&] (const section& s)
        { return s.module < 0 && s.name == name; });
      if (name.empty () || (pass_ == 2 && !exists))
        throw assembly_error ("there is no dummy section " + name);
      current ().dummy_bases[name] = base;
    }

    /**
     * @brief The directive `GOTO,K label1,label2,...`
     * @details
     * The assembly continues with the statement that has the label number K,
     * which must be later in the source. When K is out of range, it continues
     * with the next statement; when K is missing, it is 1. It can leave a
     * DO/FIN sequence, but not enter one (p. 87 to 89).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::go_to (const statement& st)
    {
      define_label (st);
      const std::vector<std::string> parameters = split (st.command);
      const std::vector<std::string> labels = split (st.argument);
      if (parameters.size () > 2)
        throw assembly_error ("the format is GOTO,K label1,label2,...");
      const std::int32_t k = parameters.size () == 2 && !parameters[1].empty ()
                                 ? absolute (parameters[1], "the selector",
                                             INT32_MIN, INT32_MAX, true)
                                 : 1;
      if (k < 1 || k > static_cast<std::int32_t> (labels.size ()))
        return;
      const std::string& target = labels[static_cast<std::size_t> (k) - 1];
      if (!is_identifier (target))
        throw assembly_error ("an identifier is expected");

      unsigned depth = 0;
      std::size_t left = 0;
      for (std::size_t i = next_; i < statements_.size (); ++i)
        {
          const statement& candidate = statements_[i];
          if (candidate.comment)
            continue;
          if (depth == 0 && candidate.label == target)
            {
              loops_.resize (loops_.size () - std::min (left, loops_.size ()),
                             {});
              next_ = i;
              return;
            }
          const std::string name = candidate.name ();
          if (name == "END")
            break;
          if (name == "DO")
            ++depth;
          else if (name == "FIN" && depth > 0)
            --depth;
          else if (name == "FIN")
            ++left;
        }
      ended_ = true;
      throw assembly_error ("the label " + target
                            + " is not found after GOTO");
    }

    /**
     * @brief The directive `DO K`, which repeats the statements up to `FIN`.
     * @details
     * The label has the number of the repetition, starting with 1. There are
     * at most 127 repetitions, and 3 levels. The sequence is ignored when K is
     * not positive, and when K is not calculable; in the second case, the
     * label is 0 (p. 88 to 90).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::do_loop (const statement& st)
    {
      const auto set_label = [&] (std::int32_t number)
        {
          value v;
          v.number = number;
          if (!st.label.empty ())
            define (st.label, std::move (v), true);
        };
      loops_.push_back ({ next_, 0, 1, st.label });
      std::int32_t count = 0;
      const bool known = attempt ([&]
        {
          if (loops_.size () > 3)
            throw assembly_error ("there are more than 3 levels of DO/FIN");
          count = absolute (st.argument, "the number of repetitions",
                            INT32_MIN, 127, true);
        });
      if (count > 0)
        {
          loops_.back ().count = count;
          set_label (1);
          return;
        }
      if (!known)
        set_label (0);
      loops_.pop_back ();
      skip_loop ();
    }

    /**
     * @brief Skips the statements up to the corresponding `FIN`.
     * @details
     * The sequences inside are also skipped.
     * @par Parameters
     *  None.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::skip_loop ()
    {
      for (unsigned depth = 1; next_ < statements_.size (); ++next_)
        {
          const statement& st = statements_[next_];
          if (st.comment)
            continue;
          const std::string name = st.name ();
          if (name == "DO")
            ++depth;
          else if (name == "FIN" && --depth == 0)
            {
              ++next_;
              return;
            }
          else if (name == "END")
            break;
        }
      throw assembly_error ("the directive FIN is missing");
    }

    /**
     * @brief The directive `FIN`, the end of a repeated sequence.
     * @details
     * It returns to the statement after `DO`, or continues.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::fin (const statement&)
    {
      if (loops_.empty ())
        throw assembly_error ("FIN without DO");
      repetition& loop = loops_.back ();
      if (loop.current == loop.count)
        {
          loops_.pop_back ();
          return;
        }
      ++loop.current;
      next_ = loop.first;
      if (!loop.label.empty ())
        {
          value v;
          v.number = loop.current;
          define (loop.label, std::move (v), true);
        }
    }

    /**
     * @brief The directive `END [exp]`, the end of the source.
     * @details
     * The expression is the start address of the program (p. 90).
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::end (const statement& st)
    {
      ended_ = true;
      if (!loops_.empty ())
        report (severity::error, "the directive FIN is missing");
      if (entered_ == 0)
        throw assembly_error ("there are no sections");
      define_label (st);
      for (std::size_t i = next_; pass_ == 2 && i < statements_.size (); ++i)
        if (!statements_[i].comment)
          {
            report (severity::warning, "the statements after END are ignored");
            break;
          }
      if (pass_ != 2 || st.argument.empty ())
        return;
      const value v = evaluate (st.argument);
      if (v.references.size () == 1 && v.origins.empty ())
        {
          object_.start = symbol{ v.references[0].name, v.number, -1, true };
          return;
        }
      base_of (v);
      if (v.base || v.unbased || !v.references.empty ()
          || (!v.origins.empty () && v.origins.begin ()->first < 0))
        throw assembly_error ("the start must be an address of the program");
      object_.start
          = symbol{ st.argument, number_of (v),
                    v.origins.empty () ? -1 : v.origins.begin ()->first,
                    false };
    }

    /**
     * @brief The directives `TITLE`, `PAGE`, `SPACE`, `LIST`, and `NLIST`.
     * @details
     * They only change the listing (p. 94 and 95), and define their label. The
     * new page of `TITLE` and `PAGE` is made by `list()`.
     * @param [in] st The statement.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::paging (const statement& st)
    {
      const std::string name = st.name ();
      if (entered_ != 0)
        define_label (st);
      if (name == "LIST" || name == "NLIST")
        {
          listing_ = name == "LIST";
        }
      else if (name == "TITLE" && pass_ == 2)
        {
          std::string_view text = st.argument;
          if (text.starts_with ("C'"))
            text.remove_prefix (1);
          if (!text.empty ()
              && (text[0] != '\'' || skip_quoted (text, 0) != text.size ()))
            throw assembly_error ("a text between apostrophes is expected");
          title_ = text.empty ()
                       ? std::string{}
                       : std::string{ text.substr (1, text.size () - 2) };
          if (title_.size () > 80)
            throw assembly_error ("the title is longer than 80 characters");
        }
      else if (name == "SPACE" && pass_ == 2)
        {
          const std::int32_t lines
              = entered_ == 0
                    ? 0
                    : absolute (st.argument, "the number of lines", 0, 100);
          listed_messages_.append (static_cast<std::size_t> (lines), '\n');
        }
    }

    /**
     * @brief The directive `FETCHS`, which reads a source from a library.
     * @details
     * The libraries of the operating system do not exist here.
     * @par Returns
     *  Nothing.
     */
    void
    assembly::fetchs (const statement&)
    {
      throw assembly_error ("FETCHS is not implemented in this version");
    }
  } // namespace

  // --------------------------------------------------------------------------

  /**
   * @details
   * The messages are examined each time. The warnings are accepted.
   */
  bool
  object::succeeded () const
  {
    return std::none_of (messages.begin (), messages.end (),
                         [] (const message& m)
      { return m.level == severity::error; });
  }

  /**
   * @details
   * All the work is done by a private class, with two passes (p. 24).
   */
  object
  assemble (std::string_view source, const options& opts)
  {
    return assembly{ source, opts }.run ();
  }

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

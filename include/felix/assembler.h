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

#ifndef FELIX_ASSEMBLER_H_
#define FELIX_ASSEMBLER_H_

// ----------------------------------------------------------------------------

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The assembler of the ASSIRIS language.
 * @details
 * It translates a source text into an object, which can be loaded with
 * `loader.h`.
 */

/**
 * @brief The assembler of the ASSIRIS language.
 * @details
 * It translates a source text into relocatable modules, as described in the
 * chapters 1, 2, and 3 of the book. The object format of the original
 * assembler (BT) is not described in the book, so the modules are plain
 * structures.
 */
namespace felix::assembler
{
  // --------------------------------------------------------------------------

  /**
   * @brief The options of the assembler.
   * @details
   * They correspond to the options `ABS` and `BPG` of the card
   * `COMPILE ASSIRIS` (annex 4, p. 334).
   */
  struct options
  {
    /**
     * @brief Assemble with absolute addresses.
     * @details
     * The option `ABS`: the relocatable addresses are encoded with the base
     * 8, which means no base register.
     */
    bool absolute = false;

    /**
     * @brief The register used as base for the relocatable addresses.
     * @details
     * The option `BPG`, a number from 9 to 15; by convention it is 14
     * (p. 91).
     */
    unsigned base = 14;
  };

  /**
   * @brief The gravity of a message.
   * @details
   * The book mentions numeric degrees (p. 334), but does not list them.
   */
  enum class severity : std::uint8_t
  {
    /** The text is valid, but probably not what was intended. */
    warning,
    /** The text is not valid, and the object must not be used. */
    error,
  };

  /**
   * @brief A message about the source text.
   * @details
   * The texts are those of this project; the book does not give the original
   * ones.
   */
  struct message
  {
    /**
     * @brief The gravity of the message.
     * @details
     * An error makes the object unusable; see `object::succeeded()`.
     */
    severity level = severity::error;

    /**
     * @brief The number of the source line.
     * @details
     * The first line is 1. For a statement with continuation lines, it is
     * normally that of the first one.
     */
    unsigned line = 0;

    /**
     * @brief The explanation.
     * @details
     * It is one line of text, in English, without the number of the line.
     */
    std::string text;
  };

  /**
   * @brief What must be added to a field when the program is linked or loaded.
   * @details
   * Only the first two are resolved by the loader of this project; the others
   * need a linkage editor.
   */
  enum class relocation_kind : std::uint8_t
  {
    /** The address where the segment is loaded, for a constant RA (p. 93). */
    segment_address,
    /** The displacement in the segment table of this segment, `%` (p. 81). */
    segment_table,
    /** The value of an external identifier (REF). */
    external,
    /** The displacement in the segment table of a segment (SEGREF). */
    segment_name,
    /** The same, for the data segment associated with a segment (SD). */
    data_segment,
    /** The same, for the segment that contains an entry point (SG). */
    entry_segment,
    /** The number of the segment and of an entry point (SE). */
    entry_number,
  };

  /**
   * @brief A field that is not final.
   * @details
   * The field ends with the last bit of the byte at `offset`.
   */
  struct relocation
  {
    /**
     * @brief What to add to the field.
     * @details
     * It tells whether the loader of this project can resolve it.
     */
    relocation_kind kind = relocation_kind::segment_address;

    /**
     * @brief The place of the field.
     * @details
     * It is the offset in the module of the last byte of the field.
     */
    std::uint32_t offset = 0;

    /**
     * @brief The width of the field, in bits.
     * @details
     * It is 16 or 24; the bits before the field must not be changed.
     */
    unsigned bits = 0;

    /**
     * @brief The identifier on which the value depends.
     * @details
     * It is empty for the kinds that refer to the current segment.
     */
    std::string name;

    /**
     * @brief The value must be subtracted.
     * @details
     * Otherwise it is added to the content of the field.
     */
    bool negative = false;
  };

  /**
   * @brief The type of a module.
   * @details
   * The control sections of the same type are grouped in one module, but each
   * common section has its own (p. 71).
   */
  enum class module_type : std::uint8_t
  {
    /** `CSECT P` */
    program,
    /** `CSECT D` */
    data,
    /** `CSECT C` */
    common,
  };

  /**
   * @brief A contiguous part of a module that has generated content.
   * @details
   * The places reserved with `RES` or skipped with `ORG` are not generated.
   */
  struct extent
  {
    /**
     * @brief The offset of the first byte.
     * @details
     * It is relative to the beginning of the module.
     */
    std::uint32_t begin = 0;

    /**
     * @brief The offset after the last byte.
     * @details
     * It is always greater than `begin`.
     */
    std::uint32_t end = 0;
  };

  /**
   * @brief An identifier, with its final value.
   * @details
   * The identifiers of the dummy sections are not included.
   */
  struct symbol
  {
    /**
     * @brief The identifier.
     * @details
     * For the start address, it is the argument of `END`, or the external
     * identifier in it.
     */
    std::string name;

    /**
     * @brief The value of the identifier.
     * @details
     * It is the offset in the module, or, when `module` is -1, the absolute
     * value.
     */
    std::int32_t value = 0;

    /**
     * @brief The index of the module.
     * @details
     * It is the position in `object::modules`, or -1 for an absolute value.
     */
    int module = -1;

    /**
     * @brief The identifier is known outside its module.
     * @details
     * In the list of identifiers, it was declared with `DEF`, or it is the
     * name of a section. For the start address, it is defined in another
     * module.
     */
    bool external = false;
  };

  /**
   * @brief The result of the assembly of the sections of one type.
   * @details
   * The offsets start from 0, and include the table of literals.
   */
  struct module
  {
    /**
     * @brief The type of the sections.
     * @details
     * All the sections of a module have the same type.
     */
    module_type type = module_type::program;

    /**
     * @brief The name of the module.
     * @details
     * It is the label of the first section, or empty.
     */
    std::string name;

    /**
     * @brief The content of the module.
     * @details
     * It starts from the offset 0; the parts that are not generated are 0.
     */
    std::vector<std::uint8_t> text;

    /**
     * @brief The parts that were generated.
     * @details
     * They are in ascending order, and do not overlap.
     */
    std::vector<extent> extents;

    /**
     * @brief The fields that are not final.
     * @details
     * They are in the order in which the fields were generated.
     */
    std::vector<relocation> relocations;

    /**
     * @brief The offset of the first machine instruction.
     * @details
     * It is the first one in the source, and has a meaning only when
     * `instructions_end` is not 0.
     */
    std::uint32_t instructions_begin = 0;

    /**
     * @brief The offset after the last machine instruction.
     * @details
     * It is 0 when the module has no instructions.
     */
    std::uint32_t instructions_end = 0;
  };

  /**
   * @brief The result of an assembly.
   * @details
   * The modules are useful only when there are no errors.
   */
  struct object
  {
    /**
     * @brief The modules.
     * @details
     * They are in the order of their first section.
     */
    std::vector<module> modules;

    /**
     * @brief The identifiers of the control sections.
     * @details
     * They are in the order of the sections, and then in that of the
     * definitions. Those whose value is not an offset or a number, such as the
     * equivalents of a constant `BA`, are not included.
     */
    std::vector<symbol> symbols;

    /**
     * @brief The start address.
     * @details
     * It is the argument of `END`; without an argument there is no value.
     */
    std::optional<symbol> start;

    /**
     * @brief The errors and the warnings.
     * @details
     * They are in the order of the source lines.
     */
    std::vector<message> messages;

    /**
     * @brief The listing.
     * @details
     * Each source line has the generated content before it, and is followed by
     * the messages of its statement; the table of literals is at the end.
     */
    std::string listing;

    /**
     * @brief The options used for the assembly.
     * @details
     * The loader needs to know if the addresses are absolute.
     */
    options used;

    /**
     * @brief Tells whether the assembly has no errors.
     * @par Parameters
     *  None.
     * @retval true The modules can be used.
     * @retval false There is at least one error.
     */
    bool
    succeeded () const;
  };

  /**
   * @brief Assembles a source text.
   * @details
   * The text has one line for each card, with the label in column 1, the
   * continuation mark in column 72, and the sequence number in the columns
   * 73 to 80 (p. 48 to 50). It is encoded as UTF-8; a character counts as
   * one column.
   *
   * The function does not throw for an invalid source text; it reports
   * messages.
   *
   * @param [in] source The source text, up to `END`.
   * @param [in] opts The options.
   * @return The modules, the messages, and the listing.
   */
  object
  assemble (std::string_view source, const options& opts = {});

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

#endif // FELIX_ASSEMBLER_H_

// ----------------------------------------------------------------------------

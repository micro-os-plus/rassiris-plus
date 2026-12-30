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

#include "source-text.h"

#include <cstddef>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The implementation of the format of the source text.
 * @details
 * It knows only the columns and the zones; the commands are interpreted by the
 * assembler.
 */

namespace felix::assembler
{
  // --------------------------------------------------------------------------

  namespace
  {
    /**
     * @brief The position of the continuation mark, an asterisk.
     * @details
     * It is the column 72, but the positions are counted from 0.
     */
    constexpr std::size_t continuation_column = 71;

    /**
     * @brief The position where the text of a continuation starts.
     * @details
     * It is the column 22; the columns before it are ignored.
     */
    constexpr std::size_t continued_from = 21;

    /**
     * @brief The number of columns of a card.
     * @details
     * A longer line is reported as an error.
     */
    constexpr std::size_t card_columns = 80;

    /**
     * @brief The maximum number of blanks between a command and its argument.
     * @details
     * With more blanks, there is no argument (p. 49), and what follows is a
     * comment.
     */
    constexpr std::size_t max_blanks = 15;

    /**
     * @brief Converts UTF-8 to ISO 8859-1.
     * @details
     * Each character becomes one byte, to preserve the columns. A character
     * that does not exist in ISO 8859-1 becomes the control character 1A.
     * @param [in] text The text.
     * @return One byte for each character.
     */
    std::string
    to_latin (std::string_view text)
    {
      std::string out;
      for (std::size_t i = 0; i < text.size ();)
        {
          const auto lead = static_cast<unsigned char> (text[i]);
          const std::size_t length = lead < 0xC0   ? 1
                                     : lead < 0xE0 ? 2
                                     : lead < 0xF0 ? 3
                                                   : 4;
          if (length == 1)
            out += lead < 0x80 ? text[i] : '\x1A';
          else if (length == 2 && lead <= 0xC3 && i + 1 < text.size ())
            out += static_cast<char> (
                (lead & 3) << 6
                | (static_cast<unsigned char> (text[i + 1]) & 0x3F));
          else
            out += '\x1A';
          i += length;
        }
      return out;
    }

    /**
     * @brief The limits of the zones of a statement.
     * @details
     * Each zone is a pair of positions, the second after its last character.
     * The label always starts at the position 0.
     */
    struct zones
    {
      /**
       * @brief The position after the label.
       * @details
       * It is 0 when there is no label.
       */
      std::size_t label_end = 0;

      /**
       * @brief The position of the command.
       * @details
       * It is the first character after the label that is not a blank.
       */
      std::size_t command_begin = 0;

      /**
       * @brief The position after the command and its parameters.
       * @details
       * It is equal to `command_begin` when there is no command.
       */
      std::size_t command_end = 0;

      /**
       * @brief The position of the argument.
       * @details
       * It is the first character after the command that is not a blank.
       */
      std::size_t argument_begin = 0;

      /**
       * @brief The position after the argument.
       * @details
       * It is equal to `argument_begin` when there is no argument.
       */
      std::size_t argument_end = 0;

      /**
       * @brief The text ends inside a character constant.
       * @details
       * The blanks at the end of the line then belong to the constant.
       */
      bool open_quote = false;
    };

    /**
     * @brief Finds the zones of a statement.
     * @details
     * A blank ends a zone, except inside apostrophes.
     * @param [in] text The columns 1 to 71, and those of the continuations.
     * @return The limits.
     */
    zones
    find_zones (std::string_view text)
    {
      zones z;
      auto skip_blanks = [&] (std::size_t i)
        {
          while (i < text.size () && text[i] == ' ')
            ++i;
          return i;
        };
      auto skip_zone = [&] (std::size_t i)
        {
          bool quoted = false;
          for (; i < text.size () && (quoted || text[i] != ' '); ++i)
            if (text[i] == '\'')
              quoted = !quoted;
          z.open_quote = quoted;
          return i;
        };
      while (z.label_end < text.size () && text[z.label_end] != ' ')
        ++z.label_end;
      z.command_begin = skip_blanks (z.label_end);
      z.command_end = skip_zone (z.command_begin);
      z.argument_begin = z.argument_end = skip_blanks (z.command_end);
      if (z.argument_begin - z.command_end <= max_blanks)
        z.argument_end = skip_zone (z.argument_begin);
      return z;
    }
  } // namespace

  // --------------------------------------------------------------------------

  /**
   * @details
   * The parameters follow the first comma. They are not analysed here, so a
   * wrong parameter does not prevent the identification of the command.
   */
  std::string
  statement::name () const
  {
    return command.substr (0, command.find (','));
  }

  /**
   * @details
   * It applies the rules for the zones, and for the continuation lines, of
   * p. 48 to 50. The first character of a continuation, in column 22, follows
   * the last character that is not a blank of the previous line, or its
   * column 71 when a character constant is continued.
   */
  std::vector<statement>
  read_source (std::string_view source)
  {
    std::vector<statement> out;
    std::string text;
    bool continues = false;
    unsigned number = 0;

    while (!source.empty ())
      {
        const std::size_t end = source.find ('\n');
        std::string line{ source.substr (0, end) };
        source.remove_prefix (end == std::string_view::npos ? source.size ()
                                                            : end + 1);
        while (!line.empty () && (line.back () == '\r' || line.back () == ' '))
          line.pop_back ();
        ++number;

        std::string card = to_latin (line);
        if (!continues)
          {
            out.push_back ({});
            out.back ().line = number;
            text.clear ();
          }
        statement& st = out.back ();
        st.lines.push_back (line);
        auto problem = [&] (severity level, const char* explanation)
          { st.problems.push_back ({ level, number, explanation }); };

        if (card.find ('\t') != std::string::npos)
          problem (severity::error,
                   "a tab character; the columns need blanks");
        if (card.size () > card_columns)
          problem (severity::error, "the line is longer than 80 columns");

        const bool mark = card.size () > continuation_column
                          && card[continuation_column] == '*';
        card.resize (continuation_column, ' ');

        if (!continues)
          {
            st.comment = card[0] == '*'
                         || card.find_first_not_of (' ') == std::string::npos;
            text = card;
          }
        else if (!st.comment)
          {
            if (card.find_first_not_of (' ') < continued_from)
              problem (severity::warning,
                       "the columns 1 to 21 of a continuation are ignored");
            if (!find_zones (text).open_quote)
              text.resize (text.find_last_not_of (' ') + 1);
            text += card.substr (continued_from);
          }
        continues = mark;

        if (!continues && !st.comment)
          {
            const zones z = find_zones (text);
            st.label = text.substr (0, z.label_end);
            st.command = text.substr (z.command_begin,
                                      z.command_end - z.command_begin);
            st.argument = text.substr (z.argument_begin,
                                       z.argument_end - z.argument_begin);
          }
      }
    if (continues)
      out.back ().problems.push_back (
          { severity::error, number, "the continuation line is missing" });
    return out;
  }

  // --------------------------------------------------------------------------
} // namespace felix::assembler

// ----------------------------------------------------------------------------

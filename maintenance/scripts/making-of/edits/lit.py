p='src/assembler.cpp'; s=open(p).read()
def r(a,b,n=1):
    global s
    assert s.count(a)==n,(a,s.count(a)); s=s.replace(a,b)
r('''      /** The address. */
      std::uint32_t offset;
    };
''','''      /** The address. */
      std::uint32_t offset;
      /** The source text, for the listing. */
      std::string text;
    };
''')
r("literal l{ {}, size == 0 ? 1 : size, 0 };","literal l{ {}, size == 0 ? 1 : size, 0, std::string{ text } };")
old=s[s.index("          std::string text (6, ' ');\n          char buffer[16];"):s.index("          if (i < st.lines.size ())\n            {\n              std::snprintf (buffer, sizeof buffer, \"%6u  \"")]
r(old,'''          std::string text
              = listed_address_ && (i == 0 || shown < listed_bytes_.size ())
                    ? list_bytes (*listed_address_, listed_bytes_, shown)
                    : list_bytes ({}, {}, shown);
''')
r('''              std::snprintf (buffer, sizeof buffer, "%6u  ",''','''              char buffer[16];
              std::snprintf (buffer, sizeof buffer, "%6u  ",''')
r("      constexpr std::size_t bytes_on_line = 8;\n","")
k='''    /**
     * @brief Lists a statement.
'''
r(k,'''    /**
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

'''+k)
r('''          for (const literal& l : state.literals)
            store (m, state.literals_address + l.offset, l.bytes);
''','''          for (const literal& l : state.literals)
            {
              const std::uint32_t address = state.literals_address + l.offset;
              store (m, address, l.bytes);
              if (!listing_)
                continue;
              std::size_t shown = 0;
              object_.listing += list_bytes (address, l.bytes, shown)
                                 + "        L(" + l.text + ")\\n";
              while (shown < l.bytes.size ())
                object_.listing += list_bytes (address, l.bytes, shown) + "\\n";
            }
''')
r('''     * It adds the literals, and the lists of identifiers.
''','''     * It adds the literals, also to the listing, and the lists of
     * identifiers.
''')
r("#include <set>\n","#include <set>\n#include <span>\n") if "#include <set>\n" in s else None
open(p,'w').write(s)

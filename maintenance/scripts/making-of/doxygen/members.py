import re,textwrap
# file -> struct -> member -> (brief or None to keep, details)
M={}
M['include/felix/assembler.h']={
'message':{
 'level':('The gravity of the message.','An error makes the object unusable; see `object::succeeded()`.'),
 'line':('The number of the source line.','The first line is 1. For a statement with continuation lines, it is normally that of the first one.'),
 'text':('The explanation.','It is one line of text, in English, without the number of the line.'),
},
'relocation':{
 'kind':('What to add to the field.','It tells whether the loader of this project can resolve it.'),
 'offset':('The place of the field.','It is the offset in the module of the last byte of the field.'),
 'bits':('The width of the field, in bits.','It is 16 or 24; the bits before the field must not be changed.'),
 'name':('The identifier on which the value depends.','It is empty for the kinds that refer to the current segment.'),
 'negative':('The value must be subtracted.','Otherwise it is added to the content of the field.'),
},
'extent':{
 'begin':('The offset of the first byte.','It is relative to the beginning of the module.'),
 'end':('The offset after the last byte.','It is always greater than `begin`.'),
},
'symbol':{
 'name':('The identifier.','For the start address, it is the text of the argument of `END`.'),
 'value':('The value of the identifier.','It is the offset in the module, or, when `module` is -1, the absolute value.'),
 'module':('The index of the module.','It is the position in `object::modules`, or -1 for an absolute value.'),
 'external':('The identifier is known outside its module.','In the list of identifiers, it was declared with `DEF`, or it is the name of a section. For the start address, it is defined in another module.'),
},
'module':{
 'type':('The type of the sections.','All the sections of a module have the same type.'),
 'name':('The name of the module.','It is the label of the first section, or empty.'),
 'text':('The content of the module.','It starts from the offset 0; the parts that are not generated are 0.'),
 'extents':('The parts that were generated.','They are in ascending order, and do not overlap.'),
 'relocations':('The fields that are not final.','They are in the order in which the fields were generated.'),
 'instructions_begin':('The offset of the first machine instruction.','It is the first one in the source, and has a meaning only when `instructions_end` is not 0.'),
 'instructions_end':('The offset after the last machine instruction.','It is 0 when the module has no instructions.'),
},
'object':{
 'modules':('The modules.','They are in the order of their first section.'),
 'symbols':('The identifiers of the control sections.','They are in the order of the sections, and then in that of the definitions. Those whose value is not an offset or a number, such as the equivalents of a constant `BA`, are not included.'),
 'start':('The start address.','It is the argument of `END`; without an argument there is no value.'),
 'messages':('The errors and the warnings.','They are in the order of the source lines.'),
 'listing':('The listing.','Each source line has the generated content before it, and is followed by the messages of its statement; the table of literals is at the end.'),
 'used':('The options used for the assembly.','The loader needs to know if the addresses are absolute.'),
},
}
M['include/felix/loader.h']={
'placement':{
 'information':('The address of the general information zone (ZIG).','It must be a multiple of 8, after the addresses of the registers. The segment table follows the zone.'),
 'segment':('The address of the segment.','It must be a multiple of 8, after the addresses of the registers, and the segment must not overlap the zone and the table.'),
},
'loaded_program':{
 'message':('Why the program cannot be loaded.','It is empty when the program was loaded.'),
 'segment':('The address of the segment.','It is also in R14. It is 0 for a program with absolute addresses.'),
 'table':('The address of the segment table.','It is also in R15.'),
 'start':('The address of the first instruction to execute.','It is also in P.'),
 'end':('The address after the last machine instruction.','It can be used as the end address of `Cpu::run()`, when the program does not end in another place.'),
},
}
M['src/source-text.h']={
'statement':{
 'line':('The number of the first line.','The first line of the source is 1.'),
 'lines':('The original lines, for the listing.','They are not converted, but the blanks at their end are removed.'),
 'comment':('It is a comment line, or an empty line.','The zones are then empty.'),
 'label':('The label.','It is empty when the column 1 is a blank.'),
 'command':('The command zone.','It includes the parameters; see `name()`.'),
 'argument':('The argument zone.','It is empty when there are more than 15 blanks after the command.'),
 'problems':('The problems of the format.','They are reported when the statement is processed.'),
},
}
M['src/constants.h']={
'constant':{
 'type':('The type of the constant.','It decides how the constant is represented in a zone.'),
 'negative':('The number is negative.','It is used for the integers and for the decimal constants; the other representations include the sign.'),
 'has_length':('The number of bytes follows from the text.','It is false for the constants `I`, whose length depends on where they are used.'),
 'bytes':('The content, in the order of the memory.','It is the magnitude of an integer, or the final representation of the other constants.'),
 'number':('The value of a decimal constant.','It is 0 for the other types. When the value does not fit in a word, it is only a number that does not fit either.'),
 'cut':('The value was too large for the representation.','It can be true only for the constants `FX`, whose integer part was cut.'),
},
}
M['src/constants.cpp']={
'natural':{'digits_':('The digits, in base 2^32.','The least significant digit is the first one, and there are no leading zeros.')},
'fraction':{
 'negative':('The number is negative.','The numerator and the denominator have no sign.'),
 'numerator':('The numerator.','It includes the positive decimal exponent.'),
 'denominator':('The denominator.','It includes the negative decimal exponent, and is never 0.'),
 'scale':('The binary scale factor.','It is the number after `B` in the constants `FX`, and is not included in the numerator and in the denominator.'),
},
}
M['src/assembler.cpp']={
'mnemonic':{
 'name':('The name used in the command zone.','It is in capital letters.'),
 'op':('The operation code.','It is that of the equivalent machine instruction.'),
 'format':('The external format.','It decides how the parameters and the argument are interpreted.'),
 'extra':('What an extended mnemonic adds.','It is the mask of a branch, or the code of a shift; it is 0 for the machine instructions.'),
},
'reference':{
 'kind':('What to add.','It is copied in the relocation.'),
 'name':('The identifier.','It is empty when the term refers to the current segment.'),
 'negative':('The term must be subtracted.','It changes when the expression is subtracted from another one.'),
},
'value':{
 'number':('The number.','It is not used when `single` has a constant.'),
 'references':('The external terms.','They become relocations of the field where the value is used.'),
 'dummy':('The index of the last dummy section used.','It is -1 when no identifier of a dummy section was used.'),
 'only_dummy':('The expression is only one term, from that dummy section.','The term is an identifier, or the location counter. An absolute identifier of a dummy section still needs the base register of the section.'),
 'base':('The base register given by the expression itself.','It exists for the constants `BA`, `SG`, and `SD`, for `%`, and for the names of the segments.'),
 'unbased':('The expression is a constant `RA`.','Its address is used without a base register.'),
 'forward':('An identifier is defined later in the source.','Such a value cannot be used where the first pass needs the number.'),
 'single':('The constant, when the expression is only a constant.','It keeps the type and the length, which are necessary in `DATA`, and in the literals.'),
},
'definition':{
 'content':('The value.','During the second pass, it is that of the first pass until the definition is met again.'),
 'pass':('The last pass in which it was defined.','It detects the double definitions, and the references to identifiers defined later.'),
 'variable':('It can be defined again.','It is the label of `EQU`, or of `DO`.'),
},
'literal':{
 'bytes':('The content.','It includes the zeros of an extended zone.'),
 'alignment':('The alignment, in bytes.','It is the length of the operand of the instruction, or 1 when this is not fixed.'),
 'offset':('The address, relative to the table.','It is a multiple of the alignment.'),
 'text':('The source text.','It is used by the listing, without the letter `L` and the parentheses.'),
},
'module_state':{
 'type':('The type of the sections.','It is compared with that of the next section.'),
 'counter':('The location counter.','It is shared by all the sections of the module.'),
 'length':('The greatest value of the location counter.','It does not include the literals.'),
 'literals_address':('The address of the table of literals.','It is known only after the first pass.'),
 'literals_length':('The length of the table of literals.','It increases during the second pass.'),
 'literals':('The literals.','They are in the order of their first use, in the second pass.'),
},
'section':{
 'name':('The label.','It is empty for a section without a label.'),
 'module':('The index of the module.','It is -1 for a dummy section.'),
 'counter':('The location counter of a dummy section.','A control section uses that of its module.'),
 'identifiers':('The identifiers defined in the section.','They are kept from the first pass to the second.'),
 'order':('The names of the identifiers, in the order of their definition.','It gives the order of `object::symbols`.'),
 'external_definitions':('The names declared with `DEF`.','For a control section, its label is also included.'),
 'external_references':('The names declared with `REF`, or with `ENTREF`.','They are searched after the identifiers of the section.'),
 'segments':('The names declared with `SEGREF`.','They can be used as addresses, and in the constants `SD`.'),
 'entries':('The names declared with `ENTREF`.','Only they can be used in the constants `SG` and `SE`.'),
 'dummy_bases':('The base registers declared with `USD`.','The key is the name of the dummy section.'),
},
'user_command':{
 'widths':('The widths of the fields.','They are in bits, with a total of at most 64.'),
 'expressions':('The expressions, as text.','There can be fewer than the fields; those missing are 0.'),
 'home':('The index of the section with the definition.','The identifiers of the expressions are also searched there.'),
},
'repetition':{
 'first':('The index of the first statement of the sequence.','`FIN` returns to it.'),
 'count':('How many times to repeat.','It is from 1 to 127.'),
 'current':('The number of the current repetition.','The first one is 1.'),
 'label':('The label of `DO`.','It is empty when the statement has no label.'),
},
'assembly':{
 'options_':('The options.','They are also copied in the object.'),
 'statements_':('The statements of the source.','The passes use the same list, and refer to the statements by their index.'),
 'object_':('The result.','It is completed in the second pass, and moved to the caller at the end.'),
 'pass_':('The current pass.','It is 1 or 2, or 0 before the first one.'),
 'next_':('The index of the next statement.','It is changed by `GOTO`, `DO`, and `FIN`.'),
 'line_':('The number of the current source line.','It is used by the messages.'),
 'ended_':('The current pass must stop.','The directive `END` was found, or the label of a `GOTO` was not.'),
 'sections_':('The sections.','They are in the order of the source.'),
 'section_':('The index of the current section.','It has a meaning only after the first section was entered.'),
 'entered_':('The number of sections found in this pass.','It gives the index of the next section.'),
 'modules_':('The state of the modules.','The indices are the same as in `object::modules`.'),
 'commands_':('The commands defined with `COM`.','The key is the name of the command.'),
 'loops_':('The active `DO`/`FIN` sequences.','The last one is the innermost.'),
 'equations_':('The equations not solved in the first pass.','They are solved between the passes, by `resolve_forward()`.'),
 'counter_value_':('The location counter of the equation that is solved.','It has no value during the passes, when the real counter is used.'),
 'home_':('The section where a command was defined.','It has a value only while a command defined with `COM` is used.'),
 'literal_size_':('The length of the literal that can be used.','It has a value only while an instruction is encoded, and only until the first literal; 0 means that the length is given by the constant.'),
 'listed_address_':('The address to list.','It has no value for a statement without an address.'),
 'listed_bytes_':('The content to list.','It is that generated by the current statement, or the value of `EQU`.'),
 'listed_messages_':('The text listed after the current statement.','It has the messages, and the empty lines of `SPACE`.'),
 'listing_':('The listing is active.','It is suspended by `NLIST`, and resumed by `LIST`.'),
 'title_':('The title of the pages.','It is given by `TITLE`, and it is empty when there is no title.'),
 'page_used_':('Something was already listed on the current page.','It avoids a new page before the first line.'),
},
}
def block(ind,brief,det):
    w=79-len(ind)-3
    out=[ind+'/**']
    for tag,txt in ((' @brief ',brief),(None,det)):
        if tag:
            ls=textwrap.wrap('@brief '+txt,w,break_long_words=False,break_on_hyphens=False)
        else:
            ls=['@details']+textwrap.wrap(txt,w,break_long_words=False,break_on_hyphens=False)
        out+= [ind+' * '+l for l in ls]
    return out+[ind+' */']
for f,structs in M.items():
    L=open(f).read().split('\n'); out=[]; cur=None; used=set(); i=0; stack=[]
    while i<len(L):
        l=L[i]
        m=re.match(r'^(\s*)(struct|class) (\w+)$',l)
        if m: stack.append((len(m[1]),m[3]))
        if stack and re.match(r'^\s*\};$',l) and len(l)-len(l.lstrip())==stack[-1][0]: stack.pop()
        c=re.match(r'^(\s*)/\*\* (.*) \*/$',l)
        if c and stack and stack[-1][1] in structs:
            d=L[i+1]; n=re.match(r'^\s*[^=;{]*?\b(\w+)(\{[^;]*\})?( = [^;]*)?;$',d)
            assert n,(f,d)
            key=(stack[-1][1],n[1]); assert key[1] in structs[key[0]],(f,key,l)
            b,t=structs[key[0]][key[1]]; used.add(key)
            if out[-1].strip() not in ('{','','public:','private:'): out.append('')
            out+=block(c[1],b,t); out.append(d); i+=2; continue
        out.append(l); i+=1
    want={(s,m) for s,ms in structs.items() for m in ms}
    print(f,len(used),'missing',want-used)
    open(f,'w').write('\n'.join(out))

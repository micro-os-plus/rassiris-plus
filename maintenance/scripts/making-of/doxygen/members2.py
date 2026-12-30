import re,textwrap
# file -> struct -> member -> (brief or None to keep, details)
M={}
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
 'object_':('The result.','The modules are created in the first pass, and receive their content in the second; at the end, it is moved to the caller.'),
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

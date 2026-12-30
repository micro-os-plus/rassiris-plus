p='src/assembler.cpp'; s=open(p).read()
i=s.index("    /**\n     * @brief Formats an address, and the bytes that follow.")
j=s.index("    /**\n     * @brief Lists a statement.")
b=s[i:j]; s=s[:i]+s[j:]
k=s.index("    /**\n     * @brief Executes the assembly.")
s=s[:k]+b+s[k:]; open(p,'w').write(s)
p='/private/tmp/claude-501/s/388069622071/scratchpad/ex/toasm.py'; t=open(p).read()
a='''                if cur is None: data.append(card('','ORG',"X'%s'"%at)); cur='data'
                continue'''
assert t.count(a)==1
t=t.replace(a,'''                if cur is None and not data: data.append(card('','ORG',"X'%s'"%at)); cur='data'
                continue'''); open(p,'w').write(t)

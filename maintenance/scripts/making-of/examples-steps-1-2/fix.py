s=open('book.txt').read()
def r(a,b):
    global s
    assert s.count(a)==1,(a,s.count(a)); s=s.replace(a,b)
r("data L(10) 0000000A L(10), as a word\ndata L(10H)",".at 1818\ndata L(10) 0000000A L(10), as a word\ndata L(10H)")
r("data X 00FF1234 X\ndata L(X'7FFF')","data X 00FF1234 X\n.at 1808\ndata L(X'7FFF')")
r("data INDEX 00000001 the number of the element\n","data INDEX 00000001 the number of the element\n.asm A1 EQU TAB2+X'20'\n.asm A2 EQU TAB2+X'28'\n.asm AN EQU TAB2+X'30'\n")
open('book.txt','w').write(s)
g=open('gen.py').read()
k="        if l.startswith('.at'):"
assert g.count(k)==1
g=g.replace(k,"        if l.startswith('.asm'): continue\n"+k); open('gen.py','w').write(g)
t=open('toasm.py').read()
k="        if l.startswith('.at'):"
assert t.count(k)==1
t=t.replace(k,"        if l.startswith('.asm'): data.append(card(*l.split()[1:4])); continue\n"+k); open('toasm.py','w').write(t)

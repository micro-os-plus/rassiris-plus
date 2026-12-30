import re,glob
n=0
def edit(p,rs):
    t=open(p).read()
    for a,b in rs:
        assert t.count(a)==1,(p,t.count(a),a); t=t.replace(a,b)
    open(p,'w').write(t)
edit('src/cpu-strings.cpp',[('for the section 3.6 of the book.','for the section 3.5 of the book.')])
edit('src/assembler.cpp',[('''     * section always has its own module (p. 71 and 72).
''','''     * section always has its own module (p. 71 and 72). The declarations of
     * the first pass are discarded, since the second one repeats them.
''')])
for f in sorted(glob.glob('include/felix/*.h')+glob.glob('src/*')+glob.glob('tools/*.cpp')):
    t=open(f).read(); out='';pos=0
    for m in re.finditer(r'^([ ]*)/\*\*\n((?:[ ]*\*(?!/).*\n)+)([ ]*)\*/\n',t,re.M):
        body=m[2]; after=t[m.end():]
        if '@brief' not in body or '@file' in body or '@var' in body: continue
        sig=re.split(r'[;{]',after,1)[0]
        if re.match(r'\s*(namespace|struct|class|enum|using|#define)\b',sig) or '(' not in sig: continue
        head=sig.split('(',1)[0]
        if '=' in head and 'operator' not in head or re.search(r'constexpr \w[\w:<>, ]* \w+\[?\]?$',head.strip()) and '\n' not in head.strip(): continue
        if 'std::function' in head: continue
        ind=m[1]
        args=re.search(r'\(\s*\)',sig[len(head):]) and sig[len(head):].startswith('()')
        new=body
        if args and '@par Parameters' not in new:
            ins=f'{ind} * @par Parameters\n{ind} *  None.\n'
            k=re.search(r'^[ ]*\* @(return|retval|throws|par Returns)',new,re.M)
            new=new[:k.start()]+ins+new[k.start():] if k else new+ins
            n+=1
        void=re.search(r'(^|\s)void\s*\n',head+'\n') or re.search(r'\bvoid\s+[\w:]+\s*$',head)
        if void and '@par Returns' not in new:
            txt='Does not return.' if 'noreturn' in head else 'Nothing.'
            ins=f'{ind} * @par Returns\n{ind} *  {txt}\n'
            k=re.search(r'^[ ]*\* @throws',new,re.M)
            new=new[:k.start()]+ins+new[k.start():] if k else new+ins
            n+=1
        out+=t[pos:m.start(2)]+new; pos=m.end(2)
    open(f,'w').write(out+t[pos:])
print(n)

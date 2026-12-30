import re,subprocess,shutil,os,sys
K=int(sys.argv[1]); S='/private/tmp/claude-501/s/388069622071/scratchpad/mut3-%d'%K; R='/Users/ilg/Work/rassiris'
if not os.path.exists(S):
    shutil.copytree(R,S,ignore=shutil.ignore_patterns('docs','build','.DS_Store','.claude','.github','xpacks'))
    os.symlink(R+'/xpacks',S+'/xpacks')
subprocess.run(['cp','-R',R+'/tests',R+'/src',S+'/'],check=True)
subprocess.run(['make','-s','-j3','CXXFLAGS=-O1','WARN='],cwd=S,check=True)
assert subprocess.run(['build/felix-tests'],cwd=S,capture_output=True).returncode==0 and subprocess.run(['make','-s','examples'],cwd=S,capture_output=True).returncode==0,'baseline'
rules=[(r' == ',' != '),(r' != ',' == '),(r' < ',' <= '),(r' > ',' >= '),(r' >= ',' > '),(r' <= ',' < '),
 (r' \+ ',' - '),(r' - ',' + '),(r' && ',' || '),(r' \|\| ',' && '),(r' & ',' | '),(r' \| ',' & '),(r' \^ ',' & '),
 (r'(?<=[( ])!(?=[a-z(])',''),(r'\b15\b','7'),(r'\b31\b','15'),(r'\b16\b','15'),(r'\b24\b','23'),(r'\b10\b','11'),
 (r'\b1\b','2'),(r'\b0\b','1'),(r'\btrue\b','false'),(r'\bfalse\b','true'),(r' >> ',' << '),(r'\b0xC\b','0xF'),(r'\b0xD\b','0xB'),
 (r'\baddress_mask\b','0xFFFFFF'),(r' / ',' % '),(r' % ',' / '),(r'~',''),(r' \* ',' + '),(r'\bcontinue;',';'),(r'\bbreak;',';'),(r'\bbit \(12\)','bit (13)')]
def regions(f):
    s=open(R+'/src/'+f).read()
    if f=='cpu.cpp':
        out=[]
        for a,b in (('      case Op::LDTM:','      case Op::LDDA:'),('  Cpu::analyse (const','\n  }\n')):
            i=s.index(a); out.append((i,s.index(b,i)))
        i=s.index('Cpu::effective_address'); out.append((i,s.index('\n  }\n',i)))
        return s,out
    i=s.index('namespace felix'); return s,[(i,len(s))]
idx=n=0; missed=[]; bad=0
for f in ('cpu-strings.cpp','cpu-decimal.cpp','cpu.cpp'):
    s,rs=regions(f); o=S+'/build/'+f[:-4]+'.o'
    com=[(m.start(),m.end()) for m in re.finditer(r'/\*.*?\*/|//[^\n]*|"[^"\n]*"',s,re.S)]
    for a,b in rs:
        for pat,rep in rules:
            for m in re.finditer(pat,s):
                if not a<=m.start()<b or any(x<=m.start()<y for x,y in com): continue
                idx+=1
                if idx%3!=K: continue
                open(S+'/src/'+f,'w').write(s[:m.start()]+rep+s[m.end():])
                for x in (o,S+'/build/libfelix.a',S+'/build/felix-tests',S+'/build/felix-hex',S+'/build/assiris'):
                    if os.path.exists(x): os.remove(x)
                r=subprocess.run(['make','-s','-j3','CXXFLAGS=-O1 -w'],cwd=S,capture_output=True)
                n+=1
                if r.returncode: bad+=1; continue
                try: ok=subprocess.run(['build/felix-tests'],cwd=S,capture_output=True,timeout=20).returncode==0
                except subprocess.TimeoutExpired: ok=False
                if ok:
                    line=s.count('\n',0,m.start())+1
                    try: ex=subprocess.run(['make','-s','examples'],cwd=S,capture_output=True,timeout=120).returncode==0
                    except subprocess.TimeoutExpired: ex=False
                    print('MISSED' if ex else 'examples only',f,line,repr(m[0]),'->',repr(rep),'|',s.split('\n')[line-1].strip(),flush=True)
        # restore
    open(S+'/src/'+f,'w').write(s)
    if os.path.exists(o): os.remove(o)
print(n,'altered,',bad,'do not compile',flush=True)

# Encodes the examples, written as ASSIRIS source, into felix-hex files.
import re,sys,os,textwrap
sys.path.insert(0,'.')
OPS={}
for l in open('/Users/ilg/Work/rassiris/include/felix/instruction.h'):
    for n,v in re.findall(r'\b([A-Z][A-Z0-9]*) = 0x([0-9A-F]{2})\b',l): OPS[n]=int(v,16)
SH={}
for d,b in(('SLL',0),('SRL',0x400),('SLC',0x100),('SRC',0x500),('SLA',0x200),('SRA',0x600),('SN',0x800)):
    for s in '248': SH[d+s]=('SH'+s,b)
BR={'BZ':('BCT',8),'BNZ':('BCF',8),'BGZ':('BCF',12),'BGEZ':('BCF',4),'BLZ':('BCT',4),'BLEZ':('BCT',12),'NOP':('BCT',0)}
DEC={'LDDA','ZAD','ADD','SBD','CPD','MPD','DVD','PACK','UNPK'}
def eb(t): return t.replace('~',' ').encode('cp037')
def ev(e,sym,line):
    e=e.replace('−','-')
    e=re.sub(r"L\((.*?)\)",lambda m:str(sym['L('+m[1]+')']),e)
    e=re.sub(r"X'([0-9A-F]+)'",lambda m:str(int(m[1],16)),e)
    e=re.sub(r"C?'([^']+)'",lambda m:str(int.from_bytes(eb(m[1]),'big')),e)
    e=re.sub(r"\b[A-Z][A-Z0-9]*\b",lambda m:str(sym[m[0]]),e)
    return eval(e)
def enc(op,opd,sym,line):
    m,_,q=op.partition(','); add=0; length=None
    if ',' in q:
        q,length=map(int,q.split(',')); assert q==0 and m in DEC and opd[0]!='*'
        q=length%16
    else:
        q=int(q) if q else 0
        assert m not in DEC or opd[0]=='*',(op,opd)
    if m in BR: m,q=BR[m]
    if m in SH: m,add=SH[m]
    ind=opd.startswith('*') and opd!='*'
    if ind: opd=opd[1:]
    x=None; mm=re.match(r'^(.*),(\d+)$',opd)
    if mm: opd,x=mm[1],int(mm[2])
    b=0; mm=re.match(r"^(\d+)\.(.*)$",opd)
    if mm: b=int(mm[1])-8; opd=mm[2] or '0'
    d=(line[1] if opd=='*' else ev(opd,sym,line))+add
    assert -0x8000<=d<=0xFFFF,(op,opd,d); d&=0xFFFF
    if x is not None: assert q==0,(line); q=x
    return ind<<31|b<<28|q<<24|(x is not None)<<23|OPS[m]<<16|d
def build(name,text,sym=None):
    first=sym is None
    head,body=text.strip('\n').split('\n---\n'); lines=body.split('\n')
    final=[]; sym=sym or {}; items=[]; at=0x1000; opts=[]
    for l in lines:
        if not l.strip(): items.append(('blank',)); continue
        if l.startswith('#'): items.append(('note',l[1:].strip())); continue
        if l.startswith('.asm'):
            p=l.split()
            if p[2]=='EQU': sym[p[1]]=at+int(p[3][1:] or 0) if p[3][0]=='*' else ev(p[3],sym,l)
            continue
        if l.startswith('.at'): at=int(l.split()[1],16); items.append(('at',at)); continue
        if l.startswith('.opt'): opts.append(l[4:].strip()); continue
        if l.startswith('.reg'):
            _,r,v,*c=l.split(None,3); items.append(('reg',int(r),v,c[0] if c else '')); continue
        if l.startswith(';='): final.append(l[2:].strip()); continue
        if l.startswith('data'):   # data LABEL BYTES source
            _,lab,by,src=l.split(None,3); 
            mm=re.fullmatch(r"([ct])'(.*)'",by)
            if mm: by=eb(mm[2]).hex().upper(); by=('%02X'%(len(by)//2) if mm[1]=='t' else '')+by
            mm=re.fullmatch(r'z(\d+)',by)
            if mm: by='00'*int(mm[1])
            by=by.replace('_','')
            if by.startswith('@'): by='%08X'%(0 if first else ev(by[1:],{**sym,lab:at},l))
            assert len(by)%2==0
            if lab!='-': sym[lab]=at
            items.append(('data',at,lab,by,src)); at+=len(by)//2; continue
        if l in('.et','.fin'): sym[l[1:].upper()]=at; items.append(('note','           %X  %s'%(at,l[1:].upper()))); continue
        src,_,exp=l.partition('|')
        m=re.match(r'^(\S*)\s+(\S+)\s+(\S+)(?:\s+(.*?))?\s*$',src); assert m,l
        if m[1]: sym[m[1]]=at
        assert at%4==0,l
        items.append(('code',at,m[1],m[2],m[3],m[4] or '',exp.strip())); at+=4
    if first: return build(name,text,sym)
    start=next(i for i in items if i[0]=='code')[1]
    if 'MAIN' in sym: start=sym['MAIN']
    o=[]
    for l in head.split('\n'): o.append(('; '+l).rstrip())
    o.append('')
    o.append(' '.join(['P=%X'%start]+opts))
    # group the data into words
    i=0; pend=None
    def words(run):
        base=run[0][1]; by=''.join(r[3] for r in run); by+='0'*(-len(by)%8); assert base%4==0
        for k in range(0,len(by),8):
            a=base+k//2; c=[]
            for r in run:
                if a<=r[1]<a+4 and r[4]!='.': c.append((r[2] if r[2]!='-' else '','%s'%r[4]))
            t='; '.join((('%-5s '%x if n==0 else x+' ')+y).rstrip() if x or n==0 else y for n,(x,y) in enumerate(c))
            t=('%s    ; %X  %s'%(by[k:k+8],a,t)).rstrip()
            if len(t)>79: t=t.replace('; ','\n;                  ').replace('\n;                  ','; ',1)
            o.append(t)
    while i<len(items):
        t=items[i]
        if t[0]=='blank': o.append('')
        elif t[0]=='note': o.append('; '+t[1])
        elif t[0]=='at': o.append('@%X'%t[1])
        elif t[0]=='reg':
            o.append(('@%X %s'%(4*t[1],t[2])).ljust(16)+'; R%d%s'%(t[1],' = '+t[3] if t[3] else ''))
        elif t[0]=='data':
            j=i
            while j<len(items) and items[j][0]=='data': j+=1
            words(items[i:j]); i=j; continue
        else:
            _,a,lab,op,opd,gl,exp=t
            w=enc(op,opd,sym,t)
            exp=re.sub(r'(?<![\w=])([A-Z][A-Z0-9]*(?:[+]\d+)?)=',lambda m:m[0] if re.fullmatch(r'R\d+',m[1]) else '%05X='%ev(m[1],sym,t),exp)
            exp=re.sub(r'=([A-Z][A-Z0-9]*)\b(?!\')',lambda m:'=%08X'%sym[m[1]] if m[1] in sym else m[0],exp)
            s='%08X    ; %X  %-5s %-7s %s'%(w,a,lab,op,opd)
            if gl: s=s.ljust(46)+' '+gl
            exp=re.sub(r"c'(.*?)'",lambda m:eb(m[1]).hex().upper(),exp)
            if exp and len(s.ljust(44)+' | '+exp)<80: s=s.ljust(44)+' | '+exp; exp=''
            o.append(s.rstrip())
            line=''
            for x in exp.split():
                if len(line)+len(x)>50: o.append(';          | '+line); line=''
                line=(line+' '+x).strip()
            if line: o.append(';          | '+line)
        i+=1
    o.append('')
    final=[re.sub(r"c'(.*?)'",lambda m:eb(m[1]).hex().upper(),f) for f in final]
    for f in final:
        f=re.sub(r'(?<![\w=])([A-Z][A-Z0-9]*(?:[+]\d+)?)=',lambda m:m[0] if re.fullmatch(r'R\d+|P|ZSDC',m[1]) else '%05X='%ev(m[1],sym,f),f)
        f=re.sub(r'=([A-Z][A-Z0-9]*)$',lambda m:'=%08X'%sym[m[1]] if m[1] in sym else m[0],f)
        o.append(';= '+f)
    while o[-1]=='': o.pop()
    s='\n'.join(o)+'\n'
    s=re.sub(r'\n{3,}','\n\n',s)
    for l in s.split('\n'):
        if len(l)>79: print('LONG',name,len(l),l)
    return s
out=sys.argv[1]; os.makedirs(out,exist_ok=True)
src=open('book.txt').read()
n=0
for part in re.split(r'^=== ',src,flags=re.M)[1:]:
    name,_,text=part.partition('\n')
    try: s=build(name.strip(),text)
    except Exception as e: print('ERROR',name,repr(e)); raise
    open('%s/%s.hex'%(out,name.strip()),'w').write(s); n+=1
print(n,'files')

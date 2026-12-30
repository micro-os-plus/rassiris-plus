# Converts the examples of book.txt into ASSIRIS source files.
import re,sys,os,textwrap
out=sys.argv[1]; os.makedirs(out,exist_ok=True)
def card(lab,cmd,arg='',com=''):
    s=('%-8s %-11s %s'%(lab,cmd,arg)).rstrip() if len(cmd)<=11 else '%-8s %s %s'%(lab,cmd,arg)
    if com:
        for k,part in enumerate(textwrap.wrap(com,31)):
            if k==0: s=s.ljust(39)+part if len(s)<38 else s+'  '+part
            else: s+='\n*'+' '*38+part
    return s
for part in re.split(r'^=== ',open('book.txt').read(),flags=re.M)[1:]:
    name,_,text=part.partition('\n'); name=name.strip()
    head,body=text.strip('\n').split('\n---\n')
    head=' '.join(head.split('\n')).replace('of felix','of felix')
    code=[];data=[];regs=[];opts=[];main=False;cur=None;at=None
    for l in body.split('\n'):
        if not l.strip() or l.startswith(';='): continue
        if l.startswith('#'): (code if cur=='code' else data).append('* '+l[1:].strip()); continue
        if l.startswith('.asm'): data.append(card(*l.split()[1:4])); continue
        if l.startswith('.at'): at=l.split()[1]; cur=None; continue
        if l.startswith('.opt'): opts.append(l[4:].strip()); continue
        if l.startswith('.reg'):
            _,r,v,*c=l.split(None,3); regs.append("R%s = %s%s"%(r,v,', '+c[0] if c else '')); continue
        if l.startswith('data'):
            _,lab,by,src=l.split(None,3); by=by.replace('_','')
            if lab.startswith('L('): 
                if cur is None and not data: data.append(card('','ORG',"X'%s'"%at)); cur='data'
                continue
            if src=='.': continue
            if cur is None: data.append(card('','ORG',"X'%s'"%at)); cur='data'
            lab='' if lab=='-' else lab; n=len(by)//2
            m=re.match(r"^((?:DATA|RES|GEN|COM|EQU|Z|TEXTC?)(?:,\S*)?) +((?:'[^']*'|[^\s'])+)(?: +(.*))?$",src)
            if m: data.append(card(lab,m[1],m[2],m[3] or ''))
            elif n<=4: data.append(card(lab,'DATA,%d%s'%(n,',%d'%n if n>1 else ''),"X'%s'"%by,src))
            elif set(by)=={'0'}: data.append(card(lab,'RES',str(n),src))
            else: 
                w=re.findall('.{4}',by); data.append(card(lab,'DATA,2,2',','.join("X'%s'"%x for x in w[:5]),src))
                for k in range(5,len(w),5): data.append(card('','DATA,2,2',','.join("X'%s'"%x for x in w[k:k+5])))
            continue
        if cur is None or cur=='data':
            code.append(card('','ORG',"X'%s'"%at)); cur='code'
        if l in('.et','.fin'): code.append(card(l[1:].upper(),'EQU','*')); continue
        src,_,_=l.partition('|'); m=re.match(r'^(\S*)\s+(\S+)\s+(\S+)(?:\s+(.*?))?\s*$',src)
        lab=m[1]; main=main or lab=='MAIN'
        code.append(card(lab,m[2],m[3].replace('L(10H)','L(10)'),m[4] or ''))
    o=['* '+x for x in textwrap.wrap(head,68)]
    if regs or opts: o.append('*')
    for r in regs: o+=['* '+x for x in textwrap.wrap('Initial value: '+r,68)]
    for r in opts: o.append('* The masks of the overflow traps: '+r)
    o+=['',card('','CSECT')]+code+data+[card('','END','MAIN' if main else '')]
    s='\n'.join(o)+'\n'
    for l in s.split('\n'):
        if len(l)>71: print('LONG',name,l)
    open('%s/%s.asm'%(out,name),'w').write(s)

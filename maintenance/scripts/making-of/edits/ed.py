import re
def ed(p,*rs):
    s=open(p).read()
    for a,b in rs:
        r=r'\s*'.join(re.escape(x) for x in re.sub(r'\s','',a)); m=list(re.finditer(r,s))
        assert len(m)==1,(p,a,len(m)); s=s[:m[0].start()]+b.strip()+s[m[0].end():]
    open(p,'w').write(s)

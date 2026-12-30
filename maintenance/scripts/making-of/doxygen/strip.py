import re,glob,sys
rx=re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/',re.S)
def s(p):
    t=open(p).read()
    t=rx.sub(lambda m:' ' if m[0][0]=='/' else m[0],t)
    return re.sub(r'\s+',' ',t).strip()
bad=0
for d in ('include/felix','src','tools'):
    for p in sorted(glob.glob(d+'/*')):
        if s(p)!=s(sys.argv[1]+'/'+p): print('CODE CHANGED',p); bad=1
print('code identical' if not bad else 'differences')

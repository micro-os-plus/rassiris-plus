import re,glob,subprocess
R='/Users/ilg/Work/rassiris/build/felix-hex'; n=m=0
def chk(lines,tr):
    global n,m
    open('mut.txt','w').write('\n'.join(lines)); n+=1
    if subprocess.run(['awk','-f','check-example.awk','mut.txt','-'],input=tr,capture_output=True,text=True).returncode==0: m+=1; return False
    return True
for f in sorted(glob.glob('out/*.hex')):
    s=open(f).read(); tr=subprocess.run([R,f],capture_output=True,text=True).stdout; L=s.split('\n')
    for i,l in enumerate(L):
        if l.startswith(';= STOP'):
            if not chk(L[:i]+L[i+1:],tr): print('MISSED stop',f)
            continue
        if re.match(r'^([0-9A-F]{8} .*|; +)\| ',l): k=l.rfind('| ')+2
        elif l.startswith(';= '): k=l.find('=',3)+1
        else: continue
        part=l[k:]; pos=[j for j,c in enumerate(part) if c in '0123456789ABCDEFN' and not re.match(r'R\d*$',part[:j+1].split()[-1])]
        for j in (pos[0],pos[-1]):
            new='1' if part[j]!='1' else '0'
            if part[j]=='N': new='1'
            M=L[:]; M[i]=l[:k]+part[:j]+new+part[j+1:]
            if not chk(M,tr): print('MISSED',f,l,'->',M[i][k:])
print(n,'altered results,',m,'missed')

import re,random,subprocess,os,shutil,sys,concurrent.futures as cf
R='/Users/ilg/Work/rassiris'; S=sys.argv[1]; N=int(sys.argv[2]); random.seed(int(sys.argv[3]))
F=['-std=c++20','-O0','-I'+R+'/include','-I'+R+'/src']
files=['assembler','constants','loader','source-text']
rules=[(r' < ',' <= '),(r' <= ',' < '),(r' > ',' >= '),(r' >= ',' > '),(r' == ',' != '),(r' != ',' == '),(r' && ',' || '),(r' \|\| ',' && '),(r' \+ 1\b',' + 2'),(r' - 1\b',' - 2'),(r'\breturn true;','return false;'),(r'\breturn false;','return true;'),(r' \+ (?=[a-z])',' - '),(r'if \((?=[a-z!])','if (!('),(r'\b8\b','9'),(r'\b16\b','15'),(r' \+= ',' -= ')]
c=[]
for f in files:
    L=open(f'{R}/src/{f}.cpp').read().split('\n'); 
    for n,l in enumerate(L):
        t=l.strip()
        if not t or t[0] in '*/#' or t.startswith('/**') or 'static_assert' in t or '"' in t: continue
        if '//' in l: continue
        for a,b in rules:
            if a.startswith('if '):
                m=re.search(r'if \((.*)\)$',l)
                if m: c.append((f,n,l[:m.start(1)]+'!('+m[1]+')'+l[m.end(1):]))
                continue
            for m in re.finditer(a,l): c.append((f,n,l[:m.start()]+b+l[m.end():]))
print(len(c),'candidates'); random.shuffle(c)
objs=subprocess.run(f"ls {R}/build/tests/*.o {R}/build/micro-test-plus/*.o {R}/build/*.o | grep -v deprecated",shell=True,capture_output=True,text=True).stdout.split()
def one(k):
    f,n,new=c[k]; d=f'{S}/m{k}'; os.makedirs(d,exist_ok=True)
    L=open(f'{R}/src/{f}.cpp').read().split('\n'); old=L[n]; L[n]=new; open(f'{d}/{f}.cpp','w').write('\n'.join(L))
    if subprocess.run(['g++',*F,'-c','-o',f'{d}/x.o',f'{d}/{f}.cpp'],capture_output=True).returncode: return 'build',None
    subprocess.run(['g++','-o',f'{d}/t',f'{d}/x.o',*[o for o in objs if not o.endswith(f'/build/{f}.o')]],check=True)
    try: r=subprocess.run(['/bin/sh','-c',f'ulimit -v 4000000 2>/dev/null; exec {d}/t --silent'],capture_output=True,timeout=20,cwd=R).returncode
    except subprocess.TimeoutExpired: r='timeout'
    return ('missed' if r==0 else 'found'),f'{f}.cpp:{n+1}: {old.strip()}  ->  {new.strip()}'
import re as _r
old=set(l.strip() for l in open(S+'/rest.log') if '->' in l)
def label(k): f,n,new=c[k]; L=open(f'{R}/src/{f}.cpp').read().split('\n'); return f'{f}.cpp:{n+1}: {L[n].strip()}  ->  {new.strip()}'
ks=[k for k in range(len(c)) if k<400 or label(k) in old]
ks=[k for k in ks if k>=400] if len(sys.argv)>4 else ks
res={}
with cf.ThreadPoolExecutor(10) as ex:
    for st,t in ex.map(one,ks):
        res[st]=res.get(st,0)+1
        if st=='missed': print(t,flush=True)
print(len(ks),res)

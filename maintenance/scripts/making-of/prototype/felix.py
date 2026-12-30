M32=0xFFFFFFFF; SEEN=set()
OPS=dict(LDL2=8,LDH2=9,LD4=0xA,LD8=0xB,LAS=0xC,CP1=0x10,CP2=0x11,CP4=0x12,SBH2=0x15,SB4=0x16,LD1=0x18,LDC2=0x19,LDC4=0x1A,
 ADL2=0x1C,ADH2=0x1D,AD4=0x1E,SH2=0x20,SH4=0x21,CP1I=0x24,SB4I=0x26,AD4I=0x27,LD1I=0x28,LD2I=0x29,LD4I=0x2A,LDDA=0x2B,
 MP2=0x30,MPU2=0x31,DV2=0x32,DVU2=0x33,BCF=0x34,BCT=0x35,BDF=0x36,BDT=0x37,BRU=0x38,BAL=0x39,LDC=0x43,STS2=0x44,LDS2=0x45,
 IC2=0x46,IC4=0x47,MVSR=0x49,CYBR=0x4B,CPSR=0x4D,TRTR=0x4F,WT=0x57,ST1=0x58,STH2=0x59,ST4=0x5A,ADD=0x61,PACK=0x66,UNPK=0x67,
 MP4=0x69,DV4=0x68,SH8=0x6B,MPD=0x64,DVD=0x65,ZAD=0x60)
NAME={v:k for k,v in OPS.items()}
def I(op,q=0,d=0,b=0,x=None,ind=0):
    X=x is not None
    if X: q=x
    return (ind<<31)|((b-8 if b else 0)<<28)|(q<<24)|(X<<23)|(OPS[op]<<16)|(d&0xFFFF)
def sg(v,n): return v-(1<<n) if v>>(n-1)&1 else v
class CPU:
    def __init__(s): s.m=bytearray(1<<18); s.cc=0; s.p=0
    def rd(s,a,n): a-=a%n if n in(2,4,8) else 0; return int.from_bytes(s.m[a:a+n],'big')
    def wr(s,a,n,v): a-=a%n if n in(2,4,8) else 0; s.m[a:a+n]=(v&((1<<8*n)-1)).to_bytes(n,'big')
    def r(s,i): return s.rd(4*i,4)
    def w(s,i,v): s.wr(4*i,4,v)
    def ea(s,ins):
        b=ins>>28&7; a=(ins&0xFFFF)+(s.r(b+8) if b else 0); ind=ins>>31; q=ins>>24&15; n=0
        while ind:                                   # indirect word: I,B,Q as instr., displacement 24 bits
            n+=1; assert n<=5
            w=s.rd(a&0x3FFFF,4); b=w>>28&7; q=w>>24&15
            a=(w&0xFFFFFF)+(s.r(b+8) if b else 0); ind=w>>31
        if ins>>23&1: a+=s.r(ins>>24&15)
        return a&0xFFFFFF,q
    def zs(s,v,n): s.cc=(s.cc&3)|(8 if v==0 else 4 if v>>(n-1)&1 else 0)
    def add(s,a,b,n,sub=0):
        k=(1<<n)-1; bb=(~b&k) if sub else b
        t=a+bb+sub; r0=t>>n&1; r1=((a&k>>1)+(bb&k>>1)+sub)>>(n-1)&1; v=t&k; D=r0^r1
        s.cc=(8*(v==0))|4*((v>>(n-1)&1)^D)|2*D|((r0^1) if sub else r0); return v
    def shift(s,v,n,A):
        N=A&63; norm,rt,num,circ=(A>>11&1,A>>10&1,A>>9&1,A>>8&1); k=(1<<n)-1; assert not norm
        if circ: N%=n; v=((v>>N|v<<(n-N)) if rt else (v<<N|v>>(n-N)))&k
        elif num:
            if rt: v=(sg(v,n)>>N)&k
            else: v=(v&1<<(n-1))|(v<<N&k>>1)
        else: v=v>>N if rt else v<<N&k
        s.zs(v,n); return v
    def dec(s,a,L): h=s.m[a:a+L].hex(); return int(h[:-1])*(-1 if h[-1] in'bd' else 1)
    def pdec(s,a,L,v):
        t=str(abs(v)).zfill(2*L-1); D=len(t)>2*L-1; t=t[-(2*L-1):]+('d' if v<0 else 'c')
        s.m[a:a+L]=bytes.fromhex(t); s.cc=(s.cc&1)|(2*D|4*(v<0) if D else 8 if v==0 else 4 if v<0 else 0)
    def step(s):
        ins=s.rd(s.p,4); s.p+=4; op=NAME[ins>>16&127]; SEEN.add(op); X=ins>>23&1; Q=0 if X else ins>>24&15; R=Q; A,q2=s.ea(ins); a=A&0x3FFFF
        hi=lambda:s.r(R)>>16
        def whi(v): s.wr(4*R,2,v)
        if op=='LD1': v=s.rd(a,1); s.wr(4*R,1,v); s.zs(v,8)
        elif op=='LDH2': v=s.rd(a,2); whi(v); s.zs(v,16)
        elif op=='LDL2': v=s.rd(a,2); s.w(R,v); s.zs(v,32)
        elif op=='LD4': v=s.rd(a,4); s.w(R,v); s.zs(v,32)
        elif op=='LD8': v=s.rd(a,8); s.wr(4*R,8,v); s.zs(v,64)
        elif op=='LAS':
            v=s.rd(a,4); s.w(R,v); s.zs(v,32)
            if a>=64: s.wr(a,4,v|1<<31)
        elif op=='LDC2': whi(s.add(0,s.rd(a,2),16,1))
        elif op=='LDC4': s.w(R,s.add(0,s.rd(a,4),32,1))
        elif op=='LD1I': s.wr(4*R,1,A)
        elif op=='LD2I': whi(A)
        elif op=='LD4I': s.w(R,A)
        elif op=='LDS2': k=s.r(R+1)>>16; v=s.rd(a,2)&k|hi()&~k; whi(v); s.zs(v,16)
        elif op=='STS2': k=s.r(R+1)>>16; s.wr(a,2,hi()&k|s.rd(a,2)&~k)
        elif op=='ST1': s.wr(a,1,s.r(R)>>24)
        elif op=='STH2': s.wr(a,2,hi())
        elif op=='ST4': s.wr(a,4,s.r(R))
        elif op in('ADH2','SBH2'): whi(s.add(hi(),s.rd(a,2),16,op=='SBH2'))
        elif op in('AD4','SB4'): s.w(R,s.add(s.r(R),s.rd(a,4),32,op=='SB4'))
        elif op=='ADL2': s.w(R,s.add(s.r(R),s.rd(a,2),32))
        elif op in('AD4I','SB4I'): s.w(R,s.add(s.r(R),A,32,op=='SB4I'))
        elif op in('IC2','IC4'):
            n=int(op[2]); v=s.add(s.rd(a,n),Q,8*n)
            s.wr(a,n,v)
        elif op=='CP2': s.add(hi(),s.rd(a,2),16,1)
        elif op=='CP4': s.add(s.r(R),s.rd(a,4),32,1)
        elif op in('CP1','CP1I'):
            x=s.r(R)>>24; y=A&255 if op=='CP1I' else s.rd(a,1); s.cc=(s.cc&6)|8*(x==y)|(x<y)
        elif op=='MP2': v=sg(hi(),16)*sg(s.rd(a,2),16)*2&M32; s.w(R,v); s.zs(v,32)
        elif op=='MPU2': v=hi()*s.rd(a,2); s.w(R,v)
        elif op=='MP4': v=sg(s.r(R),32)*sg(s.rd(a,4),32)*2&(1<<64)-1; s.wr(4*R,8,v); s.zs(v,64)
        elif op=='DVU2': n,d=s.r(R),s.rd(a,2); s.w(R,(n//d)<<16|n%d)
        elif op in('SH2','SH4','SH8'):
            n=int(op[2]); s.wr(4*R,n,s.shift(s.rd(4*R,n),8*n,A)) if n<8 else s.wr(4*R,8,s.shift(s.rd(4*R,8),64,A))
        elif op=='BRU': s.p=a&~3
        elif op=='BAL': s.w(R,s.p); s.p=a&~3
        elif op=='BCT':
            if Q&s.cc: s.p=a&~3
        elif op=='BCF':
            if not Q&s.cc: s.p=a&~3
        elif op in('BDF','BDT'):
            v=s.r(R); hit=bool(v>>24&15&s.cc)
            if hit==(op=='BDT'):
                n=(v&0xFFFFFF)-(v>>28); s.w(R,v&0xFF000000|n&0xFFFFFF)
                if n>=0: s.p=a&~3
        elif op=='LDC': v=s.rd(a,1)&15; s.cc=v&Q|s.cc&~Q
        elif op=='MVSR':
            f,L=s.r(R)&0x3FFFF,s.r(R+1)&0xFFFF
            for i in range(L): s.m[a+i]=s.m[f+i]
            if L: s.w(R,f+L); s.w(R+1,a+L)
        elif op=='CYBR':
            f,L=s.r(R)&0x3FFFF,s.r(R+1)&0xFFFF; s.m[f:f+L]=bytes([A&255])*L; s.w(R,f+L); s.w(R+1,0)
        elif op=='CPSR':
            f,L=s.r(R)&0x3FFFF,s.r(R+1)&0xFFFF; i=0
            while i<L and s.m[f+i]==s.m[a+i]: i+=1
            s.cc=(s.cc&6)|(8 if i==L else int(s.m[f+i]<s.m[a+i])); s.w(R,f+L); s.w(R+1,i)
        elif op=='TRTR':
            P=s.rd(a,4); M1=P>>27&1; M4=P>>24&1; E,F,G,H=[P>>i&1 for i in(19,18,17,16)]; m=P>>8&255; cr=P&255&m
            f,L=s.r(0)&0x3FFFF,s.r(1)&0xFFFF; stop=0; i=0
            while i<L:
                c=s.m[f+i]; t=s.m[(s.r(R)+c)&0x3FFFF] if R else c; x=(t if H and R else c)&m
                Z,C=x==cr,x<cr; stop=G^(Z&M1|C&M4)
                if R and(not stop or F): s.m[f+i]=t
                i+=1; s.cc=8*Z|2*(i<L)|C
                if stop: break
            if stop: r0,r1=[(f,i-1),(f,i),(f+i-1,L-i+1),(f+i,L-i)][2*E+F]
            else: r0,r1=(f+L,0) if E else (f,L); s.cc&=~2
            s.w(0,r0); s.w(1,r1)
        elif op in('PACK','UNPK','ZAD','ADD','MPD','DVD','LDDA'):
            L1=(q2 if ins>>31 else ins>>24&15) or 16; rr=R if ins>>31 else 0
            a2=s.r(rr)&0x3FFFF; L2=(s.r(rr)>>24&15) or 16
            if op=='LDDA': s.w(rr,(L1&15)<<24|a)
            elif op=='PACK':
                n=s.r(rr+1)&31; z=s.m[a2:a2+n]; v=int(''.join('%d'%(c&15) for c in z)); s.pdec(a,L1,-v if z[-1]>>4 in(11,13) else v)
            elif op=='UNPK':
                n=s.r(rr+1)&31; v=s.dec(a,L1); t=str(abs(v)).zfill(n)[-n:]; z=bytearray(0xF0|int(c) for c in t); z[-1]=(0xD0 if v<0 else 0xC0)|z[-1]&15; s.m[a2:a2+n]=z
            elif op=='ZAD': s.pdec(a2,L2,s.dec(a,L1))
            elif op=='ADD': s.pdec(a2,L2,s.dec(a2,L2)+s.dec(a,L1))
            elif op=='MPD': s.pdec(a2,L2,s.dec(a2,L2)*s.dec(a,L1))
        elif op=='WT': return False
        else: raise Exception(op)
        return True
    def run(s,p):
        s.p=p
        for _ in range(100000):
            if not s.step(): return
        raise Exception('loop')

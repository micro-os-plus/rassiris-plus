from felix import *
ok=bad=0; used=set()
def chk(name,got,exp):
    global ok,bad
    if got==exp: ok+=1
    else: bad+=1; print('MISMATCH',name,'got',got,'book',exp)
B=0x1000; D=0x100
def new(data=b'',prog=()):
    c=CPU(); c.w(14,B); c.m[B+D:B+D+len(data)]=data
    for i,w in enumerate(prog): c.wr(B+4*i,4,w)
    return c
def seq(title,c,rows):
    for ins,(where,n),val,cc in rows:
        c.wr(B,4,ins); c.p=B; o=f'{c.cc:04b}'; used.add(NAME[ins>>16&127]); c.step()
        if val is not None: chk(f'{title} {NAME[ins>>16&127]} value',f'{c.rd(where,n):0{2*n}X}',val)
        f=f'{c.cc:04b}'; chk(f'{title} {NAME[ins>>16&127]} ZSDC',f,''.join(p if e=='N' else e for p,e in zip(o,cc)))
d=lambda o:dict(b=14,d=D+o); R=lambda r:(4*r,4)
w=lambda *v:b''.join((x&M32).to_bytes(4,'big') for x in v)
# p.125 ex.1
c=new(w(-1,10,0xBB,0))
seq('p125',c,[(I('LD4',0,**d(0)),R(0),'FFFFFFFF','01NN'),(I('LDH2',0,**d(4)),R(0),'0000FFFF','10NN'),(I('LD4I',0,-1,x=0),R(0),'0001FFFE','NNNN'),
 (I('LDL2',0,**d(10)),R(0),'000000BB','00NN'),(I('LD2I',0,0xFF),R(0),'00FF00BB','NNNN')])
# p.126 ex.2
c=new(w(100,0xFFF00000,100)); a=B+D
seq('p126',c,[(I('LAS',2,**d(0)),R(2),'00000064','00NN'),(I('LAS',2,**d(0)),R(2),'80000064','01NN'),(I('LD2I',0,0x8003),(0,2),'8003','NNNN'),(I('LD2I',1,0x7012),(4,2),'7012','NNNN'),
 (I('LDS2',0,**d(4)),(0,2),'F011','01NN'),(I('LD2I',1,0xAFFF),(4,2),'AFFF','NNNN'),(I('STS2',0,**d(6)),(a+6,2),'A011','NNNN'),(I('LDC4',0,**d(8)),R(0),'FFFFFF9C','0101'),
 (I('LDC2',0,**d(8)),R(0),'0000FF9C','1000'),(I('LDC2',2,8),(8,2),'0064','0011')])
# p.148 ex.1 : A1=RA'A3',A2=0,A3=1,A4=2,A5=FFFF
c=new(w(B+D+8,0,1,2)+b'\xff\xff')
seq('p148',c,[(I('LD4',0,**d(4)),R(0),'00000000','10NN'),(I('AD4I',0,6),R(0),'00000006','0000'),(I('ADH2',0,**d(16)),R(0),'FFFF0006','0100'),(I('AD4',0,**d(0),ind=1),R(0),'FFFF0007','0100'),
 (I('ADH2',0,**d(10)),R(0),'00000007','1001'),(I('ADL2',0,**d(16)),R(0),'00010006','0000'),(I('LD4I',10,**d(8)),R(10),f'{a+8:08X}','NNNN'),(I('AD4',0,4,b=10),R(0),'00010008','0000'),
 (I('ADH2',0,8,x=10),R(0),'00000008','1001')])
c=new(w(0,0)); c.wr(B+D+16,2,0xFFFF); c.w(0,B+D+16)
seq('p148b',c,[(I('IC2',7,**d(4)),(a+4,4),'00070000','0000'),(I('IC2',1,0,ind=1),(a+16,2),'0000','1001'),(I('LD2I',4,0x7000),(16,2),'7000','NNNN')])
c.wr(a,2,0x4000); seq('p149',c,[(I('ADH2',4,**d(0)),(16,2),'B000','0010')])
# p.149 ex.2/3
c=new(w(4)); c.w(1,4)
seq('p149',c,[(I('SB4I',1,4),R(1),'00000000','1000'),(I('SB4I',1,4),R(1),'FFFFFFFC','0101'),(I('LD4I',0,5,x=1),R(0),'00000001','NNNN'),(I('SBH2',0,2),R(0),'FFFF0001','0101')])
c=new(w(0x1FFFF,-1,-1,1,0x04F0700F))
seq('p149c',c,[(I('LD8',0,**d(0)),(0,8),'0001FFFFFFFFFFFF','00NN'),(I('CP4',0,**d(12)),R(0),None,'0000'),(I('CP4',0,**d(8)),R(0),None,'0001'),(I('CP2',0,**d(14)),R(0),None,'1000'),
 (I('CP2',0,**d(12)),R(0),None,'0000'),(I('CP2',0,**d(8)),R(0),None,'0001'),(I('CP1',0,**d(12)),R(0),None,'1NN0'),(I('CP1',0,**d(8)),R(0),None,'0NN1'),(I('CP1',1,1),R(1),None,'0NN0'),
 (I('CP1I',1,0xFF),R(1),None,'1NN0'),(I('CP1I',1,100),R(1),None,'0NN0'),(I('LD4',3,**d(16)),R(3),'04F0700F','00NN'),(I('CP2',0,2),R(0),None,'0101')])
# p.150 signed halfword & word multiply
for x,y in((123,-45),(-9999,9999),(-7,-8)):
    c=new(b'',[I('MP2',0,4),I('SH4',0,0x601),I('WT')]); c.wr(0,2,x); c.wr(4,2,y); c.run(B); chk('p150 MP2',sg(c.r(0),32),x*y)
    c=new(b'',[I('MP4',0,8),I('SH8',0,0x601),I('WT')]); c.w(0,x*77777); c.w(2,y*1234); c.run(B); chk('p150 MP4',sg(c.rd(0,8),64),x*77777*y*1234)
# p.191 ex.2 bit reversal with BDF, mask 1000001F
c=new(w(0x1000001F),[I('LD4',2,**d(0)),I('SH4',0,0x101),I('SH8',0,0x401),I('SH4',0,0x001),I('BDF',2,4,b=14),I('WT')])
c.w(0,0x12345678); c.run(B); chk('p191 BDF bit reverse',f'{c.r(1):032b}',f'{0x12345678:032b}'[::-1])
# p.316 BINDEC
for n,e in((1975,'F1F9F7F5'),(42,'4040F4F2')):
    P=[I('LDH2',1,**d(0)),I('LD4I',2,**d(12)),I('BAL',3,16,b=14),I('WT'),
     I('LD2I',4,0xF400),I('SB4I',2,1),I('SH4',1,0x410),I('DVU2',1,**d(2)),I('LD1I',0,0xF0,x=1),I('ST1',0,0,x=2),I('SH2',4,1),I('BCT',4,20,b=14),
     I('LDC',15,8,ind=1),I('BCT',15,12,ind=1),I('ST1',4,8,ind=1),I('IC4',1,8),I('BRU',0,48,b=14)]
    c=new(n.to_bytes(2,'big')+b'\0\x0a',P); c.run(B); chk('p316 BINDEC',c.m[a+8:a+12].hex().upper(),e)
# p.317 ex.11 TRTR w/o translation; p.321 ex.13 blank test
s='3BBA*A12'.encode('cp037'); c=new(w(0x0800FF00|0xC1)+s); c.w(0,a+4); c.w(1,8)
c.wr(B,4,I('TRTR',0,**d(0))); c.p=B; c.step(); chk('p317 TRTR',(c.r(0),c.r(1)),(a+4,3))
c=new(w(0x080EFF40)+b'\x40'*8); c.w(0,a+4); c.w(1,8); c.wr(B,4,I('TRTR',0,**d(0))); c.p=B; c.step(); chk('p321 TRTR all blank Z',c.cc>>3,1)
# p.218 decimal add & multiply, p.217/218 programs
c=new(b'\xf7\xf5\xf6\xf8',[I('LD4I',0,**d(0)),I('LD4I',1,2),I('PACK',2,**d(8)),I('LD4I',0,**d(2)),I('PACK',2,**d(10)),I('LDDA',2,**d(10)),I('ADD',2,**d(8)),I('LD4I',0,**d(12)),I('LD4I',1,3),I('UNPK',2,**d(10)),I('WT')])
c.run(B); chk('p218 75+68',c.m[a+12:a+15].hex().upper(),'F1F4C3')
c=new(bytes.fromhex('123c045d'),[I('LDDA',4,**d(8)),I('ZAD',2,**d(2)),I('MPD',2,**d(0)),I('LD4I',0,**d(12)),I('LD4I',1,6),I('UNPK',4,**d(8)),I('WT')])
c.run(B); chk('p218 123*-45',c.m[a+12:a+18].hex().upper(),'F0F0F5F5F3D5')
# p.220 PACK,0 *ADI,7 : Q and 24-bit address taken from the indirect word
c=new(b'\xf4\xf2',[I('LD4I',0,**d(0)),I('LD4I',1,2),I('PACK',d=D+8,b=14,x=7,ind=1),I('WT')]); c.wr(a+8,4,2<<24|a); c.run(B); chk('p220 PACK indirect',c.m[a:a+2].hex(),'042c')
# fig 3.10
chk('fig3.10 encode',f"{I('LD4',b=11,d=0x4C,x=7):08X}",'378A004C')
# p.177/178 CPSR: 4th byte lower -> Z=0, S,D unchanged, C=1; R0 += 6, R1 = 3
for pre in (0,6):
    c=new(b'\0\0\0\x01\x02\x03'+b'\0\0\0\xf3\xf3\xf3'); c.cc=pre; c.w(0,a); c.w(1,6); c.wr(B,4,I('CPSR',0,**d(6))); c.p=B; c.step()
    chk('p178 CPSR',(c.cc,c.r(0),c.r(1)),(pre|1,a+6,3))
# p.184: BRU *4*R must equal BRU 0,R, also for a return address above 64K
for x in (I('BRU',0,32,ind=1),I('BRU',0,0,x=8)):
    c=new(); c.w(8,0x2A000); c.wr(B,4,x); c.p=B; c.step(); chk('p184 return >64K',c.p,0x2A000)
print('ok',ok,'bad',bad)

# candidate correction of the p.149 line
c=CPU(); c.w(3,0x04F0700F); c.wr(B,4,I('CP2',3,14)); c.p=B; c.step(); print('CP2,3 14 ->',f'{c.cc:04b}')
print(len(SEEN),'distinct opcodes executed:',*sorted(SEEN))

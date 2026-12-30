import subprocess,shutil,os
S='/private/tmp/claude-501/s/388069622071/scratchpad/mut'; R='/Users/ilg/Work/rassiris'
shutil.rmtree(S,ignore_errors=True); shutil.copytree(R,S,ignore=shutil.ignore_patterns('docs','build','.DS_Store','.claude','.github','xpacks'))
os.symlink(R+'/xpacks',S+'/xpacks'); subprocess.run(['make','-s','-j8','CXXFLAGS=-O0'],cwd=S,check=True)
src=open(R+'/src/cpu.cpp').read()
M=[('max_levels = 5','max_levels = 6'),('storage.reg(base + 8)','storage.reg(base)'),('if (in.indexed) a += storage.reg(in.q);','if (in.indexed && !in.indirect) a += storage.reg(in.q);'),
('return a & 0xFFFFFF;','return a & 0x3FFFF;'),('if (!result.completed()) p_ = start;',''),
('if (!a_is_register) storage.write(a, 4, value | 0x80000000);','storage.write(a, 4, value | 0x80000000);'),
('storage.reg(r | 1)','storage.reg((r + 1) & 15)'),
('case Op::LDL2: {\n      const auto value = memory(2);\n      set_word(value);','case Op::LDL2: {\n      const auto value = memory(2);\n      storage.write(at + 2, 2, value);'),
('set_zero_sign(value, odd ? 32 : 64);','set_zero_sign(value, 64);'),
('odd ? std::uint64_t{reg} << 32 | reg : pair()','pair()'),
('if (r != 0) storage.write','storage.write'),
('product == std::int64_t{1} << 30','false'),('product == std::int64_t{1} << 62','false'),
('compare_bytes(reg >> 24, a & 0xFF)','compare_bytes(reg >> 24, a & 0x7F)'),
('case Op::CP4: subtract(reg, memory(4), 32); return {};','case Op::CP4: subtract(reg, memory(4), 32); return overflow_check();'),
('set_word(p_); jump(a)','set_word(p_ - 4); jump(a)'),
('((count - decrement) & 0xFFFFFF));\n  if (count >= decrement)','((count - decrement) & 0xFFFFFF));\n  if (count > decrement)'),
('if (((mask & flags_) != 0) != wanted) return;','if (((mask & flags_) != 0) == wanted) return;'),
('divisor << 16 <= dividend','divisor << 16 < dividend'),('magnitude(n) >= magnitude(d) << bits','magnitude(n) > magnitude(d) << bits'),
('n % (2 * d)','magnitude(n) % magnitude(2 * d)'),
('storage.write(4 * (r + 1), 2, count - done);','storage.write(4 * (r + 1), 2, done);'),('if (!(r & 1)) storage.write(4 * (r + 1)','storage.write(4 * (r + 1)'),
('value != 0 && !normalised','!normalised'),('overflow |= next_differs();','overflow = next_differs();'),
('right ? bits - count % bits : count','right ? count : count'),('count < bits ? count : bits - 1','count & (bits - 1)'),
('sign_bit(sum, bits) != overflow','sign_bit(sum, bits)'),('carry_out != borrow_flag','carry_out'),
('carry_in != carry_out','carry_out'),('|| masks.binary','&& masks.binary'),('& ~1u; }','; }'),
('if ((a & address_mask) < register_bytes) return;\n    storage.set_reg','if (false) return;\n    storage.set_reg'),
('if ((a & address_mask) < register_bytes) return;\n    storage.write','if (false) return;\n    storage.write'),
('set_flag(flag::C, x < y)','set_flag(flag::C, x <= y)'),('op == Op::EX4 ? reg & y : op == Op::MG4 ? reg | y','op == Op::EX4 ? reg & y : op == Op::MG4 ? reg ^ y'),
('storage.fetch(*a)','static_cast<std::uint32_t>(storage.read(*a, 4))'),
]
h=open(R+'/include/felix/cpu.h').read(); k=n=0
for a,b in M:
    inh=a in h and a not in src
    t=h if inh else src
    if a not in t: print('no such text:',a[:60]); continue
    f=S+('/include/felix/cpu.h' if inh else '/src/cpu.cpp'); open(f,'w').write(t.replace(a,b,1)); n+=1
    for o in('cpu.o','libfelix.a','felix-tests'):
        if os.path.exists(S+'/build/'+o): os.remove(S+'/build/'+o)
    r=subprocess.run(['make','-s','-j8','CXXFLAGS=-O0'],cwd=S,capture_output=True,text=True)
    try: ok=r.returncode==0 and subprocess.run([S+'/build/felix-tests'],capture_output=True,timeout=20).returncode==0
    except subprocess.TimeoutExpired: ok=False
    if r.returncode: print('did not build:',a[:60]); n-=1
    elif ok: print('SURVIVED:',repr(a[:70]))
    else: k+=1
    open(f,'w').write(t)
print(k,'of',n,'caught')

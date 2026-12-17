"""Weapon settings. Off must act like the clean game, on like the fixed patches in basic.r2."""
import itertools,struct
from emulator import Q,clean_game
import test_overlay as T
clean=clean_game()
FIXED={0x2BADA4:0x4E800020,0x2B0C24:0x60000000,0x2B0C3C:0xC023D3BC,0x2B7468:0x38800000,0x2B0D30:0x48000078,0x2BEFC4:0xEFDEF028}
fixed=bytearray(clean)
for a,v in FIXED.items(): struct.pack_into('>I',fixed,a-0x10000,v)
ok=True
def chk(n,c):
    global ok; ok&=bool(c); print('PASS' if c else 'FAIL',n)
PS=0x30050000; WS=0x30070000; DV=0x30080000; RET=0x7777770
bits=lambda f:struct.unpack('>Q',struct.pack('>d',f))[0]
class M:
    def __init__(s,u): s.u=u; s.w(0x1EC87EC,DV); s.f(DV+8,.75)
    def w(s,a,v): s.u.mem_write(a,struct.pack('>I',v&0xffffffff))
    def f(s,a,v): s.u.mem_write(a,struct.pack('>f',v))
    def r(s,a): return struct.unpack('>I',s.u.mem_read(a,4))[0]
    def go(s,start,stops,regs,stubs=()):
        s.u.reg_write(2,0x6AE2C8); s.u.reg_write(67,RET)
        x=s.u.run(start,set(stops),regs,{k:None for k in stubs})
        assert s.u.reg_read(2)==0x6AE2C8
        return x['stop'],x['calls']
    def ammo(s,ent,used):
        stop,calls=s.go(0x2BADA4,{RET},{3:PS,4:ent,5:1,6:used,7:0,29:29,30:30,31:31},(0x2B9430,0x2BAC14))
        return [(p,g[3:8]) for p,g in calls],s.u.reg_read(1),s.u.reg_read(67),[s.u.reg_read(i) for i in (29,30,31)]
    def rapid(s,perk,delay):
        s.w(PS+0x4B0,perk); s.w(WS+0x200,delay); s.w(WS+0x204,0)
        stop,_=s.go(0x2B0C10,{0x2B0CB8},{29:PS,20:WS,28:delay,27:27,30:30})
        return stop,s.u.reg_read(28)&0xffffffff,s.u.reg_read(1),[s.u.reg_read(i) for i in (20,27,29,30)]
    def auto(s,shots):
        s.w(WS+0x214,shots); stop,_=s.go(0x2B743C,{0x2B7480},{28:WS}); return stop,s.r(WS+0x214)
    def burst(s,n): return s.go(0x2B0D2C,{0x2B0DA8,0x2B0D3C},{3:n})[0]
    def recoil(s,flags,scale,kick):
        s.w(PS+0x334,flags); s.w(PS+0xAD48,scale)
        for i,v in {1:.3,2:4.,3:-2.,4:3.,5:1.,29:.7,30:kick}.items(): s.u.reg_write(71+i,bits(v))
        s.go(0x2BEFA4,{0x2BF024},{31:PS,29:WS,28:28}); return [s.u.reg_read(71+i)&~(1<<63) for i in (1,29,30)]   # -0 is 0, too
def results(m): return dict(
    ammo=[m.ammo(0x1234,n) for n in (1,2,30)],
    rapid=[m.rapid(p,t) for p in (0,4,0xFFFFFFFF,0xFFFFFFFB) for t in (30,100,750)],
    auto=[m.auto(n) for n in range(6)], burst=[m.burst(n) for n in range(7)],
    recoil=[m.recoil(f,s,k) for f in (0,0x400,0x200,0x600) for s in (40,100) for k in (1.,2.5)])
C,F=M(Q(clean)),M(Q(bytes(fixed)))
c,f=results(C),results(F)
chk('reference: clean game takes ammo, counts shots, pauses after a burst, has recoil',
    all(len(x[0])==2 for x in c['ammo']) and c['auto'][1][1]==2 and c['burst'][3]==0x2B0D3C and not any(0 in x for x in c['recoil']))
chk('reference: fixed patches do none of it',
    all(x[0]==[] for x in f['ammo']) and all(x[1]==0 for x in f['auto']) and set(f['burst'])=={0x2B0DA8} and all(x==[0,0,0] for x in f['recoil']))
print('   weapon clock steps (higher = faster), clean:',[x[1] for x in c['rapid']],'rapid fire:',[x[1] for x in f['rapid']])

# ---- the patched game, with its settings changed through the menu
T.inp(); T.key(13); T.key(19); T.key(20); T.key(14)
for _ in range(60): hud=T.hud_()
def rows():
    t=T.texts(T.hud_()); i=t.index('Enemy boxes'); return dict(zip(t[i:-1:2],t[i+1:-1:2]))
def toggle(name):
    up=len(rows())-list(rows()).index(name)
    for k,n in ((15,up),(21,1),(17,up)):
        for _ in range(n): T.key(k); T.key(k+1)
PARTS={'Rapid fire':('rapid','auto','burst'),'No recoil':('recoil',),'Unlimited ammo':('ammo',)}
before=rows(); chk('all three are on at the start',all(before[n]=='On' for n in PARTS))
N=M(T.u)
for on in itertools.product((0,1),repeat=3):
    want={name:('Off','On')[i] for name,i in zip(PARTS,on)}
    for name,value in want.items():
        if rows()[name]!=value: toggle(name)
    chk('menu shows %s, the other rows are unchanged'%want,rows()=={**before,**want})
    n=results(N); bad=[p for name,parts in PARTS.items() for p in parts if n[p]!=(f if want[name]=='On' else c)[p]]
    chk('   the weapons act like it %s'%(bad or ''),not bad)
low=max(q[1][1]+q[1][3] for q in T.hud_() if q[0]=='rect' and q[1][0]<420); print('   menu ends at y = %.0f of 720'%low)
chk('the menu stays above the money display (y 640)',low<640.5)
print('ALL PASS' if ok and T.ok else 'SOME FAILED')
for m in (C,F,N): m.u.p.kill()

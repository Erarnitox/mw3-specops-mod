"""Weapon settings. Off must act like the clean game, on like the fixed patches in basic.r2."""
import itertools,os,struct
from emulator import Q,ROOT,game
clean=open(os.path.join(ROOT,'work','default.elf'),'rb').read(); new=game()
FIXED={0x2BADA4:0x4E800020,0x2B0C24:0x60000000,0x2B0C3C:0xC023D3BC,0x2B7468:0x38800000,0x2B0D30:0x48000078,0x2BEFC4:0xEFDEF028}
fixed=bytearray(clean)
for a,v in FIXED.items(): struct.pack_into('>I',fixed,a-0x10000,v)
ok=True
def chk(n,c):
    global ok; ok&=bool(c); print('PASS' if c else 'FAIL',n)
OPT=0x25AFC04; RAPID,RECOIL,AMMO,GOD=14,15,16,17
PS=0x30010000; WS=0x30030000; DV=0x30040000; RET=0x7777770
bits=lambda f:struct.unpack('>Q',struct.pack('>d',f))[0]
class M:
    def __init__(s,image): s.u=Q(bytes(image)); s.setup()
    def setup(s): s.w(0x1EC87EC,DV); s.f(DV+8,.75)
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
        stop,_=s.go(0x2BEFA4,{0x2BF024},{31:PS,29:WS,28:28}); return stop,s.u.reg_read(71+1),s.u.reg_read(71+29),s.u.reg_read(71+30)
def results(m): return dict(
    ammo=[m.ammo(0x1234,n) for n in (1,2,30)],
    rapid=[m.rapid(p,t) for p in (0,4,0xFFFFFFFF,0xFFFFFFFB) for t in (30,100,750)],
    auto=[m.auto(n) for n in range(6)], burst=[m.burst(n) for n in range(7)],
    recoil=[m.recoil(f,s,k) for f in (0,0x400,0x200,0x600) for s in (40,100) for k in (1.,2.5)])
C,F,N=M(clean),M(fixed),M(new)
c,f=results(C),results(F)
zero=lambda b:(b<<1)&(2**64-1)==0
chk('reference: clean game takes ammo, counts shots, pauses after a burst, has recoil',
    all(len(x[0])==2 for x in c['ammo']) and c['auto'][1][1]==2 and c['burst'][3]==0x2B0D3C and not any(zero(x[2]) for x in c['recoil']))
chk('reference: fixed patches do none of it',
    all(x[0]==[] for x in f['ammo']) and all(x[1]==0 for x in f['auto']) and set(f['burst'])=={0x2B0DA8} and all(zero(x[1]) and zero(x[2]) for x in f['recoil']))
print('   weapon clock steps (higher = faster), clean:',[x[1] for x in c['rapid']],'rapid fire:',[x[1] for x in f['rapid']])
use={RAPID:('rapid','auto','burst'),RECOIL:('recoil',),AMMO:('ammo',)}
for on in itertools.product((0,1),repeat=3):
    s=dict(zip((RAPID,RECOIL,AMMO),on))
    for k,v in s.items(): N.u.mem_write(OPT+k,bytes([v]))
    n=results(N)
    bad=[t for k,ts in use.items() for t in ts if n[t]!=(f if s[k] else c)[t]]
    if 'recoil' in bad and s[RECOIL]: bad=[b for b in bad if b!='recoil' or not all(x[0]==0x2BF024 and zero(x[1]) and zero(x[2]) for x in n['recoil'])]
    chk('rapid fire %d, no recoil %d, unlimited ammo %d: each acts only on its own part %s'%(*on,bad or ''),not bad)
for m in (C,F,N): m.u.p.kill()

# the same three through the menu
import test_overlay as T
opt=lambda i:T.u.mem_read(OPT+i,1)[0]
T.fin=T.go(0x85748,0x8574C,{})
chk('all three are on after the first frame, before a game starts',[opt(i) for i in (RAPID,RECOIL,AMMO,GOD)]==[1]*4)
T.inp(); T.key(13); T.key(19); T.key(20); T.key(14)
up=lambda:(T.key(15),T.key(16)); right=lambda:(T.key(21),T.key(22))
up()
for name,i in (('Unlimited ammo',AMMO),('No recoil',RECOIL),('Rapid fire',RAPID)):
    up(); before=[opt(k) for k in range(18)]; right(); a=[opt(k) for k in range(18)]
    for _ in range(40): hud=T.go(0x22EF8,0x22EFC,{3:0,4:2})
    t=[q for q in hud if q[0]=='text']; j=[q[1] for q in t].index(name)
    chk(f'menu: "{name}" turns off, nothing else changes, "Off" is shown',a==[0 if k==i else v for k,v in enumerate(before)] and t[j+1][1]=='Off')
    right(); chk(f'menu: "{name}" turns on again',[opt(k) for k in range(18)]==before)
panel=[q for q in hud if q[0]=='rect']
low=max(q[1][1]+q[1][3] for q in panel if q[1][0]<420); print('   menu ends at y = %.0f of 720'%low)
chk('menu with 18 rows stays above the money display (y 640)',low<640)
print('ALL PASS' if ok and T.ok else 'SOME FAILED'); T.u.p.kill()

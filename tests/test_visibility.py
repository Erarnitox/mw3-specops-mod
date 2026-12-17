"""The game's own visibility code (0x13308 -> 0x12FA8 -> 0x12B68) sets the flag; the overlay reads it."""
import test_overlay as E, struct
from test_overlay import *
BLOCK=set()                                   # enemies with something in the way
def ff(i,v): u.reg_write(71+i,struct.unpack('>Q',struct.pack('>d',v))[0])
EXT={0x132F60:'fwd',0x12AA0:'mid',0x18B088:'tag',0x132E74:'eye',0x14ECC0:'trace',0x1F9770:'hitent',0x2D1910:'smoke',0x12D50:'send',0x1F96B0:'anglesub',0x1F94F0:'hitloc'}
def update(n):
    stop=0x7777770
    want=set(EXT)|{stop}
    for b in u.bp-want: u.cmd('z0,%x,4'%b)
    for b in want-u.bp: u.cmd('Z0,%x,4'%b)
    u.bp=want
    u.reg_write(1,0x30100000); u.reg_write(2,0x6AE2C8); u.reg_write(67,stop); u.reg_write(3,GE(n)); u.reg_write(64,0x13308); seen=[]
    while 1:
        x=u.cmd('c'); pc=u.reg_read(64); assert x.startswith(('T05','S05')),(x,hex(pc))
        if pc==stop: return seen
        k=EXT[pc]; a=[u.reg_read(i)&0xffffffff for i in range(3,9)]; ret=0; seen.append(k)
        if k=='fwd': wf(a[1],1.0,0.0,0.0)
        elif k=='mid': wf(a[1],0,0,36.0,16,16,36)
        elif k=='tag': p=rf(GE(n)+0xEC,3); wf(a[2],p[0],p[1],p[2]+60)
        elif k=='eye': wf(a[1],0,0,60.0)
        elif k=='trace': wf(a[0],0.4 if n in BLOCK else 1.0)
        elif k=='hitent': ret=1022                 # the world
        elif k=='smoke': ff(1,1.0)
        u.reg_write(3,ret); u.reg_write(64,u.reg_read(67))
def frames(c=10):
    for _ in range(c):
        w(LV+0x34,r(LV+0x34)+50)
        for n in (10,11,12,13,14,17): update(n)
def flag(n): return r(GE(n)+0x13C)
GREEN,RED=.35,1.0
def colours():
    inp(0); o=[]
    for c in go(0x22E20,0x22E24,{3:0}):
        if c[0]=='quad': o.append('green' if abs(c[2][0]-GREEN)<.01 else 'red')
    return o
for n in (10,11,12,13,14,17): w(GE(n)+0x13C,0); u.mem_write(GE(n)+0xB0,b'\1'); w(GE(n)+0x90,0xFFFFFF)
w(GE(16)+0x150,0); w(GE(17)+0x13C,0); w(0x6C1AA0,0x30007000); wf(0x30007008,16.0); w(LV+0x34,1000)
u.mem_write(0x1693388,b'\0\5'); w(0x6AECCC,1)
print('before:',colours()); chk('flags clear: all red',set(colours())=={'red'})
BLOCK|={11}; frames()
print('flags:',{n:hex(flag(n)) for n in (10,11,12,13,14,17)})
chk('game sets 0x80000 for player 0 on enemies in the open',all(flag(n)==0x80000 for n in (10,12,17)))
chk('game leaves it clear: blocked, behind player, friendly',all(flag(n)==0 for n in (11,13,14)))
c=colours(); print('overlay:',c); chk('overlay colours match the game (10,11,12,17)',c==['green','red','green','green'])
wf(CA+0x58,-5.0,30.0)
for _ in range(40): inp(0x800)
chk('aimbot locks using the game-set flag',abs(rf(CA+0x5C)[0]-30.0-2.2876)<.02)
BLOCK|={10,12,17}; frames(); chk('enemies go behind cover: all red again',set(colours())=={'red'})
wf(CA+0x58,-5.0,30.0); inp(0x800); chk('aimbot ignores enemies behind cover',rf(CA+0x58,2)==(-5.0,30.0))
BLOCK-={17}; frames(); chk('one steps out: only that one turns green',colours()==['red','red','red','green'])
print('ALL PASS' if E.ok else 'SOME FAILED'); u.p.kill()

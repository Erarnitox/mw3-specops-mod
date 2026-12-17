"""Health bars when scripts write .health, using the game's real setter (0x175594)."""
import test_overlay as E
from test_overlay import *
def script_set(n,v):
    stop=0x7777770; want={0x236FC0,stop}
    for b in u.bp-want: u.cmd('z0,%x,4'%b)
    for b in want-u.bp: u.cmd('Z0,%x,4'%b)
    u.bp=want
    for k,x in ((1,0x30100000),(2,0x6AE2C8),(67,stop),(3,GE(n)),(4,0),(64,0x175594)): u.reg_write(k,x)
    while 1:
        x=u.cmd('c'); pc=u.reg_read(64); assert x.startswith(('T05','S05')),(x,hex(pc))
        if pc==stop: return
        u.reg_write(3,v); u.reg_write(64,u.reg_read(67))
H=lambda n:r(GE(n)+0x150); M=lambda n:r(GE(n)+0x154)
def engine_hit(n,d): w(GE(n)+0x150,H(n)-d)
def tick(ms=50): w(LV+0x34,r(LV+0x34)+ms); inp(0)
def bars():
    """entity -> bar share, only for the given enemies, in entity order"""
    hb=[c for c in go(0x22E20,0x22E24,{3:0}) if c[0]=='rect']
    return [round(b[1][2]/(a[1][2]-2),2) for a,b in zip(hb,hb[1:]) if abs(b[1][0]-a[1][0]-1)<.01 and abs(b[1][1]-a[1][1]-1)<.01 and abs(a[2][3]-.55)<.01]
def enemies():
    return [c[1] for c in hud_() if c[0]=='text' and c[1].startswith('Enemies')][0]
for n in range(10,18): u.mem_write(GE(n)+0xB4,b'\0')
w(LV+0x34,5000); tick(); chk('empty list',bars()==[] and enemies()=='Enemies 0')
# juggernaut: type script sets 3600, wave script 1000, then each hit is partly given back
ent(20,1,(600,0,0),0,0,True); script_set(20,3600); tick(); chk('juggernaut spawns full',bars()==[1.0])
script_set(20,1000); tick(); chk('wave script lowers it to 1000: still full',bars()==[1.0]); 
for _ in range(25): tick()
for _ in range(5): engine_hit(20,200); script_set(20,H(20)+100); tick()
print('   game values: health',H(20),'max',M(20)); chk('game max follows health (the old bug: would read 100%)',H(20)==M(20)==500)
chk('juggernaut bar shows 50%%: %s'%bars(),bars()==[.5])
for _ in range(8): engine_hit(20,90); script_set(20,H(20)+40); tick()
chk('then 10%%: %s'%bars(),bars()==[.1])
# helicopter: health set, then += 20000
ent(21,1,(1500,-300,400),0,0,True,True,60); script_set(21,1500); script_set(21,H(21)+20000); tick()
chk('helicopter spawns full: %s'%bars(),bars()==[.1,1.0])
for _ in range(25): tick()
engine_hit(21,750); tick(); chk('helicopter at 50%%: %s'%bars(),bars()==[.1,.5])
script_set(21,H(21)); tick(); chk('script re-writes health: still 50%',bars()==[.1,.5])
engine_hit(21,600); tick(); chk('helicopter at 10%%: %s'%bars(),bars()==[.1,.1]); chk('counter 2',enemies()=='Enemies 2')
engine_hit(21,400); tick(); chk('below the buffer = shot down: no bar, not counted',bars()==[.1] and enemies()=='Enemies 1')
for _ in range(5): tick()
chk('stays gone while it crashes',bars()==[.1])
# helicopter first seen between the two script writes
u.mem_write(GE(21)+0xB4,b'\0'); tick(); ent(21,1,(1500,-300,400),0,0,True,True,60); script_set(21,1500); tick(); script_set(21,21500); tick()
for _ in range(25): tick()
chk('entity number reused, buffer added a frame later: full',bars()==[.1,1.0]); engine_hit(21,375); tick(); chk('75%%: %s'%bars(),bars()==[.1,.75])
# regular enemy, and a list change in front of known ones
ent(10,1,(700,200,0),0,0,True); script_set(10,158); tick(); chk('new regular enemy earlier in the list keeps the others right',bars()==[1.0,.1,.75])
for _ in range(25): tick()
engine_hit(10,79); tick(); chk('regular enemy 50%%: %s'%bars(),bars()==[.5,.1,.75])
w(GE(20)+0x150,0); tick(); chk('juggernaut dead: removed, others unchanged',bars()==[.5,.75])
# restart of the level: the clock goes back, and the same numbers belong to new enemies
script_set(10,50); now=r(LV+0x34); w(LV+0x34,100); tick(); chk('restart: new enemies are full, not measured against the old ones',bars()[0]==1.0)
for _ in range(25): tick()
engine_hit(10,25); script_set(10,H(10)); tick(); chk('and lose health as usual: %s'%bars(),bars()[0]==.5); w(LV+0x34,now)
# a soldier gets the number of a helicopter
for n in (10,21): u.mem_write(GE(n)+0xB4,b'\0')
tick(); ent(21,1,(900,0,0),0,0,True,True,60); script_set(21,21500); tick(); ent(21,1,(900,0,0),0,0,True); script_set(21,100); tick()
chk('number of a helicopter reused by a soldier: shown',len(bars())==1 and enemies()=='Enemies 1')
# overfull list
for n in range(40,100): ent(n,1,(800+n,0,0),100,100,True)
w(LV+8,120); tick(); tick(); chk('60+ enemies: capped, the rest keeps working',enemies()=='Enemies 40' and 'God on' in texts(hud_()))
print('ALL PASS' if E.ok else 'SOME FAILED'); u.p.kill()

"""A hook must not change any register of the game, except where a feature wants that."""
import struct
import test_overlay as T
from test_overlay import u
ok=True
def chk(n,c):
    global ok; ok&=bool(c); print('PASS' if c else 'FAIL',n)
GPR=[i for i in range(32) if i not in (1,2,13)]; CR,LR,CTR,XER=66,67,68,69
NAME={CR:'cr',LR:'lr',CTR:'ctr',XER:'xer'}
def registers(): return {**{i:u.reg_read(i) for i in (*range(32),CR,LR,CTR,XER)},**{71+i:u.reg_read(71+i) for i in range(32)}}
def changed(start,stop,given):
    """runs from start to stop, returns the registers that changed"""
    for b in u.bp: u.cmd('z0,%x,4'%b)
    u.bp={stop}; u.cmd('Z0,%x,4'%stop)
    for i in GPR: u.reg_write(i,0x0101010101010101*i)
    for i in range(32): u.reg_write(71+i,struct.unpack('>Q',struct.pack('>d',i+.25))[0])
    for i,v in {1:0x30100000,2:0x6AE2C8,CR:0x12345678,LR:0x1234560,CTR:0x7654320,XER:0x20000000,**given}.items(): u.reg_write(i,v)
    before=registers(); u.reg_write(64,start); reply=u.cmd('c')
    assert u.reg_read(64)==stop,(reply,hex(u.reg_read(64)))
    after=registers(); return {NAME.get(i,'r%d'%i if i<32 else 'f%d'%(i-71)) for i in before if before[i]!=after[i]}
T.inp(); T.key(13); T.key(19); T.key(20); T.key(14)
def turn_off(up):
    for k,n in ((15,up),(21,1),(17,up)):
        for _ in range(n): T.key(k); T.key(k+1)
for up in (2,3,4): turn_off(up)                          # unlimited ammo, no recoil, rapid fire
E=0x10EEAD8
for name,start,stop,given,own in (
    ('on_damage, not ignored',0x13FC58,0x13FC5C,{31:E+50*0x270,22:5},{'r21'}),
    ('on_player_think',0x12FF14,0x12FF18,{31:E,25:T.CL,30:T.CMD},{'r3'}),
    ('on_script_loaded',0x239A40,0x239A44,{31:0x301A0000},{'r30'}),
    ('on_draw_above_hud',0x22EFC,0x22F00,{31:1},{'r3'}),
    ('on_button, not for the menu',0x7D8F4,0x7D8F8,{3:0,4:1},{'r1'}),
    ('on_take_ammo, setting off',0x2BADA4,0x2BADA8,{},{'r1'}),
    ('on_check_fire_perk, setting off',0x2B0C20,0x2B0C24,{},{'cr'}),
    ('on_fire_delay, setting off',0x2B0C40,0x2B0C44,{},{'cr'}),
    ('on_count_shot, setting off',0x2B746C,0x2B7470,{},{'cr'}),
    ('on_check_burst, setting off',0x2B0D2C,0x2B0D30,{},{'cr'}),
    ('on_recoil, setting off',0x2BEFFC,0x2BF000,{},{'r3'})):
    c=changed(start,stop,given); chk('%s: only the original instruction changes something: %s'%(name,sorted(c)),c==own)
print('ALL PASS' if ok else 'SOME FAILED'); u.p.kill()

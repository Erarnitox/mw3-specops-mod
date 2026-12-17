"""God mode, kill combo, script patches and the turret pool."""
import os,struct,sys
from emulator import Q,ROOT,game
d=game()
u=Q(d); R=lambda n:n; run=u.run; SP=0x30100000; UC_PPC_REG_LR=67
w=lambda a,v:u.mem_write(a,struct.pack('>I',v&0xffffffff)); r=lambda a:struct.unpack('>I',u.mem_read(a,4))[0]
ok=True
def chk(n,c):
    global ok; ok&=bool(c); print('PASS' if c else 'FAIL',n)
ENT=0x10EEAD8; CL=0x30000000
for i in range(4):
    w(ENT+i*0x270+0x10c,CL+i*0x10000); w(CL+i*0x10000+0x104,i); w(ENT+i*0x270+0x150,100)
# ---- damage filter
def dmg(ent,amount): 
    x=run(0x13FC58,{0x140698,0x13fc5c},{31:ent,22:amount}); return x['stop'],u.reg_read(R(3)),u.reg_read(R(1))
def god(i): return dmg(ENT+i*0x270,50)[0]==0x140698
# ---- button combo
CMD=0x30180000; LT=0x10E615C
def think(t,btn,i=0):
    w(LT,t); w(CMD+4,btn)
    x=run(0x12FF14,{0x12FF18},{31:ENT+i*0x270,25:CL+i*0x10000,30:CMD,29:0x1234,27:0x777},{0x2D94C8:None,0x13F9B0:None})
    assert x['stop']==0x12ff18 and u.reg_read(R(1))==SP and u.reg_read(R(29))==0x1234 and u.reg_read(R(30))==CMD and u.reg_read(R(27))==0x777
    return x['calls']
def s(a): return bytes(u.mem_read(a,80)).split(b'\0')[0]
C=0x2004; t=100000; ev=[]
def hold(ms,btn=C,i=0):
    global t; ev=[]
    for _ in range(0,ms,50):
        t+=50
        for a,g in think(t,btn,i): ev.append((a,g))
    return ev
chk('no buttons: nothing',hold(1000,0)==[]); chk('L3 only 5 s: nothing',hold(5000,0x2002)==[]); chk('R3 only 5 s: nothing',hold(5000,4)==[])
e=hold(350); chk('350 ms: nothing yet',e==[]); hold(50,0)
e=hold(1000); chk('hold 1 s: one message, god mode off',len(e)==1 and e[0][0]==0x2D94C8 and e[0][1][3]==0 and not god(0)); print('   ',s(e[0][1][4]))
hold(50,0); e=hold(1000); chk('again: god mode on',len(e)==1 and god(0)); print('   ',s(e[0][1][4])); hold(50,0)
w(ENT+0x13c,3); u.mem_write(CL+0xaf02,b'\1')
e=hold(6000); k=[g for a,g in e if a==0x13F9B0]
chk('hold 6 s: exactly one toggle and one kill',len(e)==2 and len(k)==1)
g=k[0]; chk('kill arguments',g[3]==ENT and g[4]==g[5]==g[6]==0 and g[8]==0x3fffffff and g[9]==g[10]==0)
fr=g[1]; chk('kill stack arguments zero',bytes(u.mem_read(fr+0x78,32))==bytes(32) and r(fr+0x70)==0)
chk('kill() preparation',r(ENT+0x13c)==0 and u.mem_read(CL+0xaf02,1)==b'\0' and u.mem_read(ENT+0x125,1)==b'\1')
chk('god mode on again afterwards',god(0)); hold(50,0)
hold(1000,C,1); chk('player 1 toggles only player 1',not god(1) and god(0))
t=10; hold(100,0,1); chk('level restart (clock back): god mode on',god(1))
# ---- damage
for i in range(4): chk(f'player {i} god mode on: damage ignored',dmg(ENT+i*0x270,50)==(0x140698,0,SP))
chk('script kill() still reaches the player',dmg(ENT,0x3fffffff)[0]==0x13fc5c and u.reg_read(R(21))==CL)
hold(1000,C,1); hold(50,0,1)
chk('player 1 god mode off: damage passes',dmg(ENT+0x270,50)[0]==0x13fc5c)
chk('player 0 unaffected by player 1 toggle',dmg(ENT,50)[0]==0x140698); hold(1000,C,1); hold(50,0,1)
T=ENT+100*0x270; w(T+0x11c,0x30008000); u.mem_write(T+0x86,b'\0\1')
chk('player-owned sentry: damage ignored',dmg(T,500)[0]==0x140698)
u.mem_write(T+0x86,b'\7\xff'); chk('unowned turret: damage passes',dmg(T,500)[0]==0x13fc5c)
u.mem_write(T+0x86,b'\0\x32'); chk('AI-owned turret: damage passes',dmg(T,500)[0]==0x13fc5c)
A=ENT+50*0x270; chk('ordinary entity (enemy): damage passes',dmg(A,500)[0]==0x13fc5c)
# ---- script patches
BC=0x30020000; SF=0x301A0000
for name,fn,cr in(('patch_survival__654',0x1fc8,None),('common_survival__654',0x1ff1,None),('patch_survival__651',None,0x2202),('common_survival__651',None,0x20ec),('patch_survival__638',None,None)):
    f=os.path.join(ROOT,'work','scripts',name+'.bc')
    if not os.path.exists(f): print('SKIP',name,'(needs work/scripts, see docs/how-it-works.md)'); continue
    b=open(f,'rb').read(); u.mem_write(BC,b); w(SF+0xc,len(b)); w(SF+0x14,BC)
    x=run(0x239A40,{0x239A44},{31:SF,29:0})
    a=bytes(u.mem_read(BC,len(b))); df=[i for i in range(len(b)) if a[i]!=b[i]]
    e=bytearray(b)
    if fn: e[fn+9]=0x1b; e[fn+0x2a]=40
    if cr: e[cr:cr+18]=bytes.fromhex('040a8c453039db1d8a4439db7b0000001b00')
    chk(f'{name}: {len(df)} bytes changed, as intended',x['stop']==0x239a44 and u.reg_read(R(30))==BC and a==bytes(e))
# ---- turret pool
RET=0x10100
def init(): u.reg_write(UC_PPC_REG_LR,RET); run(0x19F7EC,{RET},{}); return r(0x10e6148)
POOL=init(); u.mem_write(POOL,b'\1'*(56*256)); init()
chk('init clears 56 slots',all(u.mem_read(POOL+i*256,1)==b'\0' for i in range(56)))
def free(): u.reg_write(UC_PPC_REG_LR,RET); run(0x1A6274,{RET},{}); return u.reg_read(R(3))
def spawn():
    u.mem_write(0x30190000,bytes(0x270)); 
    x=run(0x1A62D8,{0x1A6370,0x20fac8},{3:0x30190000,4:0,5:0}); return x['stop'],u.reg_read(R(28))
good=True
for i in range(56):
    good&=free()==1 and spawn()==(0x1A6370,POOL+i*256); u.mem_write(POOL+i*256,b'\1')
chk('56 turrets get distinct slots',good); chk('slot 57 reported as unavailable',free()==0 and spawn()[0]==0x20fac8)
print('ALL PASS' if ok else 'SOME FAILED')
u.p.kill()
sys.exit(not ok)

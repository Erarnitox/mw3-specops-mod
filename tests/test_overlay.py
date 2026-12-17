"""A made-up match in emulated memory, plus the basic overlay, aimbot and menu checks."""
import struct,sys,math
from emulator import Q,game
d=game(); u=Q(d)
w=lambda a,v:u.mem_write(a,struct.pack('>I',v&0xffffffff)); r=lambda a:struct.unpack('>I',u.mem_read(a,4))[0]
wf=lambda a,*v:u.mem_write(a,struct.pack('>%df'%len(v),*v)); rf=lambda a,n=1:struct.unpack('>%df'%n,u.mem_read(a,4*n))
ok=True
def chk(n,c):
    global ok; ok&=bool(c); print('PASS' if c else 'FAIL',n)
W,H=1280,720
CG=0x6E4AB4; PS=CG+0x15AF0; RD=CG+0x208B0; CA=0x851FFC; CL=0x30010000; LV=0x10E6128;
GE=lambda i:0x10EEAD8+i*0x270; CE=lambda i:0x7560DC+i*0x188
w(0x874ED0,W); w(0x874ED4,H); w(0x874EFC,0x30001000)
FONT=0x30002000; w(0x1D9E000,FONT); w(FONT+4,20)
wf(0x91B1C8+0x20,W,H)            # full-screen placement; mode 0
w(0x91B3E4,0); pl=None
w(0x851CD8,6); w(LV,CL); w(LV+4,GE(0)); w(LV+8,40)
DV=0x30003000; w(0x830D2C,DV); u.mem_write(DV+8,b'\1')
SENT=lambda i:0x30020000+i*64
def ent(i,team,pos,hp,mx,vis,veh=False,h=36):
    u.mem_write(GE(i),bytes(0x270)); u.mem_write(GE(i),bytes([0xD if not veh else 0xB])); u.mem_write(GE(i)+0xB4,b'\1')
    w(GE(i)+0x84,i<<16); wf(GE(i)+0xB8,0,0,h,16,16,h); wf(GE(i)+0xEC,*pos); w(GE(i)+0x150,hp); w(GE(i)+0x154,mx); w(GE(i)+0x13C,0x80000 if vis else 0)
    if veh: w(GE(i)+0x118,0x30005000); w(GE(i)+0x78,team)
    else: w(SENT(i)+4,team); w(GE(i)+0x114,SENT(i))
    u.mem_write(CE(i)+0xC0,bytes([0xD if not veh else 0xB])); u.mem_write(CE(i)+0x144,struct.pack('>H',i)); wf(CE(i)+0x10,*pos)
ent(0,2,(0,0,0),100,100,False); w(GE(0)+0x10C,CL); u.mem_write(GE(0),b'\1')
ent(10,1,(600,120,0),70,100,True); ent(11,1,(900,-250,0),300,1000,False); ent(12,1,(1500,60,20),25,100,True)
ent(13,1,(-500,0,0),100,100,True)        # behind the player
ent(14,2,(700,0,0),100,100,True)         # friendly
ent(15,1,(800,50,0),0,100,True)          # dead
ent(16,1,(2500,-700,500),900,1000,False,True,60)   # vehicle
ent(17,1,(400,-200,0),100,100,True)
wf(RD+0x10,math.tan(math.radians(40)),math.tan(math.radians(40))*9/16); wf(RD+0x18,0,0,60); wf(RD+0x24,1,0,0,0,1,0,0,0,1)
w(PS+0x104,0); w(PS+0x160,82); w(PS+0x168,100); wf(PS+0x60,5.0,-30.0,0); wf(CA+0x58,-5.0,30.0)
NV=(*range(14,32),)
now=[1000]; calls=[]
def fr(i): return struct.unpack('>d',struct.pack('>Q',u.reg_read(71+i)))[0]
def cstr(a): return bytes(u.mem_read(a,96)).split(b'\0')[0].decode('latin1')
STUB={0x35B7F8:'rect',0x35CB0C:'quad',0x35C0C0:'text',0x349318:'width',0x212938:'dobj',0x2A688:'tag',0x1E339C:'ms'}
ORIG={0x21F18:'names',0x322E4:'elems',0x35D8A0:'fend',0x7B0A0:'finish'}
def go(start,stop,args):
    """run with register/stack integrity checks"""
    for b in (set(STUB)|set(ORIG)|{stop})-u.bp: u.cmd('Z0,%x,4'%b)
    u.bp|=set(STUB)|set(ORIG)|{stop}
    for b in u.bp-(set(STUB)|set(ORIG)|{stop}): u.cmd('z0,%x,4'%b); 
    u.bp=set(STUB)|set(ORIG)|{stop}
    keep={i:args.get(i,0x1111*i) for i in NV}
    for i in NV: u.reg_write(i,keep[i]); u.reg_write(71+i,struct.unpack('>Q',struct.pack('>d',i+.5))[0])
    u.reg_write(1,0x30100000); u.reg_write(2,0x6AE2C8); u.reg_write(67,0x7777770)
    for k,v in args.items(): u.reg_write(k,v)
    u.reg_write(64,start); out=[]
    while 1:
        x=u.cmd('c'); pc=u.reg_read(64)
        if not x.startswith(('T05','S05')): raise SystemExit('FAULT %s pc %x lr %x'%(x,pc,u.reg_read(67)))
        if pc==stop: break
        if u.reg_read(2)!=0x6AE2C8: chk('game TOC at %x'%pc,False)
        sp=u.reg_read(1); k=STUB.get(pc) or ORIG[pc]; g=[u.reg_read(i) for i in range(3,7)]; ret=0
        if k=='rect': out.append((k,[fr(i) for i in range(1,9)],rf(r(sp+0x74),4),r(sp+0x7c)))
        elif k=='quad': out.append((k,rf(g[0]&0xffffffff,8),rf(g[1]&0xffffffff,4),g[2]&0xffffffff))
        elif k=='text': out.append((k,cstr(g[0]),g[2],[fr(i) for i in range(1,6)],rf(r(sp+0x74),4),r(sp+0x7c)))
        elif k=='width': ret=len(cstr(g[0]))*9
        elif k=='dobj': ret=0x30006000+g[0]
        elif k=='tag':
            n=(g[0]-CE(0))//0x188; assert g[1]==0x30006000+n
            if n<16 or n==17: p=rf(CE(n)+0x10,3); wf(g[3],p[0]+2,p[1],p[2]+60); ret=1
        elif k=='ms': now[0]+=16; ret=now[0]
        else: out.append((k,g)); ret=0x1234
        if k in ORIG.values():
            for i in (0,5,6,7,8,9,10,11,12): u.reg_write(i,0xdead)
        u.reg_write(3,ret); u.reg_write(64,u.reg_read(67))
    good=all(u.reg_read(i)==keep[i] for i in NV) and all(fr(i)==i+.5 for i in NV) and u.reg_read(1)==0x30100000 and u.reg_read(2)==0x6AE2C8
    if not good:
        chk('registers preserved at %x'%start,False)
        print('   gpr',[(i,hex(u.reg_read(i))) for i in NV if u.reg_read(i)!=keep[i]],'fpr',[(i,fr(i)) for i in NV if fr(i)!=i+.5],'r1',hex(u.reg_read(1)),'r2',hex(u.reg_read(2)))
    return out
CMD=0x30180000
def esp_(): return go(0x22E20,0x22E24,{3:0})
def hud_(): return go(0x22EF8,0x22F00,{3:0,4:2,31:0})      # the game passes the player in r3 and keeps it in r31
def texts(calls): return [c[1] for c in calls if c[0]=='text']
def inp(b=0): w(CMD+4,b); return go(0x7D4D8,0x7D4DC,{3:0,4:CMD})
def key(i):
    for s_ in (0x7D8F8,0x7777770):
        pass
    o=None; stop=0x7D8F8
    u.cmd('Z0,%x,4'%0x7777770)
    u.reg_write(1,0x30100000); u.reg_write(2,0x6AE2C8); u.reg_write(67,0x7777770); u.reg_write(3,0); u.reg_write(4,i); u.reg_write(5,99); u.reg_write(64,0x7D8F4)
    u.cmd('Z0,%x,4'%stop)
    u.cmd('c'); pc=u.reg_read(64); sp=u.reg_read(1)
    if pc==stop: assert u.reg_read(4)==i and u.reg_read(5)==99 and u.reg_read(67)==0x7777770 and sp==0x30100000-0x90; return False
    assert pc==0x7777770 and sp==0x30100000,(hex(pc),hex(sp)); return True
if __name__=='__main__':
    x=inp(); chk('input: original called with its arguments',x[-1][0]=='finish' and x[-1][1][:2]==[0,CMD])
    chk('enemy list: living enemies only','Enemies 6' in texts(hud_()))
    chk('no aim button: view unchanged',rf(CA+0x58,2)==(-5.0,30.0))
    def settle(b,n=40):
        for _ in range(n): inp(b)
        p,y=rf(CA+0x58,2); return p+5.0,y-30.0
    def want(n,head=True):
        q=rf(CE(n)+0x10,3); dx,dy,dz=q[0]+2,q[1],q[2]+62-60; return -math.degrees(math.atan2(dz,math.hypot(dx,dy))),math.degrees(math.atan2(dy,dx))
    p,y=settle(0x800); t=want(12); print('   aim',p,y,'expected',t)
    chk('aiming: locks on the head of the visible enemy nearest the crosshair',abs(p-t[0])<.02 and abs(y-t[1])<.02)
    w(GE(12)+0x150,0); p,y=settle(0x800); t=want(10); chk('target dies: switches to the next',abs(p-t[0])<.02 and abs(y-t[1])<.02); w(GE(12)+0x150,25)
    wf(CA+0x58,-5.0,30.0); w(GE(10)+0x13C,0); w(GE(12)+0x13C,0); w(GE(17)+0x13C,0); p,y=settle(0x800)
    chk('no visible enemy in range: view unchanged',abs(p)<1e-4 and abs(y)<1e-4)
    for i in (10,12,17): w(GE(i)+0x13C,0x80000)
    wf(CA+0x58,float('nan'),30.0); inp(0x800); wf(CA+0x58,-5.0,30.0); chk('NaN view angle: no crash',True)
    inp()
    esp=go(0x22E20,0x22E24,{3:0}); chk('ESP: original name drawing still called',esp[-1]==('names',esp[-1][1]) and esp[-1][1][0]==0)
    chk('ESP: 5 snap lines (behind, friendly, dead skipped)',sum(c[0]=='quad' for c in esp)==5)
    TX,TY=rf(RD+0x10,2)
    def pj(p): x,y,z=p[0],p[1],p[2]-60; return W/2*(1-y/(TX*x)),H/2*(1-z/(TY*x))
    for n,q in zip((10,11,12,16,17),[c for c in esp if c[0]=='quad']):
        o=rf(CE(n)+0x10,3); foot=(o[0],o[1],o[2]+(0 if n!=16 else 0)); e=pj(foot); mid=((q[1][2]+q[1][4])/2,(q[1][3]+q[1][5])/2); st=((q[1][0]+q[1][6])/2,(q[1][1]+q[1][7])/2)
        chk('  line %d ends at the feet: got %.1f,%.1f expected %.1f,%.1f'%(n,*mid,*e),abs(mid[0]-e[0])<1 and abs(mid[1]-e[1])<1 and abs(st[0]-W/2)<1 and abs(st[1]-H*.96)<1)
    hb=[c for c in esp if c[0]=='rect']; bars=[(a[1][2]-2,b[1][2]) for a,b in zip(hb,hb[1:]) if abs(b[1][0]-a[1][0]-1)<.01 and abs(b[1][1]-a[1][1]-1)<.01 and abs(a[2][3]-.55)<.01]
    fr_=[round(b/a,2) for a,b in bars]; chk('health bars show the right share: %s'%fr_,fr_==[.7,.3,.25,.9,1.0])
    chk('distance labels: %s'%[c[1] for c in esp if c[0]=='text'],[c[1] for c in esp if c[0]=='text']==['%dm'%int(math.dist(rf(CE(n)+0x10,3),(0,0,60))*.0254+.5) for n in (10,11,12,16,17)])
    chk('materials passed correctly',all(c[-1]==0x30001000 for c in esp if c[0] in('rect','quad')))
    chk('d-pad without aim reaches the game',not key(15) and not key(16) and not key(19) and not key(20))
    inp(0x800); chk('aim button from the command also opens and closes the menu',key(19) and key(20) and key(15) and key(16) and key(17) and key(18) and key(19) and key(20) and not key(15) and not key(16)); inp(0)
    key(13); chk('L1 + d-pad left opens the menu and is swallowed',key(19) and key(20)); key(14)
    for _ in range(3): assert key(17) and key(18)
    chk('menu: d-pad down x3, right toggles "Distance"',key(21) and key(22) and texts(esp_())==[]); key(21); key(22)
    chk('fire button untouched while the menu is open',not key(1) and not key(2))
    for _ in range(4): key(15); key(16)
    chk('menu wraps to God mode and turns it off',key(21) and 'God off' in texts(hud_())); key(22)
    for _ in range(40): hud=hud_()
    chk('HUD: original called first, with r4=2',hud[0][0]=='elems' and hud[0][1][1]==2)
    key(21);key(22); chk('god mode back on','God on' in texts(hud_()))
    hud=hud_()
    fin=go(0x85748,0x8574C,{}); chk('watermark text drawn',any(c[0]=='text' and c[1]=='erarnitox.de' for c in fin) and fin[-1][0]=='fend')
    w(0x851CD8,0); chk('not in game: nothing but the watermark',len(esp_())==1 and len(hud_())==1 and len(go(0x85748,0x8574C,{}))>3)
    chk('not in game: aim idle',len(inp(0x800))==1); w(0x851CD8,6)
    key(13);key(19);key(20);key(14)
    chk('all coordinates finite and on a sane scale',all(abs(v)<4000 for c in esp+hud+fin if c[0] in('rect','quad') for v in c[1]))
    n=len(esp)+len(hud)+len(fin); print('draw calls',n)
    print('ALL PASS' if ok else 'SOME FAILED'); u.p.kill()

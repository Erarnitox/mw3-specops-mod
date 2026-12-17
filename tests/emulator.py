"""qemu-ppc64 user mode driven through its gdb stub, with a small memory / register API."""
import atexit,os,socket,struct,subprocess,tempfile,time
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def read(variable,default):
    path=os.environ.get(variable,os.path.join(ROOT,default))
    if not os.path.exists(path): raise SystemExit(path+' is missing: see "Build from source" in README.md')
    return open(path,'rb').read()
def game(): return read('PATCHED_ELF','build/patched.elf')
def clean_game(): return read('GAME_ELF','work/default.elf')
class Q:
    def __init__(s,d):
        s.tmp=tempfile.TemporaryDirectory(); D=s.tmp.name+'/'
        # test container: game image writable + scratch area
        segs=[(0x10000,d[:0x690000],0x690000),(0x6a0000,d[0x690000:0x690000+0x1f7d0],0x1F10000),(0x30000000,b'',0x200000)]
        off=0x10000; ph=b''; body=b''
        for va,b,m in segs:
            ph+=struct.pack('>IIQQQQQQ',1,7,off+len(body),va,va,len(b),m,0x10000); body+=b+bytes(-len(b)%0x10000)
        eh=b'\x7fELF\x02\x02\x01'+bytes(9)+struct.pack('>HHIQQQIHHHHHH',2,21,1,0x30000000,64,0,2,64,56,len(segs),64,0,0)
        open(D+'t.elf','wb').write((eh+ph).ljust(off,b'\0')+body); os.chmod(D+'t.elf',0o755)
        sk=D+'gdb.sock'
        if os.path.exists(sk): os.unlink(sk)
        s.p=subprocess.Popen(['qemu-ppc64','-cpu','970fx','-g',sk,D+'t.elf']); atexit.register(s.p.kill)
        for _ in range(100):
            try: s.s=socket.socket(socket.AF_UNIX); s.s.connect(sk); break
            except OSError: time.sleep(.05)
        s.buf=b''; s.bp=set(); s.cmd('?')
    def cmd(s,c):
        c=c.encode(); s.s.sendall(b'$'+c+b'#%02x'%(sum(c)&255))
        while 1:
            i=s.buf.find(b'$'); j=s.buf.find(b'#',i)
            if i>=0 and j>=0 and len(s.buf)>=j+3:
                r=s.buf[i+1:j]; s.buf=s.buf[j+3:]; s.s.sendall(b'+'); return r.decode()
            x=s.s.recv(65536)
            if not x: raise EOFError
            s.buf+=x
    def reg_read(s,n):
        r=s.cmd('p%x'%n)
        if len(r) not in (8,16): raise ValueError('register %d: reply %r'%(n,r))
        return int(r,16)
    def reg_write(s,n,v): assert s.cmd('P%x=%016x'%(n,v))=='OK',n
    def mem_read(s,a,n):
        o=b''
        while n: k=min(n,1000); r=s.cmd('m%x,%x'%(a,k)); o+=bytes.fromhex(r); a+=k; n-=k
        return o
    def mem_write(s,a,b):
        for i in range(0,len(b),1000): x=b[i:i+1000]; r=s.cmd('M%x,%x:%s'%(a+i,len(x),x.hex())); assert r=='OK',(hex(a),r)
    def run(s,start,stops,regs,stubs={}):
        for b in (stops|set(stubs))-s.bp: assert s.cmd('Z0,%x,4'%b)=='OK'
        for b in s.bp-(stops|set(stubs)): s.cmd('z0,%x,4'%b)
        s.bp=stops|set(stubs)
        res={'stop':None,'calls':[]}
        s.reg_write(1,0x30100000)
        for k,v in regs.items(): s.reg_write(k,v)
        s.reg_write(64,start)
        while 1:
            r=s.cmd('c'); pc=s.reg_read(64)
            if not r.startswith(('T05','S05')): raise SystemExit('FAULT %s pc %x lr %x'%(r,pc,s.reg_read(67)))
            if pc in stops: res['stop']=pc; return res
            res['calls'].append((pc,[s.reg_read(i) for i in range(11)])); s.reg_write(64,s.reg_read(67))

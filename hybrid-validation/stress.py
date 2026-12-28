import hashlib, os, re, shutil, struct, subprocess, tempfile, zlib
from pathlib import Path

def space():
    if shutil.disk_usage('.').free < 10*2**30:
        raise RuntimeError('disk reserve')

def fingerprint(folder):
    # Representatives and order can vary. Compare closed classes and each
    # pending class's page indices and losslessly compressed contents.
    closed, pending, crcs = [], {}, {}
    for line in (folder/'indexed-support.ledger').read_text().splitlines():
        a=line.split()
        if a[0]=='K': closed.append(line)
        if a[0]=='P':
            name=a[1]; pending[name]=[]; crcs[name]=int(a[5],16)
        if a[0]=='N': pending[name].append(a[2])
        if a[0]=='X': del pending[a[1]]
    out=[]
    for name,keys in pending.items():
        data=(folder/name).read_bytes()
        assert zlib.crc32(data[:-4])==crcs[name]==int.from_bytes(data[-4:],'little')
        assert data[:5]==b'SPBM1' and struct.unpack_from('<I',data,9)[0]==len(keys)
        pos=13
        for key in keys:
            pos+=4+struct.unpack_from('<I',data,pos)[0]
            start=pos
            pages=struct.unpack_from('<Q',data,pos+16)[0]; pos+=24
            for _ in range(pages):
                pos+=12+struct.unpack_from('<I',data,pos+8)[0]
            out.append((key,hashlib.sha256(data[start:pos]).hexdigest()))
        assert pos==len(data)-4
    assert closed and out
    return hashlib.sha256(repr((sorted(closed),sorted(out))).encode()).hexdigest()

deck=Path('laptop-enumerator/deck.txt').read_text().strip()
exe='laptop-enumerator/bin/support-prefix'
def run(n,crash=None):
    space()
    with tempfile.TemporaryDirectory(dir='.') as tmp:
        d=Path(tmp)/'run'
        subprocess.run([exe,'init',deck,d],check=True,timeout=20)
        def go(nt,**env):
            return subprocess.run([exe,'run',deck,d,str(nt),'120'],text=True,
                capture_output=True,timeout=150,env=dict(os.environ,**env))
        if crash:
            hit=go(4,CRASH_AT=crash)
            assert hit.returncode==-9,(hit.returncode,hit.stderr)
        p=go(n)
        assert p.returncode==20 and 'BENCH ' in p.stdout,(p.stdout,p.stderr)
        digest=fingerprint(d)
        print(n,crash,digest,flush=True)
        return digest

target=run(1)
for n in (2,4,8,16): assert run(n)==target
for point in ('mid-segment','mid-ledger','after-segments','after-commit','after-delete'):
    assert run(2,point)==target
print('THREADS AND RECOVERY PASSED',flush=True)

import os, re, tempfile, subprocess
from pathlib import Path

def trial(tiny,point=None):
    with tempfile.TemporaryDirectory(dir='.') as tmp:
        folder=Path(tmp)/'state'
        def go(**extra):
            env=dict(os.environ,**extra)
            if tiny: env.update(SPBM_REACHED_GIB='0',SPBM_WAITING_GIB='0')
            return subprocess.run(['./endings-cache','0',folder],capture_output=True,text=True,timeout=90,env=env)
        if point:
            assert go(ENDGAME_CRASH=point).returncode==-9
            r=go(RESUME_ENDING='1')
        else: r=go()
        assert r.returncode==0 and 'wins=1' in r.stdout,(r.stdout,r.stderr)
        packs,unpacks=map(int,re.search(r'packs (\d+) .*unpacks (\d+)',r.stdout).groups())
        print(tiny,point,packs,unpacks,flush=True)
        if tiny and not point: assert packs>0 and unpacks>0
        return (folder/'indexed-support.ledger').read_bytes()

expected=trial(False)
assert trial(True)==expected
for point in ('mid-segment','mid-ledger','after-segments','after-commit','after-delete'):
    assert trial(True,point)==expected
print('COMPRESSION AND RESTART PASSED')

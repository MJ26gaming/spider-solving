"""Paired prefix timing with an identical stopping rank and one thread."""
from pathlib import Path
import statistics, subprocess, tempfile, time, re
deck = Path('deck.txt').read_text().strip()
times = {'plain': [], 'support': []}

def call(engine, cmd, folder, cards=deck, expected=0, seconds=30):
    p = subprocess.run(['bin/'+engine+'-prefix',cmd,cards,str(folder),'1',str(seconds)],
                       timeout=60, text=True, capture_output=True)
    if p.returncode != expected:
        raise RuntimeError((p.returncode,p.stdout,p.stderr))
    return p.stdout

with tempfile.TemporaryDirectory(dir='bin') as root:
    for i in range(3):
        for engine in list(times)[::1 if i%2==0 else -1]:
            folder = Path(root)/(engine+str(i))
            call(engine,'init',folder)
            start = time.monotonic()
            log = call(engine,'run',folder,expected=20)
            times[engine].append(time.monotonic()-start)
            summary = next(s for s in log.splitlines() if s.startswith('BENCH '))
            assert 'rank 102495 ' in summary
            print(engine,summary)
            if engine=='support':
                tests, rejected, limited = map(int,re.search(
                    r'tests=(\d+) rejected=(\d+) limited=(\d+)',log).groups())
                assert rejected and limited and rejected+limited<=tests
                print(tests,rejected,limited)
    for engine,t in times.items():
        print(engine,'median seconds',round(statistics.median(t),4))
    call("plain","run",Path(root)/"support0",expected=9)
    call("support","run",Path(root)/"plain0",expected=9)
    folder=Path(root)/'recovery'
    call('support','init',folder)
    log=call('support','run',folder,expected=20,seconds=0.02)
    assert 'PAUSED' in log
    ledger=folder/'indexed-support.ledger'
    original=ledger.read_bytes()
    call('support','run',folder,deck[2:]+deck[:2],expected=9)
    assert ledger.read_bytes()==original
    with ledger.open('ab') as f:
        f.write(b'K interrupted')
    assert 'BENCH ' in call('support','run',folder,expected=20)
    assert ledger.read_bytes()==(Path(root)/'support0'/ledger.name).read_bytes()
    print('deck guard and torn ledger resume passed')

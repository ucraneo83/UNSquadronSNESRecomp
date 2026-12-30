"""Stops when an APK holds a piece of the ROM, a forbidden file or a name from this machine: check_apk.py APK [ROM]"""
import os, sys, zipfile, zlib

def chunks(rom):
    def steps(v): return len({(b - a) % 65536 for a, b in zip(v, v[1:])}) == 1
    def counting(c):   # evenly rising bytes or words are in any program
        return steps(c) or any(steps([int.from_bytes(c[i:i + 2], e) for i in range(o, 31, 2)]) for o in (0, 1) for e in ('little', 'big'))
    return {c for c in (rom[i:i + 32] for i in range(0, len(rom) - 31, 32)) if len(set(c)) > 12 and not counting(c)}

apk = sys.argv[1]
find = chunks(open(sys.argv[2], 'rb').read()) if len(sys.argv) > 2 else set()
user = os.environ.get('USER', '').encode()
with zipfile.ZipFile(apk) as z:
    assert z.testzip() is None
    for n in z.namelist():
        d = z.read(n)
        assert not n.lower().endswith(('.sfc', '.smc', '.srm', '.sav', '.cfg', '.ini')), n
        assert not user or user not in d.lower(), 'name of the user in ' + n
        if find:
            assert not any(d[i:i + 32] in find for i in range(len(d) - 31)), 'piece of the ROM in ' + n
    print(len(z.namelist()), 'files checked,', len(find), 'ROM pieces looked for: none found' if find else 'no ROM given: contents not compared')
print(os.path.basename(apk), os.path.getsize(apk), '%08X' % zlib.crc32(open(apk, 'rb').read()))

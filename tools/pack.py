# Pack build-win and build-deck from ~/uns-win (clean clone): python3 tools/pack.py OUT_DIR
import re,sys,os,shutil,subprocess,zlib,tarfile,zipfile
H=os.path.expanduser('~'); S=H+'/uns-win'; T=H+'/uns-roms/pk'; O=os.path.abspath(sys.argv[1])  # output folder
shutil.rmtree(T,ignore_errors=True); os.makedirs(T); os.makedirs(O,exist_ok=True)
crc=lambda p:'%08X'%zlib.crc32(open(p,'rb').read())
def counting(c):  # evenly rising bytes or 16-bit words: found in any program
    w=[[(c[i+k]-c[i]+256)%256 for i in range(0,32-k)] for k in (1,)][0]
    e=lambda o,big:[int.from_bytes(c[i:i+2],'big' if big else 'little') for i in range(o,31,2)]
    return len(set(w))==1 or any(len({(y-x)%65536 for x,y in zip(v,v[1:])})==1 for v in (e(0,0),e(0,1),e(1,0),e(1,1)))
rom=open(H+'/uns-roms/U.N. Squadron (USA).sfc','rb').read()
chunks={rom[i:i+32] for i in range(0,len(rom)-31,32) if len(set(rom[i:i+32]))>12 and not counting(rom[i:i+32])}
E='UNSquadronSNESRecomp'; progs={}
for plat,b,x in (('Windows','build-win',E+'.exe'),('SteamDeck','build-deck',E)):
    d=f'{T}/UNSquadron-{plat}'; os.makedirs(d+'/licenses'); 
    for y in ('assets','mods'): shutil.copytree(f'{S}/{b}/{y}',f'{d}/{y}')
    shutil.copy(f'{S}/{b}/{x}',d); q=f'{d}/{x}'
    if plat=='SteamDeck': subprocess.run(['strip',q],check=True); os.chmod(q,0o755)
    if plat=='SteamDeck':   # SteamOS must be able to start it
        t=subprocess.run(['objdump','-T',q],check=True,capture_output=True,text=True).stdout
        new=max(tuple(map(int,v.split('.'))) for v in re.findall(r'GLIBC_([0-9.]+)',t)); print('newest glibc asked for:','.'.join(map(str,new))); assert new<=(2,35),new
    for a,t in (('LICENSE','LICENSE.txt'),('snesrecomp/LICENSE','LICENSE-snesrecomp.txt'),('recomp-ui/LICENSE','LICENSE-recomp-ui.txt'),('snesrecomp/THIRD_PARTY_ATTRIBUTION.md','THIRD_PARTY_ATTRIBUTION.txt')): shutil.copy(f'{S}/{a}',f'{d}/licenses/{t}')
    shutil.copy(H+'/uns-roms/sdl3-src/LICENSE.txt',f'{d}/licenses/LICENSE-SDL3.txt'); progs[plat]=crc(q)
readme=f'''U.N. SQUADRON - PC AND STEAM DECK PORT
======================================

Builds (CRC32 of the program)
  Build 7, 2026-12-30: Windows {progs['Windows']}, Steam Deck {progs['SteamDeck']}
    New: Select + Start held for a second also opens the settings, for
    controllers without a stick to click; L2 and R2 can be chosen as buttons;
    a second controller also plays; the stick dead zone in the menu keeps
    working after a restart. (Build 6 was for Android only.)
  Build 5, 2026-12-29: Windows 7CC06AF0, Steam Deck 5CDEB5E9
    New: God mode for quick test runs, off by default.
  Build 4, 2026-12-29: Windows 91378569, Steam Deck 0095C5E5
    New: reduced flashing also works against repeated flicker.
  Build 3, 2026-12-29: Windows 9C1BDF7E, Steam Deck C061356D
    New: a settings menu in the game (Select + L3); an option for reduced
    flashing, off by default; colours of the title screen.
  Build 2, 2026-12-29: first Steam Deck version, no code made from the game.
  Build 1, 2026-12-29: Windows only.

WHAT YOU NEED
  Your own ROM: U.N. Squadron (USA).sfc, 1 MB, CRC32 231F0F67.
  Any other version is refused.

STEAM DECK
  1. In Desktop Mode, unpack UNSquadron-SteamDeck.tar.gz into your home folder.
  2. Put the ROM in the same folder.
  3. Start UNSquadronSNESRecomp once and choose the ROM in the start window.
  4. In Steam: Games > Add a Non-Steam Game > Browse, and choose the program.
     Do not turn on Proton: this is a Linux program.
  5. Play it from Gaming Mode.

WINDOWS
  Unpack the zip, start UNSquadronSNESRecomp.exe and choose the ROM. Windows may
  warn about an unknown program.

CONTROLS
  Settings menu: Select + L3, Select + Start held for a second, Esc or Insert.
  The game pauses behind it.
  Save states: Select + R. Rewind: Select + R3. Buttons and keys can be
  changed in the menu under CONTROLS. If you picked one controller in the start
  window, only that one plays.
  Controller: same places as on the Super Nintendo.
  Keyboard: arrows, Z = B, X = A, A = Y, S = X, C = L, V = R, Enter = Start,
  right Shift = Select. Tab fast forward, Alt+Enter full screen.

GOD MODE (FOR TESTING)
  Settings menu > GAME OPTIONS. Off by default. Nothing can hit the plane, so
  no life is lost; weapons, money and power-ups work as usual.

REDUCED FLASHING
  Settings menu > ACCESSIBILITY, or the Mods page of the start window. Off by
  default. It softens sudden flashes of the whole screen; during one, the
  picture can trail for a few frames. It lowers the risk but is no guarantee
  for people with photosensitive epilepsy. Small flashes stay.

CHECKED (by script, on Ubuntu and Windows, not on a Steam Deck)
  The whole game from power-on to the credits (on Ubuntu; missions 5 to 9 with
  God mode on). The nine missions up to the last boss give the same picture as
  the Mesen emulator at all 1376 points compared. Save states (on Ubuntu): the
  game goes on exactly as without them. Windows holds 60
  pictures a second in the normal graphics mode. The settings menu, by script:
  open, change, close, and the choice is kept for the next start. Controllers
  (on Ubuntu, with a pretend one): all buttons, changing them, dead zone,
  unplugging, two at once. The other two pilots in the first mission. Rewind.
  Sleep and wake (on Ubuntu): the game goes on, with sound.

NOT CHECKED YET
  A real Steam Deck, the start window, a real controller, the sound by ear.

CREDITS AND LICENCE
  Built on snesrecomp and recomp-ui by their authors; SDL3 by its authors. The
  settings menu and the library fix for the Steam Deck come from the Quintet
  Enhanced Recomp project; the menu grew out of Soul Blazer's by NineKain
  (PolyForm Noncommercial 1.0.0).
  See the "licenses" folder.
  What this project adds was built with Claude, from Anthropic, under the
  maintainer's supervision. Licence: PolyForm Noncommercial 1.0.0.
  U.N. Squadron belongs to its rights holders. No claim is made over the game.
'''
open(O+'/UNSquadron-README.txt','w',newline='').write(readme.replace('\n','\r\n'))
shutil.copy(os.path.dirname(os.path.abspath(__file__))+'/../docs/TESTING.md',O+'/UNSquadron-TESTING.md')
for plat in progs:
    d=f'{T}/UNSquadron-{plat}'; shutil.copy(O+'/UNSquadron-README.txt',d+'/README.txt')
    for r,_,fs in os.walk(d):
        for f in fs:
            p=os.path.join(r,f); D=open(p,'rb').read()
            assert not f.lower().endswith(('.sfc','.smc','.srm','.cfg')),p
            assert os.environ['USER'].lower().encode() not in D.lower(),p
            hit=[c for c in chunks if c in D] if len(D)<1<<20 else [D[i:i+32] for i in range(len(D)-31) if D[i:i+32] in chunks]
            assert not hit,(p,len(hit),hit[0].hex())
os.chdir(T)
a=O+'/UNSquadron-SteamDeck.tar.gz'
def own(t): t.uid=t.gid=0; t.uname=t.gname=''; return t
with tarfile.open(a,'w:gz') as t: t.add('UNSquadron-SteamDeck',filter=own)
b=O+'/UNSquadron-Windows.zip'; os.path.exists(b) and os.remove(b); subprocess.run(['zip','-qr',b,'UNSquadron-Windows'],check=True)
with tarfile.open(a) as t:
    m=t.getmember('UNSquadron-SteamDeck/'+E); assert m.mode&0o111 and '%08X'%zlib.crc32(t.extractfile(m).read())==progs['SteamDeck']
with zipfile.ZipFile(b) as z: assert z.testzip() is None and '%08X'%zlib.crc32(z.read('UNSquadron-Windows/'+E+'.exe'))==progs['Windows']
print('package checks passed; ROM chunks tested:',len(chunks))
for f in sorted(os.listdir(O)): print(f,os.path.getsize(O+'/'+f),crc(O+'/'+f))

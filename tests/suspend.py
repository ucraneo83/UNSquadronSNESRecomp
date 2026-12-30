"""Sleep and wake, as a Steam Deck does to a running game: the Linux program plays at its real speed, is stopped with SIGSTOP and
goes on with SIGCONT. It must go on at its usual pace, without running fast to catch up, and with sound.
python3 tests/suspend.py EXE_FOLDER ROM STATE [seconds asleep]   (method: Quintet Enhanced Recomp, tests/suspend.py)"""
import os,sys,time,signal,subprocess,shutil,tempfile
import numpy as np
exe,rom,state=map(os.path.abspath,sys.argv[1:4]); NAP=float(sys.argv[4]) if len(sys.argv)>4 else 20; RUN=30
D=tempfile.mkdtemp(prefix='uns_nap_',dir=os.path.dirname(state)); os.makedirs(D+'/d'); open(D+'/t.ini','w').write('[Graphics]\nOutputMethod = SDL-Software\n'); open(D+'/menu.ini','w').write('godmode=1\n')
e=dict(os.environ,SDL_VIDEO_DRIVER='dummy',SDL_AUDIO_DRIVER='disk',SDL_AUDIO_DISK_OUTPUT_FILE=D+'/s.raw')
p=subprocess.Popen([exe+'/UNSquadronSNESRecomp','--no-launcher','--data-dir',D+'/d','--config',D+'/t.ini','--rom',rom,'--load-state',state],env=e,stdout=open(D+'/log','w'),stderr=subprocess.STDOUT)
size=lambda f:os.path.getsize(D+'/'+f) if os.path.exists(D+'/'+f) else 0
def cpu():
    q=open(f'/proc/{p.pid}/stat').read().rsplit(')',1)[1].split(); return (int(q[11])+int(q[12]))/os.sysconf('SC_CLK_TCK')
S=[]; t0=time.time(); a=b=None
def watch(sec):
    t=time.time()
    while time.time()-t<sec and p.poll() is None: S.append((time.time()-t0,size('s.raw'),cpu())); time.sleep(.25)
watch(RUN); p.send_signal(signal.SIGSTOP); a=time.time()-t0; time.sleep(NAP); p.send_signal(signal.SIGCONT); b=time.time()-t0; watch(RUN); alive=p.poll() is None
if alive: p.send_signal(signal.SIGTERM)
try: p.wait(20)
except subprocess.TimeoutExpired: p.kill(); p.wait()
def rate(k,x,y): q=[s for s in S if x<=s[0]<=y]; return (q[-1][k]-q[0][k])/(q[-1][0]-q[0][0])
s=np.fromfile(D+'/s.raw',np.int16)
def loud(x,y): q=[z for z in S if x<=z[0]<=y]; w=s[q[0][1]//2:q[-1][1]//2].astype(np.int32); w=w[:len(w)//8192*8192].reshape(-1,8192); return len(w),int((abs(w).mean(1)<5).sum()),sum(bool((m==n).all()) and abs(m).max()>50 for m,n in zip(w,w[1:]))
print('still running after waking',alive); print('sound bytes a second: before %.0f, first 5 s after waking %.0f, later %.0f'%(rate(1,5,a),rate(1,b,b+5),rate(1,b+5,b+RUN)))
print('processor use (catching up would show as more): before %.2f, first 5 s after waking %.2f, later %.2f'%(rate(2,5,a),rate(2,b,b+5),rate(2,b+5,b+RUN))); print('sound blocks, silent, repeated: before',loud(5,a),'after',loud(b,b+RUN)); shutil.rmtree(D)

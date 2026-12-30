"""Send one local step to a running UE Trial. No desktop input or network."""
from pathlib import Path
import sys,time
home=Path(__file__).resolve().parents[1]/'Reference/Saved/BayQA'
if len(sys.argv) not in (2,3):sys.exit("Usage: Steer.py ENTER|P|R|WASD|NONE|QUIT [frames]")
key=sys.argv[1].upper()
buttons={'ENTER':16,'P':32,'R':64,'NONE':0,'QUIT':0}
if key in buttons:mask=buttons[key]
elif key and set(key)<=set('WSAD'):mask=sum(1<<'WSAD'.index(i) for i in set(key))
else:sys.exit('Unknown key')
frames=int(sys.argv[2]) if len(sys.argv)>2 else 1
if not 1<=frames<=1200:sys.exit('Use 1 to 1200 frames')
if key=='QUIT':frames=0
folder=max(home.glob('Trial-????????????????????????????????'),key=lambda x:x.stat().st_ctime,default=None)
if not folder:sys.exit('Start Run.ps1 Trial first')
steps=sorted(folder.glob('Step*.png'))
if not steps:sys.exit('Waiting for initial Step000.png')
idx=len(steps)
if steps[-1].name!='Step%03d.png'%(idx-1):sys.exit('Frame sequence is incomplete')
target=folder/('Step%03d.txt'%idx)
request=target.with_suffix('.new')
if target.exists():sys.exit('Another step is pending')
with request.open('x',encoding='ascii') as f:f.write('%d %d'%(mask,frames))
request.rename(target)
print('REQUEST',idx,key,mask,frames,flush=True)
if key=='QUIT':sys.exit()
frame=target.with_suffix('.png')
for _ in range(600):
    if frame.exists() and frame.stat().st_size>1000:
        with frame.open('rb') as f:
            f.seek(-8,2)
            if f.read(4)==b'IEND':
                print('VIEW',frame.relative_to(home))
                sys.exit()
    time.sleep(.1)
sys.exit('No completed image in 60 seconds. Check Trial.log')

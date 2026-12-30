import os,subprocess as sp,sys,time,json,statistics
from pathlib import Path
tag=sys.argv[1]
root=Path.cwd()
env=os.environ.copy()
if 'PRIVATE' in env:
 d=Path(env['PRIVATE']).resolve()
 env.update(__EGL_VENDOR_LIBRARY_FILENAMES=str(d/'share/glvnd/egl_vendor.d/50_mesa.json'), GBM_BACKENDS_PATH=str(d/'lib/gbm'),LIBVA_DRIVERS_PATH=str(d/'lib/dri'))
args=[env.get('EXE','/usr/lib/chromium/chromium'),'--user-data-dir='+str(root/('profile-'+tag)),'--no-first-run','--no-default-browser-check','--disable-background-networking','--ozone-platform=wayland','--app='+(root/'counter.html').as_uri(),*sys.argv[2:]]
p=sp.Popen(args,stdout=sp.DEVNULL,stderr=open(tag+'.log','w'),env=env)
def window():
 return next((w for w in json.loads(sp.check_output(['hyprctl','clients','-j'])) if w['pid']==p.pid and 'Radeon timing test' in w['title']),None)
def capture(x,y,w,h):
 return sp.check_output(['grim','-t','ppm','-g',f'{x},{y} {w}x{h}','-']).split(b'\n',3)[3]
def read(b):
 v=b[1::3][12::24][:16]
 if len(v)<16 or any(abs(x-88)>14 and abs(x-178)>14 for x in v):return None
 if not(v[0]>140 and v[15]>140 and v[1]<106 and v[14]<106):return None
 return sum((x>135)<<i for i,x in enumerate(v[2:14]))
try:
 for j in range(55):
  time.sleep(.2);w=window()
  if w:break
 if not w:raise SystemExit('No test window')
 time.sleep(.8);w=window();print(tag,w['title'],w['at'],w['size'],flush=True)
 x,y=w['at'];a,h=w['size']
 if a<420 or h<290:raise SystemExit("Window too small")
 for proc in Path('/proc').glob('[0-9]*'):
  try:
   cmd=(proc/'cmdline').read_bytes()
   if b'--type=gpu-process' in cmd and str(root/('profile-'+tag)).encode() in cmd:
    maps=(proc/'maps').read_text()
    print('libraries:',sorted(set(l.split()[-1] for l in maps.splitlines() if 'libgallium' in l or 'libEGL_mesa' in l)),flush=True)
  except OSError:pass
 cx=x+(a-384)//2
 for _ in range(10):
  b=capture(cx,y+42,384,180)
  ys=[i for i in range(180) if read(b[i*1152:(i+1)*1152])!=None]
  if len(ys)>8:break
 if not ys:raise SystemExit('No valid counter found')
 cy=y+42+int(statistics.median(ys))
 data=[];t=time.monotonic();nt=t
 while time.monotonic()-t<float(os.getenv('DURATION','12')):
  if time.monotonic()>=nt:
   w=window()
   if not w or w['at']!=[x,y] or w['size']!=[a,h]:raise SystemExit('Window changed')
   nt=time.monotonic()+1
  v=read(capture(cx,cy,384,1))
  data.append([round(time.monotonic()-t,4),v])
 Path(tag+'.json').write_text(json.dumps(data))
 ok=[v for _,v in data if v!=None]
 print(tag,len(data),'samples',len(data)-len(ok),'invalid',sum(b<a for a,b in zip(ok,ok[1:])),'backward',len(set(ok)),'distinct',ok[:20],flush=True)
finally:
 if p.poll()==None:p.terminate()
 try:p.wait(timeout=5)
 except sp.TimeoutExpired:print('Waiting for browser to exit')

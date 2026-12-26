#!/usr/bin/env python3
"""Build RAVE93 PCM bank from licensed Salamander Grand Piano v3 isolated notes."""
import argparse,subprocess,struct,hashlib
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser()
p.add_argument('samples',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
a.output.mkdir(parents=True,exist_ok=True)
sr=44100; roots=list(range(21,109,3))
names=['A0']+[f'{n}{o}' for o in range(1,8) for n in ['C','D#','F#','A']]+['C8']
assert len(roots)==len(names)==30
manifest=[]
for vel in (8,13,16):
 out=a.output/f'RAVE93_Piano_v{vel}.pcm';rng=np.random.default_rng(9300+vel)
 with out.open('wb') as f:
  f.write(struct.pack('<8sIII',b'R93PCM1\0',sr,vel,30))
  for root,name in zip(roots,names):
   src=a.samples/f'{name}v{vel}.flac'
   manifest.append(f'{hashlib.sha256(src.read_bytes()).hexdigest()}  {src.name}')
   raw=subprocess.run(['ffmpeg','-v','error','-i',str(src),'-t','6','-ar',str(sr),'-ac','2','-f','f32le','-'],check=True,capture_output=True).stdout
   x=np.frombuffer(raw,dtype='<f4').reshape(-1,2).copy()
   assert len(x)>1024 and np.isfinite(x).all()
   mag=np.max(abs(x),axis=1);hi=np.max(mag)
   onset=np.flatnonzero(mag>max(.00008,float(hi)*.012))
   assert len(onset)
   start=max(0,int(onset[0])-int(.003*sr))
   x=x[start:start+round(5.5*sr)].copy()
   # The compact bank retains a natural decay, with a short fade near its finite end.
   fade=min(round(.28*sr),len(x)//3);x[-fade:]*=np.linspace(1,0,fade,dtype=np.float32)[:,None]
   # 16-bit with deterministic TPDF dither. Preserve original relative layer dynamics.
   y=np.rint(x*32767+(rng.random(x.shape)-rng.random(x.shape))).clip(-32768,32767).astype('<i2')
   f.write(struct.pack('<II',root,len(x)));f.write(y.tobytes())
 print(out.name,out.stat().st_size)
(a.output/'SALAMANDER_SOURCE_SHA256.txt').write_text('\n'.join(manifest)+'\n')

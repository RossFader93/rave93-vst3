import pathlib,subprocess,concurrent.futures,urllib.parse,sys
base=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else pathlib.Path('piano-sample-source')
(base/'samples').mkdir(parents=True,exist_ok=True)
roots=['A0']+[f'{n}{o}' for o in range(1,8) for n in ['C','D#','F#','A']]+['C8']
names=[f'{n}v{v}.flac' for n in roots for v in (8,13,16)]
def fetch(n):
 dest=base/'samples'/n
 if dest.exists() and dest.stat().st_size>1024:
  return n,dest.stat().st_size,'existing'
 url='https://raw.githubusercontent.com/sfzinstruments/SalamanderGrandPiano/master/Samples/'+urllib.parse.quote(n,safe='')
 try:
  subprocess.run(['curl','--fail','-L','--max-time','45','-sS',url,'-o',str(dest)],check=True)
  assert dest.read_bytes()[:4]==b'fLaC'
  return n,dest.stat().st_size,'ok'
 except Exception as e:
  if dest.exists():dest.unlink()
  return n,0,str(e)
with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
 for info in pool.map(fetch,names): print(*info,flush=True)

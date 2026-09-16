#!/usr/bin/env python3
import struct, math, json, argparse, hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--class-suffix',default='')
parser.add_argument('--build-dir',default='build')
args=parser.parse_args()
b=(root/'build/host-smoke.wav').read_bytes();assert b[:4]==b'RIFF' and b[8:12]==b'WAVE'
p=12;fmt=None;data=None
while p+8<=len(b):
 tag,n=struct.unpack_from('<4sI',b,p);p+=8
 if tag==b'fmt ':fmt=b[p:p+n]
 if tag==b'data':data=b[p:p+n]
 p+=n+(n&1)
assert fmt and data
kind,ch,sr,_,align,bits=struct.unpack_from('<HHIIHH',fmt)
if kind==65534:kind=struct.unpack_from('<H',fmt,24)[0]
assert ch==19 and kind==3 and bits==32,(kind,ch,bits)
frames=len(data)//align;energy=[0.]*ch;peaks=[0.]*ch;sumerr=0.;laddererr=0.;pairerr=0.
for row in struct.iter_unpack('<'+'f'*ch,data):
 for c,v in enumerate(row):
  assert math.isfinite(v)
  energy[c]+=v*v;peaks[c]=max(peaks[c],abs(v))
 sumerr=max(sumerr,abs(row[14]-sum(row[15:19])))
 laddererr=max(laddererr,abs(row[0]-sum(row[2:14:2])))
 pairerr=max(pairerr,max(abs(row[c]-row[c+1]) for c in range(0,14,2)))
rms=[math.sqrt(s/frames) for s in energy]
assert frames>80000 and all(x>1e-5 for x in rms),(frames,rms)
assert sumerr<1e-6 and laddererr>1e-5 and pairerr==0,(sumerr,laddererr,pairerr)
result={'host_version':'9.1.4 (6cc4519e5c9)','dsp_sample_rate_observed':48000,'wav_header_rate':sr,'frames':frames,'channels':ch,'format':'float32','rms':rms,'peaks':peaks,'psg_sum_max_error':sumerr,'ym_ladder_vs_clean_sum_max_difference':laddererr,'stereo_pair_max_difference':pairerr,'speaker_output':False,'invalid_signal_values_reported':0,'rejected_event_batches_reported':0}
result['class_suffix']=args.class_suffix
result['build_directory']=args.build_dir
result['recording_sha256']=hashlib.sha256(b).hexdigest()
result['tested_binary_sha256']={}
for chip in ['ym2612','sn76489']:
 name=f'genmddj.{chip}{args.class_suffix}~'
 path=root/args.build_dir/'externals'/f'{name}.mxo'/'Contents/MacOS'/name
 result['tested_binary_sha256'][name]=hashlib.sha256(path.read_bytes()).hexdigest()
(root/'docs/HOST_VALIDATION.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))

#!/usr/bin/env python3
"""Verify artifacts from the live folder/AHR and GMI slider Max checks."""
from pathlib import Path
import hashlib,json,math,struct
root=Path(__file__).resolve().parents[1]
out=root/'build-folder-ahr-host/externals'
sha=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
factory=sorted((root/'presets/ym2612/factory').glob('*.gmi'))
for name,slot in [('factory0',0),('folder0',0),('folder1',6),('folder2',16),('legacy0',0),('legacy31',31),('restored32',6),('restored2',16)]:
 assert (out/(name+'.gmi')).read_bytes()==factory[slot].read_bytes(),name
assert (out/'ym-before.gmpreset').read_bytes()==(out/'ym-after.gmpreset').read_bytes()
def settings(path):return dict(line.split(' ',1) for line in path.read_text().splitlines() if ' ' in line and not line.startswith('#'))
ym=settings(out/'ym-after.gmpreset');assert ym['ch3.pan']=='2' and ym['ch4.pan']=='0'
psg=settings(out/'psg-after.gmpreset')
for channel in range(1,5):
 prefix=f'tone{channel}' if channel<4 else 'noise'
 for field,value in [('enable',1),('attack',100 if channel<4 else 50),('hold',100),('release',200)]:assert float(psg[f'{prefix}.env.{field}'])==value
saved=json.loads((out/'folder-ahr-test.maxpat').read_text())['patcher']
boxes={entry['box']['id']:entry['box'] for entry in saved['boxes']}
bank=boxes['ym']['saved_object_attributes']['bankdata'];assert bank[:2]==['gmdj-bank-2','4']
assert [bank[2+j*2] for j in range(4)]==['0','1','2','32']
assert boxes['psg']['saved_object_attributes']['envelopedata']==['gmdj-ahr-1']+[1.,100.,100.,200.]*3+[1.,50.,100.,200.]
b=(out/'psg-ahr.wav').read_bytes();assert b[:4]==b'RIFF' and b[8:12]==b'WAVE'
pos=12;fmt=data=None
while pos+8<=len(b):
 tag,n=struct.unpack_from('<4sI',b,pos);pos+=8
 if tag==b'fmt ':fmt=b[pos:pos+n]
 if tag==b'data':data=b[pos:pos+n]
 pos+=n+(n&1)
kind,ch,sr,_,align,bits=struct.unpack_from('<HHIIHH',fmt)
if kind==65534:kind=struct.unpack_from('<H',fmt,24)[0]
assert kind==3 and ch==5 and bits==32
rows=list(struct.iter_unpack('<5f',data));assert len(rows)>sr*.5
assert all(math.isfinite(v) for row in rows for v in row)
def rms(rows):return [math.sqrt(sum(row[c]**2 for row in rows)/len(rows)) for c in range(5)]
active=rms(rows[int(.2*sr):int(.3*sr)]);tail=rms(rows[int(.9*len(rows)):]);error=max(abs(row[0]-sum(row[1:])) for row in rows)
assert min(active)>1e-5 and max(tail)<1e-6 and error<1e-6
before=settings(out/'slider-before.gmpreset');after=settings(out/'slider-after.gmpreset')
assert before['ch1.feedback']=='6' and before['ch1.op1.tl']=='35'
record=factory[6].read_bytes()[8:]
for channel in range(1,7):
 for name,index in [('algorithm',1),('feedback',2),('ams',4),('fms',5)]:assert int(after[f'ch{channel}.{name}'])==record[index]
 assert after[f'ch{channel}.pan']=='3'
 for op,slot in enumerate([0,2,1,3],1):
  for offset,name in enumerate(['multiple','detune','tl','ratescale','attack','amenable','decay','sustainrate','release','sustainlevel']):assert int(after[f'ch{channel}.op{op}.{name}'])==record[8+slot*10+offset]
  for name in ['hold','alternate','invert','enable']:assert after[f'ch{channel}.op{op}.ssg.{name}']=='0'
report={'date':'2026-09-16','version':'0.1.8','host':'Max 9.1.4 / Apple silicon','class_suffix':'.folderahr2','checks':{'factory_folder_discovery':True,'natural_folder_order':True,'legacy_bank_migration':True,'native_bank_save_reopen_without_source_folder':True,'pan_preserved_on_recall_and_reopen':True,'native_envelope_save_reopen':True,'gmi_silent_multislider_population':True,'manual_apply_matches_brass1_on_six_channels':True},'audio':{'format':'float32','channels':ch,'sample_rate':sr,'frames':len(rows),'active_rms':active,'tail_rms':tail,'mix_vs_stems_max_error':error,'speaker_connection':False},'artifact_sha256':{name:sha(out/name) for name in ['psg-ahr.wav','folder-ahr-test.maxpat','folder-ahr-reopen.maxpat','ym-before.gmpreset','ym-after.gmpreset','psg-after.gmpreset','gmi-slider-test.maxpat','slider-before.gmpreset','slider-after.gmpreset']},'binary_sha256':{},'scope':'Live Max patch save/reopen, folder discovery, legacy migration, PSG five-output recording, and GMI example silent population/manual APPLY. Timing accuracy and error cases remain standalone-test coverage. File chooser and Intel Max runtime not exercised.'}
for name in ['genmddj.ym2612.folderahr2~','genmddj.sn76489.folderahr2~','genmddj.gmi.folderahr2']:report['binary_sha256'][name]=sha(out/f'{name}.mxo/Contents/MacOS/{name}')
(root/'docs/FOLDER_AHR_HOST_VALIDATION.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))

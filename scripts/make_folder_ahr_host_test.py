#!/usr/bin/env python3
"""Create a speaker-free Max test for folder banks, old bank migration, and PSG AHR."""
from pathlib import Path
import json,shutil
root=Path(__file__).resolve().parents[1]
out=root/'build-folder-ahr-host/externals';out.mkdir(parents=True,exist_ok=True)
folder=out/'test-bank';folder.mkdir(exist_ok=True)
factory=sorted((root/'presets/ym2612/factory').glob('*.gmi'))
for name,slot in [('1 piano.gmi',0),('2 brass.gmi',6),('10 bass.gmi',16)]:shutil.copy2(factory[slot],folder/name)
boxes=[];lines=[]
def box(id,text,x,y,w=900,cls='message',**extra):
 b={'id':id,'maxclass':cls,'text':text,'patching_rect':[x,y,w,30]};b.update(extra);boxes.append({'box':b})
def wire(src,dst,o=0,i=0):lines.append({'patchline':{'source':[src,o],'destination':[dst,i]}})
box('title','Folder bank / old bank migration / four-channel AHR — no speakers',25,20,980,'comment')
box('load','loadbang',25,65,90,'newobj')
box('ym','genmddj.ym2612.folderahr2~',25,230,950,'newobj')
box('ymsetup',f'exportpreset 0 {out}/factory0.gmi, readbank "{folder}", ch 3 pan left, ch 4 pan off, preset 0 1, storepreset 2 32, exportpreset 0 {out}/folder0.gmi, exportpreset 1 {out}/folder1.gmi, exportpreset 2 {out}/folder2.gmi, writepreset {out}/ym-before.gmpreset',25,110,950)
wire('load','ymsetup');wire('ymsetup','ym')
box('ymcheck',f'exportpreset 32 {out}/restored32.gmi, exportpreset 2 {out}/restored2.gmi, writepreset {out}/ym-after.gmpreset',25,175,950);wire('ymcheck','ym')
legacy=['gmdj-bank-1','32']
for j,p in enumerate(factory):legacy += [str(j+1),p.read_bytes()[8:].hex()+'00000000']
legacy += [factory[0].read_bytes()[8:].hex()+'00000000']*6
box('legacy','genmddj.ym2612.folderahr2~',25,345,950,'newobj',saved_object_attributes={'bankdata':legacy})
box('legacycheck',f'exportpreset 0 {out}/legacy0.gmi, exportpreset 31 {out}/legacy31.gmi',25,295,950);wire('load','legacycheck');wire('legacycheck','legacy')
box('psg','genmddj.sn76489.folderahr2~',25,520,950,'newobj')
box('psgsetup','ch 0 freq 440, ch 0 attenuation 4, ch 0 env.attack 100, ch 0 env.hold 100, ch 0 env.release 200, ch 0 env.enable 1, ch 4 env.attack 50, noise type white',25,400,950)
wire('load','psgsetup');wire('psgsetup','psg')
box('psgcheck',f'writepreset {out}/psg-after.gmpreset',25,455,950);wire('psgcheck','psg')
box('rec','sfrecord~ 5',25,610,950,'newobj')
for j in range(5):wire('psg','rec',j,j)
box('open',f'samptype float32, open {out}/psg-ahr.wav',25,565,950);wire('load','open');wire('open','rec')
for id,delay,text,dest,x in [('start',20,'1','rec',25),('trigger',120,'ch 0 trigger','psg',340),('stop',820,'0','rec',670)]:
 box(id+'delay',f'delay {delay}',x,670,180,'newobj');box(id,text,x,715,230);wire('load',id+'delay');wire(id+'delay',id);wire(id,dest)
box('note','Save after setup. Reopen the generated check copy to export embedded state without the source folder.',25,765,950,'comment')
patch={'patcher':{'fileversion':1,'appversion':{'major':9,'minor':1,'revision':4,'architecture':'arm64','modernui':1},'rect':[80,70,1020,830],'default_fontsize':12,'boxes':boxes,'lines':lines}}
(out/'folder-ahr-test.maxpat').write_text(json.dumps(patch,indent=2)+'\n')
print(out/'folder-ahr-test.maxpat')

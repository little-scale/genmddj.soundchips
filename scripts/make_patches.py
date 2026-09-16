#!/usr/bin/env python3
"""Generate editable help, examples and a recording-only Max host test."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
class Patch:
 def __init__(self,w=1000,h=730):
  self.p={'fileversion':1,'appversion':{'major':9,'minor':0,'revision':0,'architecture':'x64','modernui':1},'rect':[70,90,w,h],'default_fontsize':13,'default_fontname':'Arial','bgcolor':[.11,.12,.15,1],'boxes':[],'lines':[]}
 def box(self,id,text,x,y,w=150,h=24,cls='newobj',**kw):
  b={'id':id,'maxclass':cls,'patching_rect':[x,y,w,h]}
  if text is not None:b['text']=text
  if cls=='comment':b['textcolor']=[.85,.88,.93,1]
  if cls=='message':b.update(bgcolor=[.22,.27,.31,1],textcolor=[.91,.98,.87,1])
  b.update(kw);self.p['boxes'].append({'box':b});return id
 def wire(self,s,d,o=0,i=0):self.p['lines'].append({'patchline':{'source':[s,o],'destination':[d,i]}})
 def save(self,path):path.parent.mkdir(parents=True,exist_ok=True);path.write_text(json.dumps({'patcher':self.p},indent=2)+'\n')
 def title(self,title,sub):
  self.box('title',title,25,18,950,42,'comment',fontsize=27,fontface=1)
  self.box('subtitle',sub,25,65,940,38,'comment',fontsize=14)
for chip in ['ym2612','sn76489']:
 ym=chip=='ym2612';p=Patch();name=f'genmddj.{chip}~'
 p.title(name,'Six FM voices + 8-bit DAC · PIANO1 · PAL by default' if ym else 'Genesis PSG · three square waves + noise · PAL by default')
 p.box('steps','1  Choose a channel     2  Set frequency     3  Play / unmute     4  Enable audio below',25,110,940,28,'comment',fontface=1)
 messages=[('channel','ch 1'),('freq','freq 440.'),('on','trigger' if ym else 'attenuation 4'),('off','gate 0' if ym else 'attenuation 15'),('init','init'),('info','info')]
 for j,(id,text) in enumerate(messages):p.box(id,text,25+j*153,157,137,26,'message')
 p.box('chip',name,25,260,935,32,numinlets=3 if ym else 2,numoutlets=14 if ym else 5,outlettype=['signal']*(14 if ym else 5))
 for id,_ in messages:p.wire(id,'chip')
 extra=[('pal','region pal'),('ntsc','region ntsc'),('control','op 2 tl 40' if ym else 'noise type white'),('mode','mixmodel ym2612' if ym else 'noise clock tone3'),('direct','ch 2 freq 330.')]
 for j,(id,text) in enumerate(extra):p.box(id,text,25+j*187,206,175,26,'message');p.wire(id,'chip')
 labels=['Mix L','Mix R']+[f'Ch {c} {s}' for c in range(1,7) for s in ['L','R']] if ym else ['Mono mix','Tone 1','Tone 2','Tone 3','Noise']
 for j,label in enumerate(labels):
  x=25+j*(870/max(1,len(labels)-1));p.box('label'+str(j),label,x,305,70 if ym else 80,25,'comment',fontsize=10 if ym else 13)
  p.box('meter'+str(j),None,x,337,48,15,'meter~');p.wire('chip','meter'+str(j),j)
 p.box('outnote','Outputs: ladder-character stereo mix, then six clean stereo pairs. Channel 6 becomes DAC when enabled.' if ym else 'Outputs: mono mix, tone 1, tone 2, tone 3, noise. The mix is the sum of the four voice outputs.',25,372,940,45,'comment')
 p.box('gainlabel','Listening gain (starts at zero)',25,440,220,25,'comment')
 p.box('gain',None,260,440,90,25,'flonum',minimum=0.,maximum=1.)
 p.box('mulL','*~ 0.',25,482,110);p.wire('chip','mulL',0);p.wire('gain','mulL',0,1)
 p.box('mulR','*~ 0.',160,482,110);p.wire('chip','mulR',1 if ym else 0);p.wire('gain','mulR',0,1)
 p.box('dac',None,25,535,45,45,'ezdac~');p.wire('mulL','dac');p.wire('mulR','dac',0,1)
 p.box('audiohint','Set gain to 0.05, then click the speaker button. Pitch changes do not retrigger the envelope.' if ym else 'Set gain to 0.05, then click the speaker button. Attenuation: 0 = loudest, 15 = muted.',100,530,830,50,'comment')
 p.box('footer','Float/int/signal units are identical. ch N selects shared inputs; ch N parameter value addresses a voice directly.\nOptional @signals creates fixed parameter inlets. See docs/PARAMETERS.md and the examples folder.',25,615,930,75,'comment')
 p.save(root/'help'/f'{name}.maxhelp')
# Independent signal modulation, including the explicit Hz path.
p=Patch(1000,650);p.title('Independent channel modulation','Fixed @signals bindings bypass selected-channel routing. Audio starts muted.')
p.box('vib','cycle~ 5',25,120);p.box('depth','*~ 6.',25,165);p.box('base','+~ 440.',25,205);p.wire('vib','depth');p.wire('depth','base')
p.box('freq2','sig~ 330.',220,205);p.box('gate',None,420,120,24,24,'toggle');p.box('gatesig','sig~',420,205);p.wire('gate','gatesig')
p.box('chip','genmddj.ym2612~ @signals ch1.freq ch2.freq ch1.gate',25,270,920,32);p.wire('base','chip');p.wire('freq2','chip',0,1);p.wire('gatesig','chip',0,2)
p.box('play2','ch 2 gate 1',660,120,160,25,'message');p.box('stop2','ch 2 gate 0',660,165,160,25,'message');p.wire('play2','chip');p.wire('stop2','chip')
p.box('gain',None,200,355,80,25,'flonum',minimum=0.,maximum=1.);p.box('gainlabel','Gain (try 0.05)',25,355,160,25,'comment')
p.box('l','*~ 0.',25,410);p.box('r','*~ 0.',240,410);p.wire('chip','l');p.wire('chip','r',1);p.wire('gain','l',0,1);p.wire('gain','r',0,1)
p.box('dac',None,25,485,45,45,'ezdac~');p.wire('l','dac');p.wire('r','dac',0,1)
p.box('note','The 440 Hz request is quantized to the nearest PAL YM frequency. No implicit smoothing.\nEach channel keeps its own PIANO1 patch; both can play at once.',110,485,820,65,'comment');p.save(root/'examples/independent-modulation.maxpat')
# DAC audio, no implicit enable or seventh voice.
p=Patch(1000,590);p.title('Channel 6 as an 8-bit DAC','A normal bipolar Max signal feeds the YM DAC; channel 6 outputs carry the result.')
p.box('src','cycle~ 220.',25,135);p.box('enable','dac.enable 1',300,130,180,26,'message');p.box('disable','dac.enable 0',530,130,180,26,'message')
p.box('chip','genmddj.ym2612~',25,240,920,32);p.wire('src','chip',0,2);p.wire('enable','chip');p.wire('disable','chip')
p.box('l','*~ 0.',25,340);p.box('r','*~ 0.',250,340);p.wire('chip','l');p.wire('chip','r',1)
p.box('gain',None,500,340,90,25,'flonum',minimum=0.,maximum=1.);p.wire('gain','l',0,1);p.wire('gain','r',0,1)
p.box('dac',None,25,435,45,45,'ezdac~');p.wire('l','dac');p.wire('r','dac',0,1)
p.box('note','Click dac.enable 1, set gain to 0.05, then enable audio.\nInput −1…+1 becomes DAC bytes 0…255. DAC zero is byte 128. Outputs 13/14 are channel 6 L/R.',110,428,820,75,'comment');p.save(root/'examples/dac-input.maxpat')
# Host smoke test: deliberately no dac~/speaker connection.
p=Patch(1100,720);p.title('GENMDDJ Max host verification','Records all 19 audio outputs to disk. No speaker output. Enable DSP, then click RUN.')
p.box('run',None,25,118,28,28,'button');p.box('label','RUN (2 seconds)',70,119,280,28,'comment')
p.box('ym','genmddj.ym2612~ @signals ch1.freq ch1.gate',25,320,1040,32)
p.box('sig','sig~ 440.',25,245);p.box('gate','sig~ 1.',240,245);p.wire('sig','ym');p.wire('gate','ym',0,1)
p.box('psg','genmddj.sn76489~ @signals tone1.freq',25,400,1040,32);p.box('psgf','sig~ 330.',500,245);p.wire('psgf','psg')
p.box('psgon','tone 1 attenuation 4, tone 2 attenuation 8, tone 3 attenuation 12, noise attenuation 10',25,190,1040,25,'message');p.wire('run','psgon');p.wire('psgon','psg')
p.box('ymon','ch 1 trigger, ch 2 trigger, ch 3 trigger, ch 4 trigger, ch 5 trigger, ch 6 trigger',25,155,1040,25,'message');p.wire('run','ymon');p.wire('ymon','ym')
p.box('rec','sfrecord~ 19',25,505,1040,25)
for j in range(14):p.wire('ym','rec',j,j)
for j in range(5):p.wire('psg','rec',j,14+j)
p.box('open','samptype float32, open '+str(root/'build/host-smoke.wav'),25,450,1040,25,'message');p.wire('run','open');p.wire('open','rec')
p.box('delay','delay 100',25,555);p.box('start','1',200,555,40,25,'message');p.wire('run','delay');p.wire('delay','start');p.wire('start','rec')
p.box('stopdelay','delay 2100',310,555);p.box('stop','0',490,555,40,25,'message');p.wire('run','stopdelay');p.wire('stopdelay','stop');p.wire('stop','rec')
p.box('switch','adstatus switch',750,605,150);p.box('on','1',700,565,40,25,'message');p.box('off','0',920,565,40,25,'message');p.wire('on','switch');p.wire('off','switch')
p.box('info','info',550,615,70,25,'message');p.wire('stopdelay','info');p.wire('info','ym');p.wire('info','psg')
p.box('sr','adstatus sr',25,615,130);p.box('print','print genmddj-host-samplerate',200,655,280);p.wire('run','sr');p.wire('sr','print',1)
p.save(root/'build/externals/host-smoke.maxpat')
# Global attributes: all controls are native attrui objects connected to the chip.
p=Patch(1100,730);p.title('Global attributes','Native Max attributes · edits work with DSP off · each object stores its own settings')
p.box('ymtitle','YM2612',25,112,520,25,'comment',fontface=1)
p.box('psgtitle','Genesis PSG',615,112,430,25,'comment',fontface=1)
ymattrs=['region','mixmodel','channel','ch3.mode','lfo.enable','lfo.rate','timerA.value','timerB.value','timerA.run','timerB.run','timerA.flag','timerB.flag','dac.enable','dac.byte']
for j,name in enumerate(ymattrs):
 id='ymattr'+str(j);p.box(id,None,25+(j%2)*285,150+(j//2)*40,255,26,'attrui',attr=name);p.wire(id,'ym')
for j,name in enumerate(['region','channel','noise.type','noise.clock']):
 id='psgattr'+str(j);p.box(id,None,615,150+j*40,430,26,'attrui',attr=name);p.wire(id,'psg')
p.box('ym','genmddj.ym2612~',25,455,540,30)
p.box('psg','genmddj.sn76489~',615,455,430,30)
p.box('qym','getregion, getlfo.rate, getchannel, getch3.mode',25,510,540,26,'message');p.wire('qym','ym')
p.box('qpsg','getregion, getnoise.type, getnoise.clock',615,510,430,26,'message');p.wire('qpsg','psg')
p.box('note','Click query messages to print configured values in the Max Console.\nUse the object help patches for listening. This example has no speaker output.\nGlobal attributes are saved with the patch. A connected signal overrides its stored setting during playback.',25,575,1030,100,'comment')
p.save(root/'examples/global-attributes.maxpat')
# Six-voice MIDI input: poly outputs voice, pitch, velocity right to left.
p=Patch(1050,850);p.title('MIDI notes and carrier velocity','midinote channel pitch velocity · six FM voices · PIANO1 · PAL')
p.box('notein','notein',25,130,150);p.box('poly','poly 6 1',25,205,340);p.wire('notein','poly');p.wire('notein','poly',1,1)
p.box('pack','pack i i i',25,265,340)
for j in range(3):p.wire('poly','pack',j,j)
p.box('prepend','prepend midinote',25,320,340);p.wire('pack','prepend')
p.box('flow','MIDI input → six allocated chip voices.\nThe first number is the chip voice (1–6).\nPitch remains a MIDI note number.\nVelocity 0 releases the matching note.',430,125,575,120,'comment')
for j,velocity in enumerate([127,64,32,0]):
 id='velocity'+str(velocity);p.box(id,f'midinote 1 60 {velocity}',430+(j%2)*285,270+(j//2)*50,260,26,'message');p.wire(id,'chip')
p.box('chip','genmddj.ym2612~',25,400,975,32);p.wire('prepend','chip')
p.box('alloff','allnotesoff',745,360,255,26,'message');p.wire('alloff','chip')
p.box('gainlabel','Listening gain (try 0.05)',25,470,260,25,'comment');p.box('gain',None,315,470,90,25,'flonum',minimum=0.,maximum=1.)
p.box('l','*~ 0.',25,520);p.box('r','*~ 0.',245,520);p.wire('chip','l');p.wire('chip','r',1);p.wire('gain','l',0,1);p.wire('gain','r',0,1)
p.box('dac',None,25,580,45,45,'ezdac~');p.wire('l','dac');p.wire('r','dac',0,1)
p.box('listen','Set gain, then enable audio. Play your MIDI keyboard or click the velocity examples.\nLower velocities attenuate carriers; the saved patch TL values stay unchanged.\nThe zero-velocity message releases channel 1, note 60.',110,575,890,90,'comment')
p.box('sharedlabel','Shared patch edits — all six voices keep their individual notes and velocities',25,690,975,30,'comment',fontface=1)
for j,text in enumerate(['ch 0 algorithm 2','ch 0 op 1 tl 40','ch 0 op 4 release 8']):
 id='shared'+str(j);p.box(id,text,25+j*325,735,300,28,'message');p.wire(id,'chip')
p.box('sharedhint','ch 0 applies to this message only. The selected channel stays unchanged.',25,785,975,28,'comment')
p.box('banklabel','Choose an instrument for all voices',580,470,420,25,'comment')
p.box('piano','preset 0 0',580,510,195,26,'message');p.box('brass','preset 0 6',800,510,195,26,'message');p.wire('piano','chip');p.wire('brass','chip')
p.save(root/'examples/midi-notes.maxpat')
# Instrument banks: editable controls and a muted stereo listening path.
p=Patch(1080,900);p.title('GENMDDJ instrument bank','32 factory instruments · 256 slots per object · bank and channel sounds save inside the Max patch')
for j,(id,text) in enumerate([('piano','preset 0 0'),('brass','preset 0 6'),('bass','preset 0 16'),('list','presetlist')]):
 p.box(id,text,25+j*260,130,235,27,'message');p.wire(id,'chip')
p.box('edit','ch 0 op 2 attack 19',25,190,300,27,'message');p.box('store','storepreset 2 32',355,190,300,27,'message');p.box('recall','preset 0 32',685,190,345,27,'message')
for id in ['edit','store','recall']:p.wire(id,'chip')
p.box('explain','Choose a factory sound, edit it, store channel 2 into slot 32, then recall slot 32.\nSaving this Max patch embeds the bank and edited channel sounds. Reopening starts with notes off.',25,235,1005,65,'comment')
p.box('import','importpreset 33 "bass.gmi"',25,320,480,27,'message');p.box('export','exportpreset 32 "/tmp/genmddj-custom.gmi"',535,320,495,27,'message');p.wire('import','chip');p.wire('export','chip')
p.box('paths','Edit file paths before clicking. Imports also search Max’s search path. Import fills a slot; preset recalls it.\nImports/exports report success in the Max Console. SSG-EG settings stay in the bank but cannot be exported as GMI.',25,365,1005,65,'comment')
p.box('on','midinote 1 60 100',25,455,300,27,'message');p.box('off','midinote 1 60 0',355,455,300,27,'message');p.wire('on','chip');p.wire('off','chip')
p.box('chip','genmddj.ym2612~',25,515,1005,32)
p.box('gainlabel','Listening gain (try 0.05)',25,580,300,27,'comment');p.box('gain',None,355,580,90,25,'flonum',minimum=0.,maximum=1.)
p.box('l','*~ 0.',25,635);p.box('r','*~ 0.',245,635);p.wire('chip','l');p.wire('chip','r',1);p.wire('gain','l',0,1);p.wire('gain','r',0,1)
p.box('dac',None,25,695,45,45,'ezdac~');p.wire('l','dac');p.wire('r','dac',0,1)
p.box('note','Set gain, then enable audio. Recall changes the sound without retriggering.\nRegion, global LFO, current pitches and MIDI velocities remain independent of the bank.',110,690,900,65,'comment')
for j,(id,text) in enumerate([('factory','readbank factory'),('reload','reloadbank'),('folder','readbank "/full/path/to/bank"')]):
 p.box(id,text,25+j*340,785,320,27,'message');p.wire(id,'chip')
p.box('foldernote','Folder GMI files load in natural alphanumeric order, starting at slot 0. Edit the folder path before loading.\nreadbank replaces the bank; playing voices keep their sound until preset recall. Saved patches embed their bank.',25,835,1005,55,'comment')
p.save(root/'examples/instrument-bank.maxpat')
p=Patch(1100,820);p.title('PSG attack · hold · release','Optional envelopes on three tones and noise · native 2 dB steps · milliseconds · default off')
for c in range(1,5):
 x=25+(c-1)*270
 for j,(name,text) in enumerate([('freq',f'ch {c} freq {110*(c+1)}' if c<4 else 'noise type white'),('enable',f'ch {c} env.enable 1'),('attack',f'ch {c} env.attack 20'),('hold',f'ch {c} env.hold 100'),('release',f'ch {c} env.release 250'),('level',f'ch {c} attenuation 4'),('trigger',f'ch {c} trigger'),('off',f'ch {c} gate 0')]):
  id=f'{name}{c}';p.box(id,text,x,115+j*43,245,27,'message');p.wire(id,'chip')
p.box('chip','genmddj.sn76489~',25,480,1050,32)
p.box('bypass','ch 0 env.enable 0',25,540,300,27,'message');p.wire('bypass','chip')
p.box('releaseall','ch 0 gate 0',380,540,300,27,'message');p.wire('releaseall','chip')
p.box('triggerall','ch 0 trigger',735,540,340,27,'message');p.wire('triggerall','chip')
p.box('gainlabel','Listening gain (try 0.05)',25,595,290,25,'comment');p.box('gain',None,335,595,90,25,'flonum',minimum=0.,maximum=1.)
p.box('mul','*~ 0.',25,645,200);p.wire('chip','mul');p.wire('gain','mul',0,1)
p.box('dac',None,25,705,45,45,'ezdac~');p.wire('mul','dac');p.wire('mul','dac',0,1)
p.box('note','For each voice: set pitch/noise, enable its envelope, set times and attenuation, then trigger.\nA rising gate also triggers; gate 0 starts release early. Hold ends automatically even while the gate stays high.\nBypass returns to the normal steady PSG level. Envelope settings save with the Max patch.',110,695,950,100,'comment')
p.save(root/'examples/psg-envelopes.maxpat')


# GMI data reader: silent UI loading, explicit application, no audio connection.
p=Patch(1240,1510);p.title('genmddj.gmi · instrument controls','Read a GMI file into four-operator controls. Pan is omitted. No speaker output in this patch.')
p.box('read','read',25,115,70,27,'message');p.box('bang','bang',105,115,70,27,'message')
for id,text,x in [('preset0','preset 0',185),('preset6','preset 6',300),('presetlist','presetlist',415)]:
 p.box(id,text,x,115,110,27,'message');p.wire(id,'reader')
p.box('reloadbank','reloadbank',25,200,150,25,'message');p.wire('reloadbank','reader')
p.box('reader','genmddj.gmi',25,163,500,28,numinlets=1,numoutlets=2,outlettype=['',''])
p.wire('read','reader');p.wire('bang','reader')
p.box('instructions','1 Click preset 0 (PIANO1) or preset 6 (BRASS1).  2 Inspect the sliders.\n3 Click APPLY to send all displayed controls. Later slider edits go directly to the YM.',550,110,655,62,'comment')
p.box('metadata','print genmddj.gmi',700,200,210);p.wire('reader','metadata',1)
fields=[('multiple',15),('detune',7),('tl',127),('ratescale',3),('attack',31),('decay',31),('sustainrate',31),('sustainlevel',15),('release',15),('amenable',1),('algorithm',7),('feedback',7),('ams',3),('fms',7),('ssg.enable',1),('ssg.hold',1),('ssg.alternate',1),('ssg.invert',1)]
p.box('route','route '+' '.join(name for name,_ in fields),25,242,1180,28);p.wire('reader','route')
p.box('apply',None,950,165,26,26,'button');p.box('applylabel','APPLY to all 6 channels',985,165,230,28,'comment')
p.box('statusroute','route status',550,163,130);p.wire('reader','statusroute',1)
p.box('loaded','sel loaded repeated',550,200,145);p.wire('statusroute','loaded')
p.box('ready','1',925,200,35,24,'message');p.wire('loaded','ready');p.wire('loaded','ready',1)
p.box('applygate','gate 1',1000,200,100);p.wire('ready','applygate');p.wire('apply','applygate',0,1)
for j,(name,maximum) in enumerate(fields):
 scalar=name in ['algorithm','feedback','ams','fms'];x=25+(j%4)*300;y=300+(j//4)*217
 p.box('label'+str(j),f'{name}  ·  0–{maximum}'+('' if scalar else '  ·  OP1–4'),x,y,282,23,'comment')
 p.box('set'+str(j),'prepend setlist',x,y+30,180,23);p.wire('route','set'+str(j),j)
 p.box('ui'+str(j),None,x,y+63,275,70,'multislider',size=1 if scalar else 4,setminmax=[0,maximum],settype=0,setstyle=1,contdata=1)
 p.wire('set'+str(j),'ui'+str(j));p.wire('applygate','ui'+str(j))
 text=f'ch 0 {name} $1' if scalar else ', '.join(f'ch 0 op {op} {name} ${op}' for op in range(1,5))
 p.box('msg'+str(j),text,x,y+146,275,58,'message');p.wire('ui'+str(j),'msg'+str(j));p.wire('msg'+str(j),'chip')
p.box('chip','genmddj.ym2612~',25,1400,1180,30)
p.box('footer','Preset/read/bang updates displays silently. APPLY and slider edits send native integer controls.\nGMI files beside the external autoload in natural filename order from slot 0. Reloadbank rescans. SSG flags load as zero.',25,1450,1180,55,'comment')
p.save(root/'examples/gmi-controls.maxpat');p.save(root/'help/genmddj.gmi.maxhelp')
print('Generated three help patches, seven examples and the 19-channel host recording patch.')

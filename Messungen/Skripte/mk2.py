import re
s=open('mkqpat.py').read(); s=s[:s.index("W=(1,'Waveform')")].replace("Osmia Messung","Osmia Messung 2"); exec(s)
import mido, os, shutil
from mido import Message as M, MetaMessage as X
W=(1,'Waveform'); R=(3,'Resonator'); D='Iridium-Messpresets-2'
cut=lambda f: math.log2(f/8.1758)/11.25
def flt(typ,c,res): return [('FilterState',0,'Active'),('Filter12Type',typ,''),('Filter1CutOff',c,''),('Filter1Reso',res,''),('Filter1Keytrack',.5,''),('Filter1EnvAmount',.5,''),('Filter1VeloAmount',.5,'')]
L=[('Filter 24dB',base(*W)+flt(3,1,0)+mod(99,'Filter1 Cutoff',-1),36),
   ('Filter 12dB',base(*W)+flt(0,1,0)+mod(99,'Filter1 Cutoff',-1),36),
   ('Resonanz',base(*W)+flt(3,cut(425),0)+mod(0,'Filter1 Reso',1),36),
   ('sat',base(*W)+flt(4,1,0)+mod(0,'Osc1 Mix',-1),36),
   ('dirty',base(*W)+flt(5,1,0)+mod(0,'Osc1 Mix',-1),36),
   ('Warp unten',base(*W)+byp+mod(0,'WF1 Warp',-.5),48),
   ('Sync',base(*W)+byp+mod(0,'WF1 Sync',1),48),
   ('Reso Timbre unten',base(*R)+byp+mod(0,'RS1 Timbre',-.5),48),
   ('Reso Q',base(*R)+byp+mod(0,'RS1 Q',-.68),48),
   ('Reso Spread',base(*R)+byp+mod(0,'RS1 Spread',.5),48)]
shutil.rmtree(D,ignore_errors=True); os.mkdir(D)
for i,(n,p,_) in enumerate(L): open(f'{D}/M2-{i+1:02d} {n}.qpat','wb').write(patch(f'M2-{i+1:02d} {n}',p))
T=480;BAR=4*T;ST=[0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127]; ev=[]
add=lambda b,o,m: ev.append((int(b*BAR),o,m))
for s,(n,p,note) in enumerate(L):
    b=20*s; add(b,1,M('control_change',control=1,value=0))
    if s: add(b-2,1,M('program_change',program=110+s))
    reso=n.startswith('Reso ')
    for i,v in enumerate(ST):
        add(b+i,1,M('control_change',control=1,value=v))
        if reso: add(b+i+1/64,2,M('note_on',note=note,velocity=100)); add(b+i+1/64+.85,0,M('note_off',note=note,velocity=0))
    if not reso: add(b,2,M('note_on',note=note,velocity=100)); add(b+17,0,M('note_off',note=note,velocity=0))
f=mido.MidiFile(type=1,ticks_per_beat=T); t=mido.MidiTrack([X('track_name',name='Marker'),X('set_tempo',tempo=500000),X('time_signature',numerator=4,denominator=4)]); l=0
for s,(n,_,_) in enumerate(L): t.append(X('marker',text=f'{s+1} {n}',time=20*s*BAR-l)); l=20*s*BAR
f.tracks.append(t); t=mido.MidiTrack([X('track_name',name='Iridium Messung 2')]); l=0
for a,_,m in sorted(ev,key=lambda e:(e[0],e[1])): t.append(m.copy(time=a-l)); l=a
t.append(X('end_of_track',time=200*BAR-l)); f.tracks.append(t); f.save('Iridium-Messung-2.mid')
on=set();now=0
for m in mido.MidiFile('Iridium-Messung-2.mid').tracks[1]:
    now+=m.time
    if m.type=='note_on': assert m.note not in on; on.add(m.note)
    elif m.type=='note_off': on.discard(m.note)
    elif m.type=='program_change': assert not on; print('Takt',now//BAR+1,'Prog',m.program+1,end='; ')
print('\nDauer',mido.MidiFile('Iridium-Messung-2.mid').length,'offen',on); print(sorted(os.listdir(D)))

s=open('mkqpat.py').read(); s=s[:s.index("W=(1,'Waveform')")].replace("Osmia Messung","Osmia Messung 3"); exec(s)
import mido, os, shutil
from mido import Message as M, MetaMessage as X
W=(1,'Waveform'); R=(3,'Resonator'); D='Iridium-Messpresets-3'
cut=lambda f: math.log2(f/8.1758)/11.25
def vol(p,v): return [(n,v if n=='Osc1Vol' else x,h) for n,x,h in p]
def flt(typ,c,res): return [('FilterState',0,'Active'),('Filter12Type',typ,''),('Filter1CutOff',c,''),('Filter1Reso',res,''),('Filter1Keytrack',.5,''),('Filter1EnvAmount',.5,''),('Filter1VeloAmount',.5,'')]
sweep=mod(99,'Filter1 Cutoff',-1); w=base(*W)
FULL=[0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127]; FINE=list(range(41,58))   # FINE: 1,6 kHz bis 600 Hz in Halbtoenen
L=[('Pegel Stimmen',[(n,1.0 if n=='AmpVeloAmount' else x,h) for n,x,h in vol(w,.5)]+byp,None,FULL),
   ('Resonanz 25',vol(w,.5)+flt(3,1,.25)+sweep,24,FINE),
   ('Resonanz 50',vol(w,.5)+flt(3,1,.5)+sweep,24,FINE),
   ('Resonanz 90',vol(w,.35)+flt(3,1,.9)+sweep,24,FINE),
   ('Resonanz 100',vol(w,.35)+flt(3,1,1)+sweep,24,FINE),
   ('Hochpass 24dB',vol(w,.7)+flt(9,1,.5)+sweep,36,FULL),
   ('Bandpass 24dB',vol(w,.7)+flt(15,1,.5)+sweep,36,FULL),
   ('sat Resonanz',w+flt(4,cut(425),.5)+mod(0,'Osc1 Mix',-1),36,FULL),
   ('dirty Resonanz',w+flt(5,cut(425),.5)+mod(0,'Osc1 Mix',-1),36,FULL),
   ('Reso Spread',base(*R)+byp+mod(0,'RS1 Spread',.5),48,FULL)]
CH=[48,55,60,64,67,71,74,77,81,84,88,91]; COUNT=[1,2,3,4,6,8,10,12]        # Abschnitt 1: so viele Stimmen zugleich, danach Velocity
shutil.rmtree(D,ignore_errors=True); os.mkdir(D)
for i,(n,p,_,_) in enumerate(L):
    b=patch(f'M3-{i+1:02d} {n}',p); assert len(b)==512+68*len(p); open(f'{D}/M3-{i+1:02d} {n}.qpat','wb').write(b)
T=480;BAR=4*T; ev=[]
add=lambda b,o,m: ev.append((int(b*BAR),o,m))
for s,(n,p,note,st) in enumerate(L):
    b=20*s; add(b,1,M('control_change',control=1,value=st[0]))
    if s: add(b-2,1,M('program_change',program=110+s))
    if s==0:
        steps=[(CH[:c],100) for c in COUNT]+[([48],v) for v in (1,16,32,48,64,80,100,120,127)]
        for i,(ns,v) in enumerate(steps):
            for k in ns: add(b+i+1/64,2,M('note_on',note=k,velocity=v)); add(b+i+1/64+.85,0,M('note_off',note=k,velocity=0))
        continue
    reso=n=='Reso Spread'
    for i,v in enumerate(st):
        add(b+i,1,M('control_change',control=1,value=v))
        if reso: add(b+i+1/64,2,M('note_on',note=note,velocity=100)); add(b+i+1/64+.85,0,M('note_off',note=note,velocity=0))
    if not reso: add(b+1/64,2,M('note_on',note=note,velocity=100)); add(b+17,0,M('note_off',note=note,velocity=0))
f=mido.MidiFile(type=1,ticks_per_beat=T); t=mido.MidiTrack([X('track_name',name='Marker'),X('set_tempo',tempo=500000),X('time_signature',numerator=4,denominator=4)]); l=0
for s,x in enumerate(L): t.append(X('marker',text=f'{s+1} {x[0]}',time=20*s*BAR-l)); l=20*s*BAR
f.tracks.append(t); t=mido.MidiTrack([X('track_name',name='Iridium Messung 3')]); l=0
for a,_,m in sorted(ev,key=lambda e:(e[0],e[1])): t.append(m.copy(time=a-l)); l=a
t.append(X('end_of_track',time=200*BAR-l)); f.tracks.append(t); f.save('Iridium-Messung-3.mid')
on=set();now=0;mx=0
for m in mido.MidiFile('Iridium-Messung-3.mid').tracks[1]:
    now+=m.time
    if m.type=='note_on': assert m.note not in on; on.add(m.note); mx=max(mx,len(on))
    elif m.type=='note_off': on.discard(m.note)
    elif m.type=='program_change': assert not on; print('Takt',now//BAR+1,'Prog',m.program+1,end='; ')
print('\nDauer',mido.MidiFile('Iridium-Messung-3.mid').length,'offen',on,'max',mx); print(sorted(os.listdir(D)))

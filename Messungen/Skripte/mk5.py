# Messung 5: Filtermodelle und Digital Former. Je Abschnitt 6 x 6 Schritte: Modulationsrad (6 Werte) und Velocity (6 Werte)
s=open('mkqpat.py').read(); exec(s[:s.index("W=(1,'Waveform')")].replace('Osmia Messung','Osmia Messung 5'))
import mido, os, shutil
from mido import Message as M, MetaMessage as X
D='Iridium-Messpresets-5'
def two(w,wa,v,va): return [('MatrixOnOff1',1,'Active'),('MatrixSrc1',14,'Wheel'),('MatrixDst1',w[0],w[1]),('MatrixAmount1',(wa+1)/2,''),('MatrixOnOff2',1,'Active'),('MatrixSrc2',33,'Velocity'),('MatrixDst2',v[0],v[1]),('MatrixAmount2',(va+1)/2,'')]
saw=[(n,.5 if n=='Osc1Vol' else v,h) for n,v,h in base(1,'Waveform')]+[('Osc1WaveformShape',0,'Sawtooth')]
filt5=lambda m,h: [('FilterState',0,'Active'),('Filter1Model',m,h),('Filter12Type',3,''),('Filter1CutOff',1,''),('Filter1Reso',0,''),('Filter1Keytrack',.5,''),('Filter1EnvAmount',.5,''),('Filter1VeloAmount',.5,'')]
nodf=[('DigiFormerType',0,'Bypass'),('DigiFormerAmount',0,''),('DigiFormerColor',0,'')]
model=lambda i,n: saw+filt5(i,n)+nodf+two((109,'Filter1 Cutoff'),-1,(0,'Filter1 Reso'),1)
former=lambda i,h: saw+filt5(0,'Svf')+[('FilterFormerRouting',1,'Filter > Former'),('DigiFormerType',i,h),('DigiFormerAmount',0,''),('DigiFormerColor',0,''),('DigiFormerPan',.5,''),('DigiFormerKeytrack',.5,'')]+two((104,'DF Amount'),1,(105,'DF Color'),1)
CW,CV=[0,32,48,64,80,96],[1,64,83,102,114,127]      # Cutoff offen bis 55 Hz, Resonanz 0 bis 100 %
AW,AV=[0,25,51,76,102,127],[1,25,51,76,102,127]     # Amount, Color
# Nummern der Filtermodelle laut OS 4; der Name entscheidet. Former 1 bis 5 haben keinen bekannten Namen, daher nur die Nummer.
L=[('Largo',model(2,'Largo'),CW,CV),('Nave',model(3,'Nave'),CW,CV),('PPG',model(4,'PPG'),CW,CV),('Quantum',model(5,'Quantum'),CW,CV)]+[(f'Former {i}',former(i,''),AW,AV) for i in range(1,6)]+[('Former Ring Mod',former(6,'Ring Mod'),AW,AV)]
shutil.rmtree(D,ignore_errors=True); os.mkdir(D)
for i,(n,p,_,_) in enumerate(L):
    assert len({x[0] for x in p})==len(p); b=patch(f'M5-{i+1:02d} {n}',p); assert len(b)==512+68*len(p); open(f'{D}/M5-{i+1:02d} {n}.qpat','wb').write(b)
T=480;BAR=4*T; ev=[]
add=lambda b,o,m: ev.append((int(b*BAR),o,m))
for s,(n,p,ws,vs) in enumerate(L):
    b=20*s
    if s: add(b-2,1,M('program_change',program=110+s))
    for i,(w,v) in enumerate((w,v) for w in ws for v in vs):
        t=b+i/2; add(t,1,M('control_change',control=1,value=w)); add(t+1/64,2,M('note_on',note=36,velocity=v)); add(t+1/64+.425,0,M('note_off',note=36,velocity=0))
f=mido.MidiFile(type=1,ticks_per_beat=T); t=mido.MidiTrack([X('track_name',name='Marker'),X('set_tempo',tempo=500000),X('time_signature',numerator=4,denominator=4)]); l=0
for s,x in enumerate(L): t.append(X('marker',text=f'{s+1} {x[0]}',time=20*s*BAR-l)); l=20*s*BAR
f.tracks.append(t); t=mido.MidiTrack([X('track_name',name='Iridium Messung 5')]); l=0
for a,_,m in sorted(ev,key=lambda e:(e[0],e[1])): t.append(m.copy(time=a-l)); l=a
t.append(X('end_of_track',time=200*BAR-l)); f.tracks.append(t); f.save('Iridium-Messung-5.mid')
on=set();now=0;c=0
for m in mido.MidiFile('Iridium-Messung-5.mid').tracks[1]:
    now+=m.time
    if m.type=='note_on': assert m.note not in on; on.add(m.note); c+=1
    elif m.type=='note_off': on.discard(m.note)
    elif m.type=='program_change': assert not on; print('Takt',now//BAR+1,'Prog',m.program+1,end='; ')
print('\nDauer',mido.MidiFile('Iridium-Messung-5.mid').length,'Noten',c,'offen',on)

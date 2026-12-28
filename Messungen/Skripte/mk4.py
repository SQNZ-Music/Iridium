s=open('mkqpat.py').read(); exec(s[:s.index("W=(1,'Waveform')")].replace('Osmia Messung','Osmia Messung 4'))
import mido, os, shutil
from mido import Message as M, MetaMessage as X
D='Iridium-Messpresets-4'; FULL=[0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127]
MT={0:'Phase FM',1:'True FM',2:'Ring',3:'AM',4:'WT Pos'}; LS={0:'Linear',1:'Quad',2:'dB'}
def kern(i,on=0,out=0,lev=0.0,scale=0,ratio=0.0,src=0,mt=0,fb=0.0,A=0.0,D1=.1,L1=1.0,D2=.1,S=1.0,R=0.0):
    p=f'V4Osc1Kernel{i}'
    return [(p+'Active',on,'On' if on else 'Off'),(p+'Type',0,'Sine'),(p+'Level',lev,''),(p+'LevelScale',scale,LS[scale]),(p+'VeloDepth',0,''),(p+'Ratio',ratio,''),(p+'Detune',.5,''),(p+'PitchMode',0,'Ratio'),
      (p+'ModSrc',src,'K1' if src else '-'),(p+'ModSrc2',0,'-'),(p+'ModSrc3',0,'-'),(p+'ModType',mt,MT[mt]),(p+'Feedback',fb,''),(p+'Attack',A,''),(p+'Decay',D1,''),(p+'Level1',L1,''),(p+'Decay2',D2,''),(p+'Sustain',S,''),(p+'Release',R,''),
      (p+'OutDest',out,'Out' if out else '[Out]'),(p+'OutPan',.5,''),(p+'Phase',0,''),(p+'LowBias',.5,''),(p+'HighBias',.5,''),(p+'LowSplit',48,'C2'),(p+'HighSplit',72,'C4')]
# Ziele der Makros, Nummern und Namen aus einem am Geraet gespeicherten Klang
def make(k1,k2,dest):
    out=[]
    for i in range(1,7): out+=k1 if i==1 else k2 if i==2 else kern(i)
    for m in range(1,6):
        out.append((f'V4Osc1Macro{m}',0,''))
        for j in range(1,7): n,h=dest if (m,j)==(3,1) else (0,'Off'); out+=[(f'V4Osc1Macro{m}Dest{j}',n,h),(f'V4Osc1Macro{m}Amount{j}',1.0 if n else .5,'')]
    b=[(n,.7 if n=='Osc1Vol' else v,h) for n,v,h in base(4,'Kernels')]
    return b+out+byp+mod(0,'KN1 Center',1)
car=lambda **k: kern(2,1,1,1.0,0,**k); off=kern(1)
KL,KP,KA,KD,KF=(1,'K1 Level'),(3,'K1 Pitch'),(8,'K1 Attack'),(9,'K1 Decay'),(15,'K2 Feedback')
L=[('Kernel FM Linear',make(kern(1,1),car(src=1),KL),48,0),
   ('Kernel FM Quad',make(kern(1,1,scale=1),car(src=1),KL),48,0),
   ('Kernel FM dB',make(kern(1,1,scale=2),car(src=1),KL),48,0),
   ('Kernel Feedback',make(off,car(),KF),48,0),
   ('Kernel Ratio',make(kern(1,1,1,1.0),kern(2),KP),36,0),
   ('Kernel Attack',make(kern(1,1,1,1.0),kern(2),KA),60,1),
   ('Kernel Decay',make(kern(1,1,1,1.0,L1=0.0,D2=0.0,S=0.0),kern(2),KD),60,1),
   ('Kernel True FM',make(kern(1,1),car(src=1,mt=1),KL),48,0),
   ('Kernel Ring',make(kern(1,1,ratio=.02),car(src=1,mt=2),KL),48,0),
   ('Kernel AM',make(kern(1,1,ratio=.02),car(src=1,mt=3),KL),48,0)]
shutil.rmtree(D,ignore_errors=True); os.mkdir(D)
for i,(n,p,_,_) in enumerate(L):
    assert len({x[0] for x in p})==len(p); b=patch(f'M4-{i+1:02d} {n}',p); assert len(b)==512+68*len(p); open(f'{D}/M4-{i+1:02d} {n}.qpat','wb').write(b)
T=480;BAR=4*T; ev=[]
add=lambda b,o,m: ev.append((int(b*BAR),o,m))
for s,(n,p,note,re) in enumerate(L):
    b=20*s; add(b,1,M('control_change',control=1,value=0))
    if s: add(b-2,1,M('program_change',program=110+s))
    for i,v in enumerate(FULL):
        add(b+i,1,M('control_change',control=1,value=v))
        if re: add(b+i+1/64,2,M('note_on',note=note,velocity=100)); add(b+i+1/64+.85,0,M('note_off',note=note,velocity=0))
    if not re: add(b+1/64,2,M('note_on',note=note,velocity=100)); add(b+17,0,M('note_off',note=note,velocity=0))
f=mido.MidiFile(type=1,ticks_per_beat=T); t=mido.MidiTrack([X('track_name',name='Marker'),X('set_tempo',tempo=500000),X('time_signature',numerator=4,denominator=4)]); l=0
for s,x in enumerate(L): t.append(X('marker',text=f'{s+1} {x[0]}',time=20*s*BAR-l)); l=20*s*BAR
f.tracks.append(t); t=mido.MidiTrack([X('track_name',name='Iridium Messung 4')]); l=0
for a,_,m in sorted(ev,key=lambda e:(e[0],e[1])): t.append(m.copy(time=a-l)); l=a
t.append(X('end_of_track',time=200*BAR-l)); f.tracks.append(t); f.save('Iridium-Messung-4.mid')
on=set();now=0
for m in mido.MidiFile('Iridium-Messung-4.mid').tracks[1]:
    now+=m.time
    if m.type=='note_on': assert m.note not in on; on.add(m.note)
    elif m.type=='note_off': on.discard(m.note)
    elif m.type=='program_change': assert not on; print('Takt',now//BAR+1,'Prog',m.program+1,end='; ')
print('\nDauer',mido.MidiFile('Iridium-Messung-4.mid').length,'offen',on,sorted(os.listdir(D)))

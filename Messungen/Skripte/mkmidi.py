import mido
from mido import Message as M, MetaMessage as X
T=480; BAR=4*T; STEP=[0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127]
ev=[]; names=["1 Toene","2 Filter","3 Filter Resonanz","4 Twin Peaks","5 Escaping","6 Opposition","7 Endless","8 Huellkurve","9 Warp","10 Resonator"]
def note(b,n,length,v=100): ev.append((int(b*BAR),2,M('note_on',note=n,velocity=v))); ev.append((int((b+length)*BAR),0,M('note_off',note=n,velocity=0)))
def cc(b,v): ev.append((int(b*BAR),1,M('control_change',control=1,value=v)))
for s in range(10):
    b=20*s; cc(b,0)
    if s: ev.append((int((b-2)*BAR),1,M('program_change',program=100+s)))      # Favoriten-Set 6, Platz s+1, zwei Takte Ladezeit
    if s==0:
        for i,n in enumerate([36,48,60,72,84,96]): note(b+2*i,n,1.5)
        for i,v in enumerate([20,50,80,110,127]): note(b+12+i,60,.75,v)
    elif s==7:
        note(b,60,3); note(b+8,60,3)
    elif s==9:
        for i,v in enumerate(STEP): cc(b+i,v); note(b+i+1/64,48,.85)
    else:
        note(b,48 if s==8 else 36,17)
        for i,v in enumerate(STEP): cc(b+i,v)
    cc(b+18.5,0)
f=mido.MidiFile(type=1,ticks_per_beat=T)
t0=mido.MidiTrack(); t0.append(X('track_name',name='Marker')); t0.append(X('set_tempo',tempo=500000)); t0.append(X('time_signature',numerator=4,denominator=4))
last=0
for s,n in enumerate(names): t0.append(X('marker',text=n,time=20*s*BAR-last)); last=20*s*BAR
t0.append(X('end_of_track',time=200*BAR-last)); f.tracks.append(t0)
t=mido.MidiTrack(); t.append(X('track_name',name='Iridium Messung')); last=0
for a,_,m in sorted(ev,key=lambda e:(e[0],e[1])): t.append(m.copy(time=a-last)); last=a
t.append(X('end_of_track',time=200*BAR-last)); f.tracks.append(t); f.save('Iridium-Messung-1.mid')
# Kontrolle
g=mido.MidiFile('Iridium-Messung-1.mid'); print('Dauer s',g.length); on={}; now=0; c=[0]*10; w=[0]*10; bad=0
for m in g.tracks[1]:
    now+=m.time; k=min(9,now//(20*BAR))
    if m.type=='note_on': c[k]+=1; bad+=m.note in on; on[m.note]=1
    elif m.type=='note_off': on.pop(m.note)
    elif m.type=='control_change': w[k]+=1
now=0
for m in g.tracks[1]:
    now+=m.time
    if m.type=='program_change': print('Takt',now//BAR+1,'Programm',m.program+1)
print('Noten',c,'CC',w,'haengend',on,'Ueberlappung',bad)

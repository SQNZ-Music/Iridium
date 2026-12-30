# Messung 8 (Kompressor, Flanger-Tiefe, Delay-Zeiten und -Filter, Hall) und Vergleichsklaenge. Abschnitte unterschiedlich lang, 120 BPM.
s=open('/home/claude/mk6.py').read(); exec(s[:s.index('six=[')].replace('Osmia Messung 6','Osmia Messung 8'))
Q=480;BAR=4*Q;LEAD=1/8; plan={}
CP=lambda **k: {**dict(CompressorThreshold=.5,CompressorRatio=.35,CompressorInputGain=.5,CompressorOutputGain=.5,CompressorAttack=0,CompressorRelease=.2,CompressorAutoGain=(0,'Off'),CompressorLookAhead=0),**k}
lev=(W,'Osc1 Mix',-1); COMP=(9,'Compressor')
ramp=[(i,60,.8,w) for i,w in enumerate((0,16,32,48,64,80,96,108,118))]          # Pegelstufen
jump=[(9,60,3.8,118,[(1,0),(2,118),(3,0)])]                                         # Spruenge im gehaltenen Ton: Attack und Release
DL=lambda **k: {**dict(DelayDryWet=.5,DelayFeed=0,DelayXPan=0,DelayHiCut=0,DelayLowCut=0,DelaySync=(0,'Off'),DelayDecouple=0,DelayLink=(0,'Off')),**k}
one=lambda n,t: [(t*i,n,1/64,0) for i in range(3)]
acht=[('Compressor A',fx(SIN,1,[COMP],CP(),lev),ramp+jump),
 ('Compressor B',fx(SIN,1,[COMP],CP(CompressorThreshold=.25,CompressorRatio=.7,CompressorAttack=.5,CompressorRelease=.6),lev),ramp+jump),
 ('Compressor C',fx(SIN,1,[COMP],CP(CompressorRatio=1,CompressorInputGain=.75,CompressorAttack=.25,CompressorRelease=.4,CompressorAutoGain=(1,'On')),lev),ramp+jump),
 ('Referenz',fx(SIN,1,[],{},lev),ramp),
 ('Flanger Tiefe',fx(SAW,.35,[(4,'Flanger')],dict(FlangerDryWet=.5,FlangerDepth=0,FlangerSpeed=.364,FlangerFeedback=.5,FlangerCenter=.6,FlangerPhase=.5,FlangerShape=(0,'Triangle')),(W,'Flanger Depth',1)),[(0,24,.8,0)]+[(1+2*i,24,1.8,w) for i,w in enumerate((25,51,76,102,127))]),
 ('Delay 3 und 5',fx(SAW,.7,[(5,'Delay')],DL(DelayDelayL=.3,DelayDelayR=.5,DelayLowCut=.15,DelayHiCut=.25)),one(48,1)),
 ('Delay 7 und 10',fx(SAW,.7,[(5,'Delay')],DL(DelayDelayL=.7,DelayDelayR=1,DelayLowCut=.6,DelayHiCut=.75)),one(48,2)),
 ('Reverb Gain',fx(WHT,.5,[(6,'Reverb')],dict(ReverbGain=1,ReverbTime=.25,ReverbColor=.5,ReverbPredelay=.5,ReverbModRate=0,ReverbModDepth=0,ReverbXFade=.5),(W,'Reverb Gain',-1)),[(1.5*i,60,1/32,w) for i,w in enumerate((0,32,64,96,127))])]
# --- Vergleichsklaenge: nur Bausteine, die Osmia ohne fremde Wavetables und Samples nachbauen kann
E1=lambda p,a,d,s_,r: [(f'{p}Attack',a,''),(f'{p}Decay',d,''),(f'{p}Sustain',s_,''),(f'{p}Release',r,'')]
def lfo(i,speed,shape=(0,'Sine')): return [(f'Lfo{i}Speed',speed,''),(f'Lfo{i}Sync',0,'Off'),(f'Lfo{i}Global',0,'Poly'),(f'Lfo{i}Shape',)+shape,(f'Lfo{i}Slew',0,''),(f'Lfo{i}Warp',.5,''),(f'Lfo{i}Amount',.5,''),(f'Lfo{i}Phase',0,''),(f'Lfo{i}Delay',0,''),(f'Lfo{i}Attack',0,''),(f'Lfo{i}Decay',1,''),(f'Lfo{i}Polarity',0,'Bipolar')]
def wf(i,shape,vol,semi=0,fine=0,dens=0,spread=.25,pw=.5,sync=0): return osc(i,1,'Waveform',vol)+[(f'Osc{i}CoarsePitch',24+semi,''),(f'Osc{i}FinePitch',.5+fine,''),(f'Osc{i}WaveformShape',)+shape,(f'Osc{i}WaveformDesity',dens,''),(f'Osc{i}WaveformSpread',spread,''),(f'Osc{i}WaveformPW',pw,''),(f'Osc{i}WaveformSync',sync,''),(f'Osc{i}WaveformStereoWidth',.5,''),(f'Osc{i}WaveformResetPhase',0,'Running')]
def rs(i,vol,semi=0,**o): return osc(i,3,'Resonator',vol)+[(f'Osc{i}CoarsePitch',24+semi,'')]+[(f'Osc{i}Resonator{k}',)+x for k,x in {**RD,**o}.items()]
def flt(cut,res,env_=.5,key=.5,model=(0,'Svf'),typ=(3,'24dB LP')): return [('FilterState',0,'Active'),('Filter1Model',)+model,('Filter12Type',)+typ,('Filter1CutOff',cut,''),('Filter1Reso',res,''),('Filter1Keytrack',key,''),('Filter1EnvAmount',env_,''),('Filter1VeloAmount',.5,'')]
def amp(a,d,s_,r,v=.75): return E1('AmpEnv',a,d,s_,r)+[('AmpVeloAmount',v,'')]
def fxs(*L): return [(f'FX{i}Type',)+t for i,(t,_) in enumerate(L,1)]+[(k,)+(v if isinstance(v,tuple) else (v,'')) for _,p in L for k,v in p.items()]
def klang(typ,hint,*L): return merge(base(typ,hint),byp,OFF,*L)
REV=lambda g=.3,t=.5,c=.5: ((6,'Reverb'),dict(ReverbGain=g,ReverbTime=t,ReverbColor=c,ReverbPredelay=0,ReverbModRate=0,ReverbModDepth=0,ReverbXFade=.5))
DLY=lambda m=.25,t=.38,f=.6: ((5,'Delay'),dict(DelayDryWet=m,DelayDelayL=t,DelayDelayR=t,DelayFeed=f,DelayXPan=0,DelayHiCut=.4,DelayLowCut=.15,DelaySync=(0,'Off'),DelayDecouple=0,DelayLink=(1,'On')))
CHO=lambda m=.4,d=.35,sp=.2: ((3,'Chorus'),dict(ChorusDryWet=m,ChorusDepth=d,ChorusSpeed=sp,ChorusPhase=.5,ChorusDelay=.3,ChorusFeedback=.5,ChorusStages=(0,'2'),ChorusShape=(1,'Sine'),ChorusHighCut=0,ChorusLowCut=0))
TRI,SQR,PNK=(2,'Triangle'),(3,'Square'),(4,'Pink Noise')
F1=lambda a,d,s_,r: E1('Filter1Env',a,d,s_,r)
L1=(7,'LFO 1'); e_=env
zehn=[('Saw Bass',klang(1,'Waveform',wf(1,SAW,.9),wf(2,SQR,.6,-12),flt(.42,.45,.72),F1(0,e_(.6),.1,e_(.2)),amp(0,e_(1.5),.8,e_(.15)))),
 ('Filter Lead',klang(1,'Waveform',wf(1,SAW,.8),wf(2,SAW,.6,0,.03),flt(.55,.35,.62,.6,(2,'Largo')),F1(0,e_(.8),.3,e_(.3)),amp(0,e_(2),.9,e_(.3)),lfo(1,.5),fxs(DLY(),REV(.2)),mat((L1,'Pitch',.01)))),
 ('PWM Pad',klang(1,'Waveform',wf(1,SQR,.7,0,-.02,pw=.35),wf(2,SQR,.7,0,.02,pw=.6),flt(.6,.15,.5,.5,(3,'Nave')),amp(e_(1.5),e_(3),.9,e_(2),.6),lfo(1,.25),fxs(CHO(),REV(.35,.65)),mat((L1,'WF1 Warp',.2),(L1,'WF2 Warp',-.2)))),
 ('Super Saw',klang(1,'Waveform',wf(1,SAW,.8,dens=.8,spread=.45),wf(2,SAW,.6,-12,dens=.4,spread=.35),flt(.8,.1),amp(e_(.01),e_(2),.9,e_(.5)),fxs(REV(.25)))),
 ('Reso Pluck',klang(3,'Resonator',rs(1,1,0,Color=(.3,''),Density=(.66,'')),amp(0,e_(4),0,e_(.6)),fxs(REV(.3)))),
 ('Stiff Bell',klang(3,'Resonator',rs(1,1,12,Color=(.15,''),Density=(.8,''),SpreadMode=(1,'Stiffness'),Spread=(.95,'')),rs(2,.5,0,Color=(.6,''),ColorMode=(1,'Sin Mod'),Density=(.75,'')),amp(0,e_(8),0,e_(3)),fxs(DLY(.2,.45,.6),REV(.35,.7)))),
 ('Sync Lead',klang(1,'Waveform',wf(1,SAW,.9,sync=.25),flt(.78,.2,.5,.5,(4,'PPG')),E1('FreeEnv1',0,e_(1),.2,e_(.3)),amp(0,e_(2),.9,e_(.2)),mat(((4,'Free Env1'),'WF1 Sync',.35)))),
 ('Noise Sweep',klang(1,'Waveform',wf(1,PNK,.9),wf(2,SAW,.35,-12),flt(.5,.5,.5,.5,(0,'Svf'),(12,'12dB BP')),amp(e_(.5),e_(2),1,e_(1)),lfo(1,.35,(1,'Triangle')),fxs(((2,'Phaser'),dict(PhaserDryWet=.5,PhaserDepth=.3,PhaserSpeed=.3,PhaserFeedback=.65,PhaserFreq=.5,PhaserQ=.5,PhaserPhase=.5,PhaserShape=(0,'Triangle'),PhaserStages=(1,'4'),PhaserModel=(0,'Nave')))),mat((L1,'Filter1 Cutoff',.2)))),
 ('Drive Keys',klang(1,'Waveform',wf(1,SQR,.8,pw=.3),wf(2,TRI,.6,12),flt(.45,.3,.68,.6,(5,'Quantum')),F1(0,e_(.5),0,e_(.3)),amp(0,e_(2),.3,e_(.3),.9),fxs(((8,'Drive'),dict(DriveType=(0,'PNP'),DriveAmount=.45,DriveDryWet=1,DriveGain=.4)),REV(.2)))),
 ('Flanged Strings',klang(1,'Waveform',wf(1,SAW,.7,dens=.5,spread=.3),wf(2,SAW,.5,12,.02),flt(.7,.05),amp(e_(.4),e_(2),.95,e_(.8),.6),fxs(((4,'Flanger'),dict(FlangerDryWet=.45,FlangerDepth=.4,FlangerSpeed=.3,FlangerFeedback=.55,FlangerCenter=.4,FlangerPhase=.5,FlangerShape=(0,'Triangle'))),REV(.35,.6))))]
# gleiche Phrase fuer alle: tiefer Ton, Lauf mit steigender Velocity, hoher Ton, Akkord
phr=[(0,36,.9,0,100)]+[(1+k/8,n,1/8*.9,0,v) for k,(n,v) in enumerate(zip((48,55,60,63,67,72,75,79),(30,45,60,75,90,105,115,127)))]+[(2,84,.9,0,90)]+[(3,n,1.9,0,95) for n in (48,55,63,70)]
def build(tag,mid,D,L,prog,gap):
    shutil.rmtree(D,ignore_errors=True); os.mkdir(D); ev=[]; plan[tag]=[]; add=lambda b,o,m: ev.append((round(b*BAR),o,m)); marks=[]; o=0
    for s,(n,p,st) in enumerate(L):
        nm=f'{tag}-{s+1:02d} {n}'; assert len(nm)<32 and all(len(x[0])<32 and len(x[2])<32 and 0<=x[1]<=127 for x in p),[x for x in p if not 0<=x[1]<=127]
        b=patch(nm,p); assert len(b)==512+68*len(p); open(f'{D}/{nm}.qpat','wb').write(b); marks.append((o,nm)); end=0
        for z in st:
            at,note,dur,w=z[:4]; v=100; js=[]
            for q in z[4:]:
                if isinstance(q,list): js=q
                else: v=q
            t=o+at+LEAD; end=max(end,at+LEAD+dur); add(t-LEAD,1,M('control_change',control=1,value=w)); add(t,2,M('note_on',note=note,velocity=v)); add(t+dur,0,M('note_off',note=note,velocity=0)); plan[tag].append((s+1,round(t*2,5),dur*2,note,w,v,js))
            for a,w2 in js: add(t+a-.05,1,M('control_change',control=1,value=w2))
        import math as m_; nxt=o+m_.ceil(end+gap(n)); add(nxt-1.5,1,M('control_change',control=1,value=0))
        if s<len(L)-1: add(nxt-1.5,3,M('program_change',program=prog+s+1))
        o=nxt
    f=mido.MidiFile(type=1,ticks_per_beat=Q); t=mido.MidiTrack([X('track_name',name='Marker'),X('set_tempo',tempo=500000),X('time_signature',numerator=4,denominator=4)]); l=0
    for b,n in marks: t.append(X('marker',text=n,time=b*BAR-l)); l=b*BAR
    f.tracks.append(t); t=mido.MidiTrack([X('track_name',name=mid[:-4])]); l=0
    for a,_,m in sorted(ev,key=lambda e:(e[0],e[1])): t.append(m.copy(time=a-l)); l=a
    t.append(X('end_of_track',time=o*BAR-l)); f.tracks.append(t); f.save(mid); on=set(); g=mido.MidiFile(mid); T=0; pc=[]
    for m in g:
        T+=m.time
        if m.type=='note_on': assert m.note not in on; on.add(m.note)
        elif m.type=='note_off': on.remove(m.note)
        elif m.type=='program_change': assert not on; pc.append((round(T,1),m.program-99))
    print(mid,round(g.length,1),'s',len(plan[tag]),'Noten',pc,'offen',on); plan[tag+'_start']=[(b*2,n) for b,n in marks]
build('M8','Messung-8.mid','Messpresets-8',acht,100,lambda n: 3.6 if 'Delay' in n or 'Reverb' in n else 2)
build('V','Vergleich.mid','Vergleichsklaenge',[(n,p,phr) for n,p in zehn],110,lambda n: 3)
json.dump(plan,open('mess8.json','w'))

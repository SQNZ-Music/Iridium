# Messung 6 (Timbre-Seite, Drive) und Messung 7 (Effekte). Je zehn Abschnitte zu 20 Takten bei 120 BPM.
# Quellen: Modulationsrad, Velocity und Aftertouch. Bei drei Oszillatoren waehlt Rad oder Velocity, welcher zu hoeren ist.
s=open('/home/claude/mkqpat.py').read(); exec(s[:s.index("W=(1,'Waveform')")].replace('Osmia Messung','Osmia Messung 6'))
import mido, os, shutil, json
from mido import Message as M, MetaMessage as X
OFF=[(f'FX{i}{a}',0,b) for i in range(1,6) for a,b in (('Type','Off'),('Bypass','Active'))]+[('FXRouting',0,'5 serial'),('FXTotalDryWet',1,''),('MainCompression',0,''),('MainVolume',1,''),('UnisonoCount',0,'Off'),('AfterTouchAttack',0,''),('AfterTouchRelease',0,''),('AfterTouchDoPoly',0,'Mono AT'),('DigiFormerType',0,'Bypass')]
W,V,A=(14,'Wheel'),(33,'Velocity'),(17,'After Touch')
def mat(*r): return [x for i,(src,dst,amt) in enumerate(r,1) for x in ((f'MatrixOnOff{i}',1,'Active'),(f'MatrixSrc{i}',)+src,(f'MatrixDst{i}',0,dst),(f'MatrixAmount{i}',(amt+1)/2,''))]
def merge(*L):
    d={}
    for l in L:
        for n,v,h in l: d[n]=(v,h)
    return [(n,float(v),h) for n,(v,h) in d.items()]
SEL=[(W,'Osc1 Mix',-1),(V,'Osc1 Mix',-1),(W,'Osc2 Mix',1),(V,'Osc3 Mix',1)]
def osc(i,typ,hint,vol): return [(f'Osc{i}Type',typ,hint),(f'Osc{i}CoarsePitch',24,''),(f'Osc{i}FinePitch',.5,''),(f'Osc{i}Keytrack',.75,''),(f'Osc{i}Vol',vol,''),(f'Osc{i}Pan',.5,'')]
RD=dict(Color=(0,''),ColorMode=(0,'Peak Mod'),ColorSkew=(.25,''),Density=(.68,''),Timbre=(.32,''),Spread=(.5,''),SpreadMode=(0,'Stretch'),Noisy=(0,''),Modes=(1,''),HiCut=(.1,''),StereoWidth=(.25,''),F0Boost=(.15,''),Repeats=(0,'1'))
def reso(v,at):
    p=base(3,'Resonator')
    for i,o in enumerate(v,1): p+=osc(i,3,'Resonator',float(i==1))+[(f'Osc{i}Resonator{k}',)+x for k,x in {**RD,**o}.items()]
    return merge(p,byp,OFF,mat(*SEL,*[(A,f'RS{i} {d}',a) for i,(d,a) in enumerate(at,1)]))
WD=dict(Position=(0,''),Phase=(0,''),Spectrum=(.5,''),Noisy=(0,''),Brilliance=(0,''),Keytrack=(1,''),Travel=(.5,''),Table=(0,'Resonant '),Drive=(0,''),FXType=(3,'Drive'),Mode=(0,'Normal'),Limited=(1,'Limit'))
def wave(v,d):
    p=base(0,'Wavetable')
    for i,o in enumerate(v,1): p+=osc(i,0,'Wavetable',float(i==1))+[(f'Osc{i}Wavetable{k}',)+x for k,x in {**WD,**o}.items()]
    return merge(p,byp,OFF,mat(*SEL,*[(A,f'WT{i} {d}',1) for i in (1,2,3)]))
def fx(shape,vol,slots,par,*m): return merge(base(1,'Waveform'),[('Osc1WaveformShape',)+shape,('Osc1Vol',vol,'')],byp,OFF,[(f'FX{i}Type',)+t for i,t in enumerate(slots,1)],[(k,)+(v if isinstance(v,tuple) else (v,'')) for k,v in par.items()],mat(*m))
SAW,SIN,WHT=(0,'Sawtooth'),(1,'Sine'),(5,'White Noise')
T=[('Timbre',1)]*3; S6=[0,25,51,76,102,127]
# Schritt = (Takt, Note, Dauer in Takten, Rad, Velocity, Aftertouch)
pick=[(r,v,a) for r,v in ((0,1),(127,1),(0,127)) for a in S6]
sel=lambda n: [(i,n,.8,*x) for i,x in enumerate(pick)]
six=[('Reso Modi A',reso([dict(ColorMode=(1,'Sin Mod')),dict(ColorMode=(2,'Saw-Square')),dict(ColorMode=(3,'Sin-Saw'))],T),sel(48)),
 ('Reso Modulo Skew',reso([dict(ColorMode=(4,'Modulo')),dict(ColorSkew=(0,'')),dict(ColorSkew=(.5,''))],T),sel(48)),
 ('Reso Skew F0',reso([dict(ColorSkew=(.75,'')),dict(ColorSkew=(1,'')),dict(F0Boost=(0,''))],T),sel(48)),
 ('Reso F0 HiCut',reso([dict(F0Boost=(.5,'')),dict(F0Boost=(1,'')),dict(HiCut=(0,''))],T),sel(48)),
 ('Reso HiCut',reso([dict(HiCut=(.3,'')),dict(HiCut=(.6,'')),dict(HiCut=(1,''))],T),sel(48)),
 ('Reso Spread Exciter',reso([dict(Spread=(0,'')),dict(Spread=(0,''),SpreadMode=(1,'Stiffness')),dict()],[('Spread',.5),('Spread',1),('Exciter',1)]),sel(48)),
 ('Reso Q Curve',reso([dict(Timbre=(x,''),Density=(.4,'')) for x in (0,.66,1)],[('Q',.4)]*3),sel(48)),
 ('WT Brilliance',wave([dict(),dict(Spectrum=(.75,'')),dict(Spectrum=(.75,''),Keytrack=(0,''))],'Brilliance'),sel(48)),
 ('WT FX',wave([dict(FXType=(3,'Drive')),dict(FXType=(1,'Reduce')),dict(FXType=(2,'Truncate'))],'FX'),sel(48)),
 ('Drive',merge(fx(SAW,1,[(8,'Drive')],dict(DriveType=(0,'PNP'),DriveAmount=0,DriveDryWet=1,DriveGain=.5),(W,'Drive Amount',1),(A,'Drive Gain',.25)),[('AmpVeloAmount',1,'')]),[(i/2,36,.42,r,v,a) for i,(a,v,r) in enumerate((a,v,r) for a in (0,127) for v in (127,90,64) for r in S6)])]
eq=lambda a: dict(EqMasterGain=1,EqFreqShift=.5,EqOverallGain=.5,**{f'Eq{b}OnOff':(1,'On') for b in ('Low','Mid','Mid2','High')},**a)
eqs=[(i,24,.8,r,100,0) for i,r in enumerate((127,64,0))]+[(i+3,24,.8,0,100,a) for i,a in enumerate(range(16,128,16))]+[(10,24,.8,0,100,127)]
swp=[(0,3,0,1,0),(2,3,0,64,0),(4,3,0,100,0),(6,3,64,1,0),(8,3,127,1,0),(10,3,127,1,32),(12,3,127,1,64),(14,3,127,1,95),(16,3,127,1,127)]
mv=lambda n: [(b,n,1.8,r,v,a) for b,_,r,v,a in swp]
sev=[('EQ A',fx(SAW,.35,[(7,'EQ')],eq(dict(EqLowFreq=.3,EqLowGain=.85,EqMidFreq=.45,EqMidGain=.8,EqMidQ=.5,EqMid2Freq=.65,EqMid2Gain=.2,EqMid2Q=.7,EqHighFreq=.85,EqHighGain=.25)),(W,'EQ DryWet',-1),(A,'EQ FreqShift',.5)),eqs),
 ('EQ B',fx(SAW,.35,[(7,'EQ')],eq(dict(EqLowFreq=.6,EqLowGain=.25,EqMidFreq=.2,EqMidGain=.95,EqMidQ=.2,EqMid2Freq=.8,EqMid2Gain=.7,EqMid2Q=.9,EqHighFreq=.5,EqHighGain=.65)),(W,'EQ DryWet',-1),(A,'EQ FreqShift',-.5)),eqs),
 ('Delay Zeit',fx(SAW,.7,[(5,'Delay')],dict(DelayDryWet=.5,DelayDelayL=0,DelayDelayR=0,DelayFeed=0,DelayXPan=0,DelayHiCut=0,DelayLowCut=0,DelaySync=(0,'Off'),DelayDecouple=0,DelayLink=(0,'Off')),(W,'Delay Time L',1),(A,'Delay Time R',1)),
   [(i,48+i,1/64,r,100,a) for i,(r,a) in enumerate([(0,0),(4,0),(8,0),(16,0),(24,0),(32,0),(48,0),(64,0),(0,8),(0,24),(0,48),(0,64),(80,80),(96,96),(127,127)])]),
 ('Delay Feedback',fx(SAW,.7,[(5,'Delay')],dict(DelayDryWet=1,DelayDelayL=.12,DelayDelayR=.12,DelayFeed=0,DelayXPan=0,DelayHiCut=.5,DelayLowCut=.3,DelaySync=(0,'Off'),DelayDecouple=0,DelayLink=(1,'On')),(W,'Delay Feedback',1),(A,'Delay DryWet',-1)),
   [(i,48,1/64,0,100,a) for i,a in enumerate((0,32,64,95,127))]+[(5,48,1/64,32,100,0),(6,48,1/64,64,100,0),(8,48,1/64,95,100,0),(11,48,1/64,114,100,0)]),
 ('Reverb',fx(WHT,.5,[(6,'Reverb')],dict(ReverbGain=.5,ReverbTime=0,ReverbColor=0,ReverbPredelay=.1,ReverbModRate=0,ReverbModDepth=0,ReverbXFade=.5),(W,'Reverb Time',1),(A,'Reverb Color',1)),
   [(2*i,60,1/32,r,100,64) for i,r in enumerate((0,32,64,90,110))]+[(10+2*i,60,1/32,64,100,a) for i,a in enumerate((0,32,96,127))]),
 ('Phaser A',fx(SAW,.35,[(2,'Phaser')],dict(PhaserDryWet=.5,PhaserDepth=0,PhaserSpeed=.15,PhaserFeedback=.5,PhaserFreq=.5,PhaserQ=.5,PhaserPhase=0,PhaserShape=(0,'Triangle'),PhaserStages=(1,'4'),PhaserModel=(0,'Nave')),(W,'Phaser Depth',1),(V,'Phaser Feedback',.45),(A,'Phaser Speed',.85)),mv(36)),
 ('Phaser B',fx(SAW,.35,[(2,'Phaser')],dict(PhaserDryWet=.5,PhaserDepth=0,PhaserSpeed=.3,PhaserFeedback=.5,PhaserFreq=.25,PhaserQ=.8,PhaserPhase=1,PhaserShape=(1,'Sine'),PhaserStages=(2,'8'),PhaserModel=(1,'PPG')),(W,'Phaser Depth',1),(V,'Phaser Feedback',.45),(A,'Phaser Spread',-.8)),mv(36)),
 ('Flanger',fx(SAW,.35,[(4,'Flanger')],dict(FlangerDryWet=.5,FlangerDepth=0,FlangerSpeed=.15,FlangerFeedback=.5,FlangerCenter=.3,FlangerPhase=.5,FlangerShape=(0,'Triangle')),(W,'Flanger Depth',1),(V,'Flanger Feedback',.45),(A,'Flanger Speed',.85)),mv(36)),
 ('Chorus',fx(SIN,.5,[(3,'Chorus')],dict(ChorusDryWet=1,ChorusDepth=0,ChorusSpeed=.15,ChorusPhase=.5,ChorusDelay=.3,ChorusFeedback=.5,ChorusStages=(0,'2'),ChorusShape=(1,'Sine'),ChorusHighCut=0,ChorusLowCut=0),(W,'Chorus Depth',1),(V,'Chorus DryWet',-.5),(A,'Chorus Speed',.85)),
   [(0,96,.8,0,1,0),(1,96,1/64,0,127,0),(2,96,1.8,42,1,0),(4,96,1.8,85,1,0),(6,96,1.8,127,1,0),(8,96,1.8,127,1,32),(10,96,1.8,127,1,64),(12,96,1.8,127,1,95),(14,96,1.8,127,1,127)]),
 ('Compressor Tremolo',fx(SAW,.8,[(9,'Compressor'),(1,'Tremolo')],dict(CompressorThreshold=1,CompressorRatio=.35,CompressorInputGain=.5,CompressorOutputGain=.5,CompressorAttack=0,CompressorRelease=.2,CompressorAutoGain=(0,'Off'),CompressorLookAhead=0,TremoloDepth=0,TremoloSpeed=0,TremoloPhaseDiff=.5,TremoloSync=(0,'Off'),TremoloShape=(0,'Sine'),TremoloSmooth=0),(W,'Compress Thresh',-1),(A,'Tremolo Depth',1),(V,'Tremolo Speed',1)),
   [(i,48,.8,r,1,0) for i,r in enumerate((0,16,32,48,64,80,96,112,127))]+[(9+1.5*i,48,1.3,0,v,127) for i,v in enumerate((1,32,64,95,127))]+[(16.5,48,1.2,0,64,64)])]
Q=480;BAR=4*Q; LEAD=1/8   # Regler stehen 250 ms vor der Note
plan={}
def build(no,L,prog):
    D=f'Iridium-Messpresets-{no}'; shutil.rmtree(D,ignore_errors=True); os.mkdir(D); ev=[]; add=lambda b,o,m: ev.append((round(b*BAR),o,m)); plan[no]=[]
    for s,(n,p,st) in enumerate(L):
        nm=f'M{no}-{s+1:02d} {n}'; assert len(nm)<32 and all(len(x[0])<32 and len(x[2])<32 and (0<=x[1]<=127) for x in p); b=patch(nm,p); assert len(b)==512+68*len(p); open(f'{D}/{nm}.qpat','wb').write(b)
        o=20*s; end=0
        if s: add(o-2,1,M('program_change',program=prog+s))
        lead=1/16 if n=='Drive' else LEAD
        for at,note,dur,r,v,a in st:
            assert at>=end-1e-9; t=o+at+lead; end=at+lead+dur
            add(t-lead,1,M('control_change',control=1,value=r)); add(t-lead,1,M('aftertouch',value=a)); add(t,2,M('note_on',note=note,velocity=v)); add(t+dur,0,M('note_off',note=note,velocity=0)); plan[no].append((s+1,round(t*2,5),dur*2,note,r,v,a))
        assert end<=17.985,(n,end); add(o+17.99,1,M('control_change',control=1,value=0)); add(o+17.99,1,M('aftertouch',value=0))
    f=mido.MidiFile(type=1,ticks_per_beat=Q); t=mido.MidiTrack([X('track_name',name='Marker'),X('set_tempo',tempo=500000),X('time_signature',numerator=4,denominator=4)]); l=0
    for s,x in enumerate(L): t.append(X('marker',text=f'{s+1} {x[0]}',time=20*s*BAR-l)); l=20*s*BAR
    f.tracks.append(t); t=mido.MidiTrack([X('track_name',name=f'Iridium Messung {no}')]); l=0
    for a,_,m in sorted(ev,key=lambda e:(e[0],e[1])): t.append(m.copy(time=a-l)); l=a
    t.append(X('end_of_track',time=200*BAR-l)); f.tracks.append(t); fn=f'Iridium-Messung-{no}.mid'; f.save(fn)
    on=set();now=0;c=0;g=mido.MidiFile(fn)
    for m in g.tracks[1]:
        now+=m.time
        if m.type=='note_on': assert not on; on.add(m.note); c+=1
        elif m.type=='note_off': on.remove(m.note)
        elif m.type=='program_change': assert not on; print('Takt',now//BAR+1,'Prog',m.program+1,end='; ')
    print('\n',fn,g.length,'s Noten',c,'offen',on)
build(6,six,100); build(7,sev,110); json.dump(plan,open('mess67.json','w'))

import math
#!/usr/bin/env python3
"""Werksklaenge von Osmia. Erzeugt Source/Presets.h:  python3 Tests/klaenge.py
Lautheit: Tests/pegel.txt enthaelt je Klang den gemessenen Ausgleich in dB (Tests/pegel.sh)."""
import os
from math import log
H=os.path.dirname(os.path.abspath(__file__))
SRC={'-':0,'l1':1,'l2':2,'l3':3,'l4':4,'l5':5,'l6':6,'fe1':7,'fe2':8,'e1':9,'e2':10,'e3':11,'amp':12,'vel':13,'whl':14,'at':15,'key':16,'rnd':17}
DST={'cut1':25,'res1':26,'cut2':27,'res2':28,'dfa':29,'dfc':30,'pit':31,'vca':32}
for o in range(3):
    for i,n in enumerate(['p','0','1','2','3','4','lvl','pan']): DST[f'o{o+1}{n}']=1+8*o+i
TAB={'pulse':0,'peak':1,'vowel':2,'glass':3,'sync':4,'shard':5,'fold':6,'draw':7}
SH={n:(i+.5)/8 for i,n in enumerate(['saw','sine','tri','sqr','pink','white','ping','geiger'])}; SH['saw']=0
RAT=[.5,1,1.5,2,3,3.5,4,5,6,7,9,11]; LS={'sine':0,'tri':1,'sqr':2,'down':3,'up':4,'sh':5}
FT={n:i for i,n in enumerate([k+q+s for k in('lp','hp','bp') for q in('','sat','dirty') for s in('12','24')])}
DF={n:i for i,n in enumerate(['off','drive','gain','comb+','comb-','bits','ring','lp12','lp24','hp12','hp24','bp12','bp24','no12','no24'])}
LK={n:i for i,n in enumerate(['single','boost','twin','esc','opp','endless','indep','linked'])}
def _o(mode,mac,lvl,semi,fine,spr,pan,dest,**k): return dict(mode=mode,**{f'm{i}':v for i,v in enumerate(mac)},lvl=lvl,semi=semi,fine=fine,spr=spr,pan=pan,dest=dest,**k)
def _sp(x): w=2*x-1; return .5+.5*(1 if w>0 else -1)*(abs(w)/2)**(1/3) if abs(w)>1e-6 else .5      # alte Spectrum-Stellung auf das gemessene Gesetz umrechnen
def _wd(m): return m if m<.02 else min(1,max(.05,.4+.2*math.log((1+14*m*m)/3.17)/1.526))      # alter FX-Drive auf die gemessene Kurve
def WT(t,pos=0,lvl=.85,semi=0,fine=0,spec=.5,fx=0,noisy=0,trav=.5,uni=1,det=.35,spr=.6,bend=0,pan=0,dest=0): return _o(0,[pos,_sp(spec),_wd(fx),noisy,trav],lvl,semi,fine,spr,pan,dest,table=TAB[t],uni=uni,det=det,warp=bend)
def WF(s,lvl=.85,semi=0,fine=0,n=1,det=.4,warp=.5,sync=1,spr=.6,pan=0,dest=0): return _o(1,[SH[s],(n-1)/7,warp,det,(sync-1)/7],lvl,semi,fine,spr,pan,dest)
def PT(pos=.3,lvl=.85,semi=0,fine=0,n=8,len=.7,spread=.1,trav=.5,jit=.3,spr=1,pan=0,dest=0): return _o(2,[pos,(n-1)/7,len,spread,trav],lvl,semi,fine,spr,pan,dest,warp=jit)
def RS(tm=.5,lvl=.9,semi=0,fine=0,rep=1,exc=0,spread=.5,q=.68,spr=.6,pan=0,dest=0): return _o(3,[tm,(rep-1)/15.99+(.001 if rep>1 else 0),exc,spread,q],lvl,semi,fine,spr,pan,dest,skew=.1)
def KN(tm=.3,r=1,lvl=.85,semi=0,fine=0,fb=0,d2=0,r2=1,uni=1,det=.35,spr=.6,pan=0,dest=0): return _o(4,[tm,0,fb,d2,0],lvl,semi,fine,spr,pan,dest,uni=uni,det=det,tpl=2,k2_rat=r,k3_rat=r2,alt=1)   # ein Traeger, zwei Modulatoren
KTPL={n:i for i,n in enumerate(['eigen','simple','double','stack','bell','epiano','add','ring','am','true','wtfm','noise'])}
def KP(tpl,knobs,lvl=.8,semi=0,fine=0,uni=1,det=.3,spr=.6,pan=0,dest=0,**k): return _o(4,list(knobs),lvl,semi,fine,spr,pan,dest,uni=uni,det=det,tpl=KTPL[tpl],**k)
KY=[1.992,1.992,1.992,1.992,1.992,1.992,1.981,1.954,1.883,1.727,1.445,1.049,.621,.273,.077,.0125,.001]
def weg(r,modell=None):
    k=.0015+2*(1-max(0,min(1,r)))**3.75
    if modell and modell!='svf': return max(0,1-(k/2)**(1/dict(largo=2,nave=3.69,ppg=3.54,quantum=2.53)[modell]))      # jedes Filtermodell hat seine eigene Kennlinie
    for i in range(5,16):
        if KY[i]>=k>=KY[i+1]: return (i+(log(KY[i])-log(k))/(log(KY[i])-log(KY[i+1])))/16
    return 0
NEU18=False      # fuer Klaenge in den Gesetzen ab 0.18
NEU17=False      # erst ab klaenge3.py sind die Effektregler in den gemessenen Gesetzen notiert, aeltere werden umgerechnet wie in Engine.h (oldEffects)
def _rt(x):
    X=[0,.252,.504,.709,.866,1]; T=[.565,1.06,2.06,3.91,8.8,24]; i=0
    while i<4 and x>X[i+1]: i+=1
    return T[i]*(T[i+1]/T[i])**max(0,min(1,(x-X[i])/(X[i+1]-X[i])))
def _ors(s):
    t=.1521/-math.log10(.7+.285*s); a,b=0,1
    for _ in range(20):
        m=(a+b)/2
        if _rt(m)<t: a=m
        else: b=m
    return a
def fx17(v):
    mix=lambda r:2/math.pi*math.atan(r); fade=lambda m:1 if m>.999 else mix(m/(1-m))
    for k,d,f in(('cho',0,lambda x:mix(.8*x)),('ch_dp',.4,lambda x:(x/2.1)**(1/3)),('dm',0,mix),('dl_lo',0,lambda x:0 if x<.001 else math.sqrt(20*2**(6*x)/7000)),('dl_hi',0,lambda x:0 if x<.001 else (math.sqrt(.1764+36.8*max(0,14.05-math.log2(18000*2**(-6*x))))-.42)/18.4),('rs',.6,_ors),('rv_co',0,lambda x:-.65+.35*x if x<=0 else -.65+1.4*x),('tr_dp',.6,lambda x:1-math.sqrt(max(0,1-x))),('ph_mx',.5,fade),('fl_mx',.5,fade)): v[k]=round(f(v.get(k,d)),4)
def fx18(v):     # wie before18 in Engine.h: Kompressor, Flanger-Tiefe, Low Cut, Hall-Gain
    on={int(v.get(f'fx{k}',d)) for k,d in((1,3),(2,5),(3,6),(4,0),(5,0))}
    if 8 in on:
        t=v.get('co_th',-20); n=min(0,max(-45,t+9.96)); r=1-1/v.get('co_ra',3); v['co_th']=round(n,2)
        if v.get('co_au',1)>.5: v['co_out']=round(v.get('co_out',0)+(n-.6*t+1.5)*r,2)
    if 2 in on: c,d=v.get('fl_dl',2.5),v.get('fl_dp',.7); v['fl_dl']=round(max(.1,c*(1-.95*d)),3); v['fl_dp']=round((1.9*c*d/31.6)**.25,3)
    if v.get('dl_lo',0)>0: v['dl_lo']=round((.28*v['dl_lo']**2)**(1/3),3)
    m=v.get('rm',.15); x=v.get('rs',.6)*4; i=min(3,int(x)); D=(1,-1,-5.5,-6.5,-6.5); v['rm']=round(min(.97,math.sqrt(m/(1-.4*m)/3.16/10**((D[i]+(x-i)*(D[i+1]-D[i]))/20))),3)
    for k in'12':
        if v.get('fmod'+k,0)==1: v['cut'+k]=round(min(19912,13.4543*v.get('cut'+k,19912)),1)
    for i in(1,2,3):
        if v.get(f'osc{i}_mode')==1 and v.get(f'osc{i}_lvl',0)>0:
            z=int(v.get(f'osc{i}_m0',0)*8)
            if z in(4,5): v[f'osc{i}_lvl']=round(min(1,v[f'osc{i}_lvl']*(1.41421 if z==4 else .9177)),3)
ALL=[]
FERTIG={'Peak Bass','Sync Lead','Kernel Keys','Glass Horizon','Particle Cloud','Struck Metal','Wide Saws','Shard Sequence','Twin Peaks Pad','Comb Strings'}
def P(cat,name,osc,f=('lp24',19912,.0,0,.3),fe=None,a=(.005,.6,.8,.3,.65),m='',l={},fx='',mono=0,modell=None,f2=None,df=None,e={},**x):
    """osc Liste, f (Typ,Cutoff,Reso,EnvAmount,Keytrack), fe (A,D,S,R,Velo), a (A,D,S,R,Velo), m 'quelle>ziel:staerke ...', l {n:(form,hz,fade)}, fx 'cho dm dt df rs rm', e {1..3:(A,D,S,R)}"""
    v={}
    for i,o in enumerate(osc): v.update({f'osc{i+1}_{k}':z for k,z in o.items()})
    if len(osc) and 'osc1_lvl' not in v: v['osc1_lvl']=.85
    v.update(type1=FT[f[0]],cut1=f[1],res1=f[2],env1_m=f[3],key1=f[4],type2=1,key2=f[4])
    if modell: v.update(fmod1=['svf','largo','nave','ppg','quantum'].index(modell))
    if fe: v.update(dict(zip(['env1_a','env1_d','env1_s','env1_r','env1_v'],fe)))
    if f2: v.update(link=LK[f2[0]],type2=FT[f2[1]]); v.update(dict(zip(['cut2','res2','env2_m'],f2[2:])))
    v.update(dict(zip(['env0_a','env0_d','env0_s','env0_r','env0_v'],a)))
    if df: v.update(dftype=DF[df[0]],dfamt=df[1],dfcol=df[2])      # Former in alter Notation, Umrechnung unten
    for n,q in l.items(): v.update({f'lfo{n}_sh':LS[q[0]],f'lfo{n}_rt':q[1],f'lfo{n}_fd':q[2] if len(q)>2 else 0}); 
    for n,q in e.items(): v.update(dict(zip([f'env{n+2}_{z}' for z in 'adsr'],q)))
    ms=[z.replace(':','>').split('>') for z in m.split()]
    if not any(s=='whl' for s,_,_ in ms): ms.append(['whl','cut1','.22'] if f[1]<9000 else ['whl','o10','.3'])
    for i,(s,d,z) in enumerate(ms): v.update({f'mod{i+1}_src':SRC[s],f'mod{i+1}_dst':DST[d],f'mod{i+1}_amt':float(z)})
    fxv=dict(cho=0,dm=0,dt=.38,df=.35,rs=.6,rm=.15); it=fx.split(); fxv.update({it[i]:float(it[i+1]) for i in range(0,len(it),2)}); v.update(fxv)
    v.update(voice=mono,pbr=2,**x)
    # Die gemessene Huellkurve laeuft exponentiell: nach einem Zehntel der eingestellten Zeit ist der halbe Weg geschafft.
    # Damit die oben notierten Zeiten so lang klingen, wie sie gemeint sind, werden sie je Klangart gestreckt.
    if name not in FERTIG:
        def mal(k,z,hi):
            if k in v: v[k]=round(min(hi,v[k]*z),4)
        soft=cat in('Pad','Atmo'); long_=cat in('Keys','Bells')
        mal('env0_a',2.5 if soft else 2 if cat=='Strings' else 1,10); mal('env0_r',1.7 if soft or long_ else 1.4 if cat in('Pluck','Strings') else 1,15)
        mal('env0_d',2.5 if long_ else 1.7 if cat=='Pluck' else 1,15)
        if cat not in('Motion','Drums & FX'):
            mal('env1_a',2.5 if soft else 1,10); mal('env1_d',2,15)
            for i in(3,4,5): mal(f'env{i}_d',1.8,15)
    # Alte Notation des Kernels (Timbre quadratisch) auf den gemessenen linearen FM-Hub umrechnen, Modulationen inbegriffen
    for i in range(1,len(osc)+1):
        if not v.pop(f'osc{i}_alt',0): continue
        for q,g in((0,lambda x:.716*x*x),(2,lambda x:.127*x),(3,lambda x:.398*x*x)):
            old=v[f'osc{i}_m{q}']
            for n in range(1,9):
                if v.get(f'mod{n}_dst')==DST[f'o{i}{q}']: a=v[f'mod{n}_amt']; v[f'mod{n}_amt']=round(g(max(0,old+a))-g(old),4)
            v[f'osc{i}_m{q}']=round(g(old),4)
    # Digital Former: Amount und Color von der frueheren Schaetzung auf die gemessenen Regelwege (Messung 5) umrechnen, Modulationen inbegriffen
    if df:
        t=df[0]; cl=lambda x:max(0,min(1,x)); lg=lambda f,o:cl(log(f/8.1758,2)/o)
        am={'drive':lambda a:cl(.2+.2*log((1+24*a*a)/.87)/log(3.7)),'gain':lambda a:cl(((a-.5)*2.4+2)/6),'comb+':lambda a:lg(30*150**a,127/12),'comb-':lambda a:lg(30*150**a,127/12),'bits':lambda a:cl((2**-(15-14*a)/.834)**.5),'ring':lambda a:lg(10*600**a,11.25)}.get(t,lambda a:lg(20*1000**a,11.25))
        co={'bits':lambda c:1-(1+63*c*c)**-.25}.get(t,(lambda c:1-(1-weg(c))**.5) if t[:2] in('lp','hp','bp','no') else (lambda c:c))
        for n in range(1,9):
            for d,q,o in((29,am,df[1]),(30,co,df[2])):
                if v.get(f'mod{n}_dst')==d: z=v[f'mod{n}_amt']; v[f'mod{n}_amt']=round(q(cl(o+z))-q(o),4)
        v['dfamt'],v['dfcol']=am(df[1]),co(df[2])
    # Resonance ist oben als Guete notiert (Kennlinie vor Messung 3); hier wird sie auf den gemessenen Reglerweg umgerechnet
    neu={'res1':v['res1'],**({'res2':v['res2']} if 'res2' in v else {})}
    for i in range(1,9):
        t=v.get(f'mod{i}_dst')
        if t in(26,28): r=v['res1' if t==26 else 'res2']; v[f'mod{i}_amt']=weg(r+v[f'mod{i}_amt'],modell)-weg(r,modell)
    for q,r in neu.items(): v[q]=1-(1-weg(r,modell if q=='res1' else None))**.5
    if cat=='Bass':                                    # auf tiefen Tasten soll der Grundton hoerbar sein, nicht eine Oktave darunter
        for i in range(len(osc)): v[f'osc{i+1}_semi']+=12
    if not NEU17: fx17(v)
    if not NEU18: fx18(v)
    ALL.append((cat,name,v))
MONO=dict(mono=1)

# ---------------------------------------------------------------- Bass
B='Bass'
P(B,'Peak Bass',[WT('peak',.2,.95,-12),WF('saw',.7,-12,warp=.35)],('lp24',320,.35,.31,.3),(.001,.28,0,.2),(.002,1,.77,.12,.65),'fe1>o10:.4',drv=.4,glide=.06,fx='rm 0',**MONO)
P(B,'Deep Tenant',[WF('sine',.95,-12),WF('tri',.4,0)],('lp24',700,.1,.1,.3),(.001,.3,0,.2),(.003,2,.9,.12,.4),fx='rm 0',**MONO)
P(B,'Clay Foundation',[WF('saw',.8,-12),WF('sqr',.7,-12,-7),WF('sine',.8,-24)],('lpsat24',240,.3,.3,.3),(.001,.45,.1,.2,.1),(.002,1.2,.8,.12,.5),fx='rm 0',**MONO)
P(B,'Rubber Hive',[WF('sqr',.85,-12,warp=.35)],('lp24',180,.45,.36,.4),(.001,.22,.05,.15,.12),(.002,.9,.6,.1,.5),'vel>res1:.1',fx='rm 0',glide=.03,**MONO)
P(B,'Acid Nectar',[WF('saw',.9,-12)],('lpsat24',210,.52,.32,.2),(.001,.3,0,.2,.16),(.002,1,.75,.08,.3),'vel>res1:.08 whl>cut1:.3',fx='dm .12 dt .28 df .3 rm .05',glide=.05,**MONO)
P(B,'Reese Swarm',[WF('saw',.8,-12,n=3,det=.45),WF('saw',.7,-12,9,n=2,det=.5)],('lp24',520,.15,0,.2),None,(.01,1,1,.18,.3),'l1>cut1:.09',{1:('sine',.18)},'cho .2 rm 0',df=('no24',.45,.3),**MONO)
P(B,'Split Timber',[KN(.32,1,.9,-12,fb=.25),WF('sine',.7,-24)],('lp24',1500,.1,.2,.3),(.001,.3,0,.2,.15),(.002,1.4,.55,.15,.6),'e1>o10:.3',e={1:(.001,.35,0,.2)},fx='rm .04',**MONO)
P(B,'Solid Kernel',[KN(.28,2,.9,-12),KN(.15,1,.6,-24)],('lp24',3500,0,.15,.3),(.001,.25,0,.2),(.002,1.2,.6,.14,.7),'e1>o10:.4 vel>o10:.15',e={1:(.001,.28,0,.2)},fx='rm .03',**MONO)
P(B,'Picked Low',[WF('saw',.7,-12,warp=.8),RS(.4,.7,-12,exc=.1,q=.6)],('lp24',600,.2,.3,.3),(.001,.35,.05,.2,.12),(.001,1.6,.5,.15,.7),fx='rm .05')
P(B,'Hollow Reed Bass',[WF('sqr',.85,-12,warp=.5),WF('sqr',.45,0,4,warp=.3)],('lp24',420,.2,.18,.3),(.001,.5,.2,.2,.1),(.004,1.5,.8,.12,.5),'l1>o12:.12',{1:('tri',.6)},'rm 0',**MONO)
P(B,'Fold Under',[WT('fold',.15,.9,-12),WF('sine',.8,-24)],('lp24',1200,.15,.1,.3),(.001,.4,.1,.2,.1),(.002,1.4,.85,.12,.5),'e1>o10:.5 whl>o10:.4',e={1:(.001,.5,.1,.2)},fx='rm 0',**MONO)
P(B,'Slow Wobble',[WF('saw',.85,-12,n=2,det=.3),WF('sqr',.6,-12)],('lpsat24',340,.4,0,.2),None,(.003,1,1,.12,.2),'l1>cut1:.2 whl>res1:.15',{1:('sine',3)},'rm 0',**MONO)
P(B,'Dirt Digger',[WF('saw',.85,-12),WF('saw',.6,0,5)],('lpdirty24',300,.3,.28,.2),(.001,.35,.1,.2,.1),(.002,1,.8,.1,.4),fx='rm 0',**MONO)
P(B,'Vowel Bass',[WT('vowel',.2,.9,-12),WF('sine',.6,-24)],('lp24',1800,.1,.1,.3),(.001,.4,.2,.2),(.003,1.2,.85,.12,.5),'e1>o10:.45 vel>o10:.2',e={1:(.02,.4,.1,.2)},fx='rm .03',**MONO)
P(B,'Sync Digger',[WF('saw',.85,-12,sync=1.6),WF('sine',.7,-24)],('lp24',2200,.15,.15,.3),(.001,.3,.1,.2,.1),(.002,1,.8,.1,.5),'e1>o14:.3',e={1:(.001,.35,0,.2)},fx='rm 0',**MONO)
P(B,'Dub Weight',[WF('sine',.95,-24),WF('sine',.5,-12,warp=.35)],('lp24',400,.1,0,.2),None,(.006,1,1,.2,.2),fx='dm .1 dt .45 df .45 rm .08',glide=.08,**MONO)
P(B,'Pulse Runner',[WT('pulse',.3,.85,-12),WT('pulse',.6,.6,-12,7)],('lp24',380,.38,.33,.3),(.001,.2,0,.15,.12),(.001,.5,.3,.1,.5),'l1>o10:.25',{1:('tri',.35)},'rm .04')
P(B,'Digital Clay',[WT('shard',.2,.8,-12,bend=.2),WF('sine',.8,-24)],('lp12',900,.25,.25,.3),(.001,.25,0,.2,.15),(.002,1,.6,.12,.6),'e1>o10:.35',e={1:(.001,.3,0,.2)},fx='rm .04',df=('bits',.35,.12),**MONO)
P(B,'Organ Pedal',[WT('draw',.15,.9,-12),WF('sine',.6,-24)],('lp12',1600,0,0,.2),None,(.006,1,1,.08,0),fx='cho .15 rm .1')
P(B,'Growl Cell',[KN(.4,.5,.85,-12,fb=.45),WF('saw',.5,-12)],('lp24',900,.3,.15,.2),(.001,.5,.3,.2,.1),(.004,1,.95,.12,.3),'l1>o10:.18 whl>o12:.3 l1>cut1:.05',{1:('tri',5.2,.4)},'rm 0',drv=.3,**MONO)

# ---------------------------------------------------------------- Lead
L='Lead'; VIB='l6>pit:.07 '; V={6:('sine',5.3,.8)}
P(L,'Sync Lead',[WF('saw',.85,0,sync=2.05,n=3,det=.3),WF('sqr',.63,-12)],('lp24',7000,.1,0,.3),None,(.004,1,.9,.3,.5),'e1>o14:.4 whl>o14:.3 '+VIB,V,'dm .25 rm .2',e={1:(.001,.9,.2,.3)},glide=.08,**MONO)
P(L,'Solo Mason',[WF('saw',.85,0,n=2,det=.25),WF('saw',.6,-12)],('lpsat24',1600,.25,.18,.4),(.001,.7,.35,.3,.1),(.005,1,.95,.25,.4),VIB+'at>cut1:.15',V,'dm .22 dt .36 rm .18',glide=.07,**MONO)
P(L,'Whistle Bee',[WF('sine',.9,12),WF('pink',.18,0,warp=.9)],('lp24',6000,0,0,.4),None,(.05,1,1,.25,.3),'l6>pit:.09 whl>o2lvl:.25',{6:('sine',5.6,.6)},'dm .25 dt .42 rm .3',glide=.12,**MONO)
P(L,'Square Dancer',[WF('sqr',.85,warp=.45),WF('sqr',.5,12,5,warp=.3)],('lp24',2600,.2,.12,.4),(.001,.5,.3,.3,.1),(.004,1,.9,.2,.4),VIB+'l1>o12:.15',{**V,1:('tri',.7)},'dm .25 dt .3 rm .12',glide=.06,**MONO)
P(L,'Detune Colony',[WF('saw',.85,0,n=7,det=.45,spr=.9),WF('saw',.6,-12,n=5,det=.4,spr=.9)],('lp24',6500,.1,.08,.3),(.001,.6,.4,.3),(.006,1,.95,.35,.3),'at>cut1:.15',{},'dm .22 dt .375 rm .25')
P(L,'Glass Solo',[WT('glass',.3,.85,0,uni=2,det=.25),WF('sine',.6,0)],('lp24',5000,.1,.1,.4),(.001,.8,.4,.3,.1),(.01,1,.9,.4,.5),'e1>o10:.3 '+VIB,V,'cho .2 dm .25 rm .3',e={1:(.01,1.2,.2,.3)},glide=.05,**MONO)
P(L,'FM Trumpeter',[KN(.34,1,.85),KN(.2,1,.5,0,6)],('lp24',7000,0,0,.3),None,(.03,1,.95,.2,.5),'e1>o10:.25 vel>o10:.15 whl>o10:.2 '+VIB,V,'dm .18 rm .22',e={1:(.06,.8,.5,.2)},**MONO)
P(L,'Screamer Cell',[WF('saw',.85),WF('saw',.8,7,4)],('lpdirty24',2400,.42,.12,.3),(.001,.6,.3,.3,.1),(.004,1,1,.2,.2),VIB+'whl>res1:.12',V,'dm .28 dt .34 df .42 rm .2',glide=.09,**MONO)
P(L,'Fold Singer',[WT('fold',.2,.85),WF('tri',.6,-12)],('lp24',4500,.15,0,.3),None,(.01,1,.95,.3,.3),'e1>o10:.4 whl>o10:.45 '+VIB,V,'dm .22 rm .2',e={1:(.02,1,.3,.3)},glide=.06,**MONO)
P(L,'Soft Pilot',[WF('tri',.9),WF('sine',.5,12)],('lp24',3000,.05,.05,.4),(.01,1,.5,.3),(.02,1,.95,.3,.5),VIB,V,'cho .15 dm .3 dt .45 rm .3',glide=.1,**MONO)
P(L,'Fifth Avenue Bee',[WF('saw',.8,0,n=2,det=.3),WF('saw',.7,7,-4),WF('sqr',.5,-12)],('lp24',2800,.25,.15,.3),(.001,.5,.3,.3,.1),(.004,1,.9,.25,.4),'whl>cut1:.25',{},'dm .25 dt .28 rm .15',glide=.04,**MONO)
P(L,'Vocal Drone Lead',[WT('vowel',.35,.9,uni=2,det=.2),WF('saw',.3,-12)],('lp24',5200,.1,0,.3),None,(.04,1,1,.3,.3),'l2>o10:.15 whl>o10:.4 '+VIB,{**V,2:('sine',.22)},'cho .25 dm .2 rm .3',glide=.08,**MONO)
P(L,'Bit Pilot',[WF('sqr',.85,warp=.25),WF('tri',.6,12)],('lp12',9000,0,0,.2),None,(.001,1,.95,.1,.2),'l6>pit:.08',{6:('sqr',6,.5)},'dm .22 dt .25 df .4 rm .05',df=('bits',.6,.25),**MONO)
P(L,'Ring Fighter',[WF('saw',.7),WF('sine',.3,19)],('lp24',5500,.15,.1,.3),(.001,.6,.3,.3),(.004,1,.9,.25,.3),'e1>o2p:.35 whl>cut1:.2',{},'dm .25 rm .18',e={1:(.001,.5,0,.2)},ring12=.6,glide=.05,**MONO)
P(L,'Warm Theremin',[WF('sine',.95,warp=.42)],('lp24',3500,0,0,.4),None,(.08,1,1,.3,.2),'l6>pit:.1',{6:('sine',5.8,.3)},'dm .2 dt .48 rm .35',glide=.25,**MONO)
P(L,'Poly Spark',[WF('saw',.8,n=2,det=.3),WF('sqr',.55,12,warp=.3)],('lp24',1900,.3,.25,.4),(.001,.45,.1,.3,.12),(.002,1.2,.7,.3,.6),fx='cho .2 dm .2 dt .3 rm .18')

# ---------------------------------------------------------------- Pad
D='Pad'
P(D,'Glass Horizon',[WT('glass',.25,.84,uni=4,det=.45),WT('vowel',.4,.71,-12,uni=2)],('lp24',2600,.1,0,.3),None,(1.2,3,.89,2.8),'l1>o10:.3 l1>o20:-.35',{1:('sine',.09)},'cho .4 rs .85 rm .45')
P(D,'Twin Peaks Pad',[WF('saw',.74,n=5.2,det=.45,spr=1)],('lp24',1100,.5,0,.3),None,(.7,2,.9,2),'l2>cut1:.1',{2:('sine',.13)},'cho .3 rm .4',f2=('twin','lp24'))
P(D,'Wide Saws',[WF('saw',.85,n=8,det=.5,spr=1),WF('saw',.74,-12,n=4.5)],('lp24',5000,.1,.09,.3),(.05,1.5,.4,.6),(.02,1,.89,.7),fx='rm .3')
P(D,'Morning Meadow',[WF('saw',.7,n=4,det=.4,spr=1),WF('tri',.7,-12),WT('glass',.5,.45,12,uni=3)],('lp24',1400,.12,.1,.3),(1.5,3,.5,2),(.9,3,.9,2.5),'l1>cut1:.06 l2>o30:.25',{1:('sine',.11),2:('tri',.07)},'cho .35 rs .85 rm .42')
P(D,'Slow Pollen',[PT(.2,.85,n=8,len=.85,spread=.12,trav=.56,jit=.5),WF('sine',.6,-12)],('lp24',3500,.05,0,.3),None,(1.6,3,.95,3.2),'l1>o10:.12 l2>cut1:.08',{1:('sine',.06),2:('sine',.1)},'dm .15 rs .9 rm .5')
P(D,'Velvet Wall',[WF('sqr',.7,n=3,det=.3,warp=.4,spr=.8),WF('sqr',.6,-12,5,warp=.6)],('lp24',850,.15,.1,.3),(1,2.5,.5,1.8),(.6,2,.95,1.8),'l1>o12:.18 l1>o22:-.18',{1:('tri',.21)},'cho .5 rs .75 rm .35')
P(D,'Vowel Choir Pad',[WT('vowel',.3,.8,uni=5,det=.35,spr=1),WT('vowel',.55,.6,12,uni=3,det=.4)],('lp24',4200,.05,0,.3),None,(.8,2,.95,2),'l1>o10:.25 l2>o20:.2',{1:('sine',.12),2:('sine',.17)},'cho .3 rs .85 rm .45')
P(D,'Opposition Drift',[WF('saw',.75,n=5,det=.4,spr=1),WF('saw',.6,12,n=3,det=.4)],('lp24',900,.42,0,.2),None,(1,2,.95,2.4),'l1>cut1:.13',{1:('sine',.08)},'cho .25 rs .85 rm .4',f2=('opp','bp24'))
P(D,'Endless Garden',[WT('draw',.5,.8,uni=4,det=.3,spr=1),WF('saw',.55,-12,n=3)],('bp24',1500,.4,0,.2),None,(1.2,2,.95,2.5),'l1>cut1:.2',{1:('up',.05)},'cho .3 rs .85 rm .4',f2=('endless','bp24'))
P(D,'Winter Cells',[WT('glass',.7,.75,12,uni=4,det=.4,spr=1),KN(.12,3,.6,uni=2)],('lp24',6000,.1,0,.3),None,(1.1,3,.9,3),'l1>o10:.3 l2>o20:.1',{1:('sine',.07),2:('tri',.13)},'cho .35 dm .15 dt .6 rs .9 rm .5')
P(D,'Brass Dusk',[WF('saw',.8,n=4,det=.35,spr=.8),WF('saw',.7,-12,6,n=2)],('lpsat24',420,.12,.24,.3),(.9,2.5,.55,1.2),(.25,2,.95,1.2),'at>cut1:.12',{},'cho .3 rs .7 rm .3')
P(D,'Dark Mason',[WF('saw',.75,-12,n=4,det=.35),WT('fold',.1,.6,0,uni=2)],('lp24',480,.2,.08,.2),(2,4,.4,2),(1.2,3,.95,2.6),'l1>o20:.3 l2>cut1:.06',{1:('sine',.05),2:('sine',.09)},'rs .9 rm .45')
P(D,'Shimmer Comb',[WF('saw',.7,n=5,det=.4,spr=1),WF('sine',.55,12)],('lp24',3800,.05,0,.3),None,(.8,2,.95,2.4),'l1>dfa:.12 l2>cut1:.06',{1:('sine',.07),2:('sine',.15)},'cho .3 rs .85 rm .42',df=('comb+',.5,.7))
P(D,'Notch Weaver',[WF('saw',.75,n=6,det=.4,spr=1),WF('sqr',.5,-12)],('lp24',4500,.05,0,.3),None,(.5,2,.95,1.8),'l1>dfa:.18',{1:('tri',.1)},'cho .2 rs .75 rm .35',df=('no24',.55,.2))
P(D,'Breath of Clay',[WF('pink',.45,warp=.85),WT('vowel',.2,.75,uni=3),WF('sine',.6,-12)],('lp24',3000,.1,0,.3),None,(1,2,.95,2.2),'l1>o20:.25 l2>o1lvl:.15',{1:('sine',.1),2:('sine',.23)},'cho .2 rs .85 rm .45')
P(D,'Fifth Element Pad',[WF('saw',.7,n=4,det=.35,spr=1),WF('saw',.6,7,n=3,det=.35,spr=1),WF('tri',.6,-12)],('lp24',1300,.15,.12,.3),(1,3,.4,2),(.7,2,.92,2),'l1>cut1:.05',{1:('sine',.14)},'cho .3 rs .8 rm .4')
P(D,'Particle Veil',[PT(.6,.8,12,n=8,len=.6,spread=.2,jit=.7),PT(.3,.7,0,n=6,len=.9,spread=.1,jit=.4)],('lp24',4500,.05,0,.3),None,(1.4,3,.95,3),'l1>o10:.25 l2>o20:.2',{1:('sine',.05),2:('sine',.08)},'cho .2 rs .92 rm .5')
P(D,'Analog Honey',[WF('saw',.8,n=2,det=.35,spr=.8),WF('saw',.75,0,-8,n=2,det=.4,spr=.8)],('lp24',1000,.18,.13,.35),(.4,2,.45,1),(.3,2,.95,1.1),'l1>cut1:.04 whl>cut1:.25',{1:('sine',.3)},'cho .45 rs .6 rm .25')
P(D,'Frozen Pond',[WT('shard',.4,.7,uni=4,det=.3,spr=1),WF('sine',.7,-12)],('lp24',2200,.1,0,.3),None,(1.5,3,.95,3.2),'l1>o10:.2 l2>o11:.24',{1:('sine',.04),2:('sine',.09)},'cho .3 dm .15 dt .7 df .5 rs .92 rm .5')
P(D,'High Shelf',[WF('saw',.75,n=6,det=.4,spr=1),WF('saw',.6,12,n=4,det=.4,spr=1)],('hp12',380,.2,0,.3),None,(.6,2,.95,1.8),'l1>cut1:.06 whl>cut1:.15',{1:('sine',.12)},'cho .25 rs .8 rm .42')

# ---------------------------------------------------------------- Keys
K='Keys'
P(K,'Kernel Keys',[KN(.15,1,1),KN(.1,11,.59)],('lp24',9000,.1,0,.3),None,(.005,2.2,0,.4),'e1>o10:.3 vel>o10:.15',e={1:(.001,.7,0,.3)},fx='cho .3 rm .2')
P(K,'Tine Memory',[KN(.2,1,.9),KN(.16,7,.42)],('lp24',8000,0,0,.2),None,(.001,3.5,.15,.35,.75),'e1>o20:.3 vel>o10:.22 l1>vca:.1',{1:('sine',4.6)},'cho .25 rm .18',e={1:(.001,.25,0,.2)})
P(K,'Reed Cabinet',[KN(.25,1,.85,fb=.2),WF('sqr',.3,0,warp=.35)],('lp24',2600,.1,.12,.3),(.001,.5,.2,.2,.12),(.002,2.6,.45,.2,.7),'vel>o10:.2 l1>vca:.18',{1:('sine',5.2)},'rm .15',df=('drive',.18,.2))
P(K,'Drawbar Stage',[WT('draw',.45,.85),WT('draw',.7,.5,0,3)],('lp12',7000,0,0,.1),None,(.004,1,1,.06,0),'whl>o10:.4 l1>pit:.045',{1:('sine',6.4)},'cho .45 rm .18')
P(K,'Church Clay',[WT('draw',.85,.8,uni=2,det=.15,spr=.8),WT('draw',.3,.7,-12),WT('draw',.6,.45,12)],('lp12',8000,0,0,.1),None,(.03,1,1,.25,0),fx='rs .95 rm .5')
P(K,'Pluck Clavichord',[WF('sqr',.8,warp=.22),WF('saw',.4,12)],('lp24',1300,.25,.28,.4),(.001,.5,.05,.2,.15),(.001,1.8,.25,.12,.7),fx='rm .1')
P(K,'Harpsi Cell',[WF('sqr',.75,warp=.08),WF('sqr',.6,12,3,warp=.1)],('hp12',220,.05,0,.3),None,(.001,3,.1,.12,.25),'whl>o12:.2',fx='rs .5 rm .22')
P(K,'Glass Piano',[KN(.18,2,.85),RS(.3,.6,0,q=.62),WF('sine',.5,-12)],('lp24',6500,0,.05,.3),(.001,1,.2,.4,.15),(.001,3.8,.1,.5,.75),'e1>o10:.25 vel>o10:.12',e={1:(.001,.4,0,.3)},fx='rs .75 rm .28')
P(K,'Soft Hammer',[WF('tri',.85),KN(.14,3,.5),RS(.6,.4,0,q=.5)],('lp24',1500,.05,.16,.4),(.001,1.2,.1,.4,.2),(.002,3.5,.12,.4,.75),fx='rs .6 rm .22')
P(K,'Chorus Electric',[KN(.17,1,.9,uni=2,det=.2),KN(.1,4,.4)],('lp24',5000,0,.06,.3),(.001,.8,.1,.3,.12),(.001,3,.2,.35,.7),'e1>o10:.18 vel>o10:.15',e={1:(.001,.5,0,.3)},fx='cho .6 rm .2')
P(K,'Vintage Poly',[WF('saw',.8),WF('sqr',.65,0,6,warp=.4)],('lp24',900,.2,.24,.4),(.002,.9,.25,.35,.1),(.003,1.8,.6,.35,.5),fx='cho .4 rm .18')
P(K,'Wave Stage',[WT('peak',.15,.85,uni=2,det=.2),WF('sine',.6,-12)],('lp24',3500,.08,.1,.4),(.001,1,.1,.4,.15),(.002,2.6,.25,.4,.7),'e1>o10:.4 vel>o10:.15',e={1:(.001,.6,.05,.3)},fx='cho .3 dm .1 rm .22')
P(K,'Toy Keys',[WF('tri',.85,12),KN(.12,6,.4,12)],('lp24',7000,0,0,.2),None,(.001,1.4,0,.3,.5),fx='rs .4 rm .2')
P(K,'House Stabs',[WF('saw',.8,n=3,det=.3),WF('saw',.6,12,n=2,det=.3),WF('sqr',.6,-12)],('lp24',1100,.25,.24,.3),(.001,.5,.05,.25,.08),(.001,.9,.2,.25,.3),fx='dm .15 dt .36 rm .25')
P(K,'Organ House',[KN(.3,2,.9),WF('sine',.6,-12)],('lp24',5000,0,.05,.2),(.001,.2,0,.2),(.001,.8,.4,.1,.3),'e1>o10:.2',e={1:(.001,.2,0,.1)},fx='cho .1 rm .15')
P(K,'Lo Fi Attic',[KN(.18,1,.9),WF('pink',.1,0,warp=.3)],('lp24',2200,.1,.06,.3),(.001,.8,.1,.3,.1),(.004,3,.2,.35,.6),'l1>pit:.05 l2>pit:.04 vel>o10:.15',{1:('sine',.7),2:('sh',.4)},'rm .15',df=('bits',.35,.3))

# ---------------------------------------------------------------- Pluck
K='Pluck'
P(K,'Dew Drop',[WF('tri',.85),WT('glass',.2,.5,12)],('lp24',900,.25,.35,.4),(.001,.35,0,.3,.12),(.001,1,0,.5,.6),fx='cho .15 dm .28 dt .375 df .45 rs .75 rm .3')
P(K,'Tight Saws',[WF('saw',.85,n=5,det=.35,spr=.9)],('lp24',500,.2,.42,.3),(.001,.3,0,.2,.1),(.001,.8,0,.25,.5),fx='dm .2 dt .28 rm .22')
P(K,'Kalimba Clay',[KN(.1,5,.85),WF('sine',.6)],('lp24',6000,0,0,.3),None,(.001,1.4,0,.5,.7),'e1>o10:.3 vel>o10:.12',e={1:(.001,.12,0,.1)},fx='dm .12 rs .6 rm .25')
P(K,'Harp of Reeds',[RS(.45,.9,0,exc=.05,q=.62),WF('tri',.45)],('lp24',5500,.05,.08,.4),(.001,1,.1,.4,.12),(.001,3,0,.9,.6),fx='rs .8 rm .35')
P(K,'Nylon Cell',[RS(.35,.85,0,exc=.15,q=.55),WF('sine',.4)],('lp24',3200,.05,.1,.4),(.001,.6,0,.3,.15),(.001,2.2,0,.35,.7),fx='rs .5 rm .2')
P(K,'Shard Pick',[WT('shard',.3,.85,bend=.2),WT('pulse',.5,.5,12)],('lp24',1100,.35,.3,.4),(.001,.3,0,.2,.15),(.001,.9,0,.3,.6),'rnd>o10:.15',fx='dm .25 dt .3 rm .2')
P(K,'Trance Seed',[WF('saw',.8,n=7,det=.4,spr=1),WF('saw',.6,12,n=5,det=.4,spr=1)],('lp24',900,.2,.36,.3),(.001,.45,.05,.3,.1),(.001,1.1,.1,.35,.4),fx='dm .32 dt .375 df .5 rs .7 rm .3')
P(K,'Muted Hive',[WF('sqr',.8,warp=.3),WF('saw',.5,-12)],('lp24',300,.3,.3,.5),(.001,.18,0,.15,.12),(.001,.5,0,.12,.5),fx='dm .15 dt .22 rm .12')
P(K,'Pizzicato Field',[WF('saw',.8,n=3,det=.3),RS(.6,.5,0,q=.45)],('lp24',1800,.1,.15,.4),(.001,.25,0,.2,.12),(.002,.7,0,.2,.6),fx='rs .7 rm .32')
P(K,'Marsh Koto',[RS(.75,.9,0,exc=.02,spread=.52,q=.6),WF('saw',.25,warp=.9)],('lp24',4500,.12,.12,.4),(.001,.5,0,.3,.15),(.001,2.4,0,.4,.6),'e1>pit:.08',e={1:(.001,.08,0,.05)},fx='rs .55 rm .22')
P(K,'Digital Rain',[WT('shard',.6,.7,12),KN(.14,7,.6,12)],('lp24',5000,.15,.1,.3),(.001,.4,0,.2),(.001,.8,0,.6,.5),'rnd>o10:.4 rnd>o1pan:.8 rnd>o2pan:-.8',fx='dm .4 dt .28 df .6 rs .8 rm .35')
P(K,'Fold Pluck',[WT('fold',.1,.85),WF('sine',.6,-12)],('lp24',3500,.1,.1,.4),(.001,.4,0,.3),(.001,1,0,.3,.6),'e1>o10:.6 vel>o10:.15',e={1:(.001,.3,0,.2)},fx='cho .15 dm .2 dt .33 rm .2')
P(K,'Bandpass Drip',[WF('saw',.9),WF('sqr',.6,7,warp=.3)],('bp24',900,.3,.2,.6),(.001,.4,0,.2,.1),(.001,.8,0,.3,.5),fx='dm .3 dt .25 df .5 rm .25')
P(K,'Comb Kite',[WF('white',.55,warp=.4),WF('tri',.6)],('lp24',4000,0,.1,.4),(.001,.2,0,.2,.1),(.001,1.2,0,.4,.5),'key>dfa:.55',fx='dm .15 rs .6 rm .25',df=('comb+',.4,.9))

# ---------------------------------------------------------------- Strings und Chor
S='Strings'
P(S,'Comb Strings',[WF('saw',.85,n=4,det=.35,spr=.9),WT('draw',.5,.55)],('lp24',6000,.1,0,.3),None,(.15,1,.89,1.2),'key>dfa:.55',fx='rm .35',df=('comb+',.4,.8))
P(S,'String Machine',[WF('saw',.75,n=2,det=.25,spr=.8),WF('saw',.65,12,3,n=2,det=.25,spr=.8)],('lp12',4200,0,0,.2),None,(.18,1,1,.7,.1),'l1>pit:.03',{1:('sine',5.8)},'cho .8 rs .65 rm .3')
P(S,'Chamber Bows',[WF('saw',.8,n=3,det=.25,spr=.7),WF('saw',.6,0,-6,warp=.7)],('lp24',2200,.1,.08,.4),(.3,1.5,.6,.5),(.14,1,.95,.45,.6),'l6>pit:.06 l5>pit:.03',{6:('sine',5.4,.7),5:('sh',7)},'rs .7 rm .32')
P(S,'Solo Bow',[WF('saw',.85,warp=.62),WF('pink',.1,0,warp=.8)],('lp24',2600,.12,.06,.5),(.1,1,.5,.3),(.09,1,.95,.25,.6),'l6>pit:.085 l6>cut1:.02',{6:('sine',5.7,.6)},'rs .6 rm .28',glide=.05,df=('comb+',.62,.3),**MONO)
P(S,'Low Section',[WF('saw',.8,-12,n=4,det=.3,spr=.8),WF('saw',.6,-12,8,n=2,warp=.7)],('lp24',1100,.1,.08,.3),(.4,1.5,.6,.6),(.2,1,.95,.6,.5),'l6>pit:.05',{6:('sine',5,.8)},'rs .75 rm .3')
P(S,'Tremolo Field',[WF('saw',.8,n=4,det=.35,spr=.9),WF('saw',.55,12,n=2,det=.3)],('lp24',3000,.08,0,.3),None,(.1,1,.95,.6,.4),'l1>vca:.45 l1>cut1:.03',{1:('tri',8.5)},'rs .7 rm .35')
P(S,'Hive Choir',[WT('vowel',.25,.85,uni=6,det=.3,spr=1),WT('vowel',.4,.65,-12,uni=3,det=.3)],('lp24',3500,.05,0,.3),None,(.35,1,1,1,.3),'l6>pit:.05 l2>o10:.12 whl>o10:.4',{6:('sine',5.1,.9),2:('sine',.3)},'cho .3 rs .85 rm .42')
P(S,'Glass Voices',[WT('vowel',.75,.75,12,uni=4,det=.35,spr=1),WT('glass',.2,.55)],('lp24',5000,.05,0,.3),None,(.5,1,1,1.6,.3),'l6>pit:.05 l2>o10:.2',{6:('sine',4.8,1),2:('tri',.15)},'cho .3 dm .12 rs .9 rm .48')

# ---------------------------------------------------------------- Bells und Mallets
G='Bells'
P(G,'Struck Metal',[RS(.15,1),RS(.4,.77,12,q=.4)],('lp24',14000,.1,0,.3),None,(.001,1,1,1.6),fx='dm .15 rm .3')
P(G,'Glass Bee',[KN(.2,3.5,.85),KN(.12,7,.5,12)],('lp24',12000,0,0,.2),None,(.001,5,0,3,.6),'e1>o10:.2 vel>o10:.12',e={1:(.001,1.5,0,1)},fx='cho .2 rs .8 rm .35')
P(G,'Tower Bell',[KN(.3,1.5,.85,-12,d2=.3,r2=3.5),RS(.25,.6,0,spread=.6)],('lp24',9000,0,0,.2),None,(.001,8,0,5,.5),'e1>o10:.25',e={1:(.001,3,0,2)},fx='rs .9 rm .4')
P(G,'Vibra Cell',[KN(.12,4,.9),WF('sine',.6)],('lp24',7000,0,0,.3),None,(.001,4,0,1,.7),'e1>o10:.15 vel>o10:.1 l1>vca:.3',{1:('sine',5)},'cho .1 rs .65 rm .25',e={1:(.001,.2,0,.2)})
P(G,'Marimba Clay',[RS(.55,.85,0,exc=.2,q=.42),WF('sine',.6)],('lp24',3500,0,.08,.4),(.001,.2,0,.2,.15),(.001,1.3,0,.4,.7),fx='rs .5 rm .2')
P(G,'Music Box',[RS(.4,.75,12,q=.62),KN(.08,6,.5,12)],('hp12',300,0,0,.2),None,(.001,3,0,1.5,.5),fx='rs .55 rm .28')
P(G,'Temple Bowl',[RS(.8,.85,-12,exc=.6,spread=.56,q=.68),WF('sine',.4,0,4)],('lp24',5000,0,0,.3),None,(.02,9,.3,5,.4),'l1>vca:.12',{1:('sine',.9)},'rs .92 rm .45')
P(G,'Ice Glocken',[KN(.16,9,.7,12),WF('sine',.7,12)],('hp12',500,0,0,.2),None,(.001,2.6,0,1.6,.6),'e1>o10:.2',e={1:(.001,.3,0,.2)},fx='dm .2 dt .42 rs .85 rm .4')
P(G,'Repeating Gong',[RS(.65,.9,-12,rep=6,exc=.3,spread=.62,q=.66)],('lp24',6500,.1,0,.2),None,(.001,1,1,3,.4),'rnd>o10:.25',fx='rs .9 rm .4')
P(G,'Tubular Hive',[KN(.24,2,.8,d2=.15,r2=5),KN(.18,3.5,.5)],('lp24',8000,0,0,.2),None,(.001,5,0,2.5,.6),'e1>o10:.2 vel>o10:.12',e={1:(.001,1,0,.8)},fx='rs .8 rm .35')

# ---------------------------------------------------------------- Atmosphaeren
A='Atmo'
P(A,'Particle Cloud',[PT(.35,.92,n=8,len=.8,spread=.1,trav=.6,jit=.4),PT(.6,.63,12,n=8,len=.5,trav=.5,jit=.7)],('lp24',6000,.1,0,.3),None,(.9,1,.89,3),fx='dm .25 rs .9 rm .5')
P(A,'Night Meadow',[WF('geiger',.3,0,warp=.35),PT(.7,.7,12,n=5,len=.7,jit=.8),WF('sine',.6,-12)],('lp24',4500,.1,0,.2),None,(1.5,2,.95,3.5),'l1>o20:.3 l2>cut1:.08',{1:('sine',.05),2:('sine',.07)},'dm .35 dt .7 df .6 rs .95 rm .5')
P(A,'Wind Tunnel',[WF('pink',.7,warp=.7),WF('white',.35,12,warp=.9)],('bp24',900,.38,0,.3),None,(1.8,2,1,3),'l1>cut1:.14 l2>cut1:.08 l3>o1pan:.5',{1:('sine',.09),2:('sh',.35),3:('sine',.06)},'rs .92 rm .45')
P(A,'Tectonic',[WF('saw',.75,-24,n=6,det=.6,spr=1),WT('fold',.4,.6,-24,uni=3)],('lpsat24',220,.3,0,.1),None,(2,2,1,4),'l1>cut1:.1 l2>o20:.35',{1:('sine',.05),2:('sine',.03)},'rs .97 rm .45')
P(A,'Deep Sea Cells',[WT('peak',.3,.75,-12,uni=4,spr=1),WF('ping',.3,12,warp=.5)],('lp24',1100,.3,0,.2),None,(1.5,2,1,4),'l1>o10:.35 l2>cut1:.12',{1:('sine',.04),2:('sine',.11)},'dm .4 dt .8 df .6 rs .95 rm .5')
P(A,'Radio Pollen',[WT('shard',.5,.6,12,noisy=.45),WF('geiger',.35,warp=.6)],('bp12',2200,.3,0,.2),None,(1,2,1,2.5),'l1>o10:.5 l2>cut1:.15 l3>dfa:.2',{1:('sh',.8),2:('sine',.13),3:('sine',.1)},'dm .35 dt .5 df .55 rs .85 rm .45',df=('ring',.5,.4))
P(A,'Cathedral Dust',[WT('draw',.6,.65,uni=5,det=.35,spr=1),PT(.5,.7,12,n=8,len=.95,jit=.6)],('lp24',2800,.05,0,.2),None,(2.5,2,1,5),'l1>o10:.3 l2>o20:.3',{1:('sine',.03),2:('sine',.045)},'cho .2 rs 1 rm .6')
P(A,'Swarm Arrival',[WF('saw',.75,-12,n=8,det=.85,spr=1),WF('saw',.55,0,n=8,det=.9,spr=1)],('bp24',600,.3,.2,.2),(4,4,.6,3),(2,2,1,3),'l1>pit:.12 l2>pit:.09 l3>cut1:.08',{1:('sh',3),2:('sine',.4),3:('sine',.1)},'rs .85 rm .4')
P(A,'Aurora Lines',[WT('glass',.5,.7,12,spec=.6,uni=5,spr=1),WT('glass',.3,.65,0,trav=.62,uni=3,spr=1)],('lp24',5000,.25,0,.3),None,(1.8,2,1,4),'l1>cut1:.12 l2>o11:.26',{1:('sine',.07),2:('sine',.05)},'cho .4 dm .25 dt .75 df .55 rs .95 rm .52')
P(A,'Space Between',[KN(.2,1.5,.7,-12,d2=.2,r2=.5,uni=3,spr=1),WF('sine',.6,-24)],('lp24',2200,.2,0,.2),None,(2,2,1,4),'l1>o10:.3 l2>o13:.3 l3>cut1:.08',{1:('sine',.06),2:('sine',.043),3:('tri',.09)},'cho .3 rs .95 rm .5')

# ---------------------------------------------------------------- Bewegung (rhythmisch durch LFO und Schleifen)
M='Motion'
P(M,'Shard Sequence',[WT('shard',.1,.92,bend=.3),WT('fold',.2,.59,7)],('lp24',1400,.45,.22,.3),(.001,.2,.1,.2),(.005,.4,.45,.25),'l1>cut1:.45',{1:('sh',7)},'dt .28 dm .35 df .5 rm .2')
P(M,'Sixteenth Gate',[WF('saw',.8,n=6,det=.4,spr=1),WF('sqr',.6,-12)],('lp24',2600,.2,0,.3),None,(.005,1,1,.3,.3),'l1>vca:-1 l2>cut1:.12',{1:('up',8),2:('sine',.25)},'dm .25 dt .375 df .4 rm .25')
P(M,'Random Hive',[WF('sqr',.8,warp=.4),WF('saw',.6,12)],('lp24',900,.42,0,.4),None,(.003,1,1,.25,.3),'l1>cut1:.28 l2>o12:.25',{1:('sh',8),2:('sh',4)},'dm .3 dt .25 df .5 rm .2')
P(M,'Pulsing Comb',[WF('saw',.8,n=4,det=.35,spr=.9)],('lp24',3500,.1,0,.3),None,(.01,1,1,.5,.3),'l1>dfa:.3 l2>vca:-.7',{1:('sh',4),2:('up',4)},'dm .25 dt .5 rs .7 rm .3',df=('comb-',.45,.8))
P(M,'Wavetable Machine',[WT('sync',.1,.85,uni=2,det=.2),WT('pulse',.2,.6,-12)],('lp24',3000,.25,0,.3),None,(.003,1,1,.25,.3),'l1>o10:.7 l2>o20:.5 l2>cut1:.1',{1:('down',4),2:('sh',8)},'dm .25 dt .375 rm .18')
P(M,'Step Vowels',[WT('vowel',.5,.9,uni=2,det=.2),WF('saw',.35,-12)],('lp24',4000,.1,0,.3),None,(.003,1,1,.25,.3),'l1>o10:.5 l2>vca:-.6',{1:('sh',5),2:('up',5)},'dm .28 dt .4 df .45 rm .2')
P(M,'Loop Envelopes',[WF('tri',.8),WT('glass',.4,.6,12),KN(.2,2,.6,-12)],('lp24',1800,.2,0,.3),None,(.01,1,1,.6,.3),'e1>o1lvl:-.6 e2>o2lvl:.5 e3>o30:.4 e3>cut1:.15',{},'dm .25 dt .33 rs .75 rm .3',e={1:(.01,.9,0,.3),2:(.2,1.3,0,.3),3:(.01,1.9,0,.3)},env3_lp=1,env4_lp=1,env5_lp=1)
P(M,'Gravel Engine',[WF('saw',.8,-12,n=3,det=.4),WF('geiger',.4,0,warp=.7)],('lpdirty24',500,.35,0,.2),None,(.005,1,1,.3,.2),'l1>cut1:.2 l2>dfa:.3',{1:('sqr',6),2:('sh',3)},'dm .15 rm .12',df=('bits',.45,.2))

# ---------------------------------------------------------------- Brass und Synth
Z='Synth'
P(Z,'Brass Column',[WF('saw',.8,n=2,det=.25),WF('saw',.7,0,7,n=2,det=.25)],('lp24',450,.12,.3,.35),(.06,1,.5,.3,.1),(.02,1,.95,.3,.5),'at>cut1:.12',{},'cho .2 rs .6 rm .22')
P(Z,'Soft Horns',[WF('saw',.85,-12,n=2,det=.2),WF('tri',.6)],('lp24',300,.08,.22,.4),(.12,1.2,.6,.3,.1),(.05,1,.95,.35,.5),'l6>pit:.045',{6:('sine',5,1)},'rs .7 rm .28')
P(Z,'Stadium Stack',[WF('saw',.8,n=8,det=.45,spr=1),WF('saw',.7,-12,n=5,det=.4,spr=1),WF('saw',.5,12,n=5,det=.45,spr=1)],('lp24',8000,.1,.05,.2),(.001,1,.5,.5),(.004,1,.95,.5,.3),fx='dm .15 rs .7 rm .28')
P(Z,'Octave Jump',[WF('sqr',.8,-12,warp=.4),WF('saw',.75,0,n=2,det=.3),WF('sqr',.5,12,warp=.3)],('lp24',1700,.25,.2,.3),(.001,.6,.3,.3,.08),(.003,1,.85,.25,.4),fx='cho .3 rm .18')
P(Z,'Synth Brass Dirt',[WF('saw',.8,n=3,det=.3),WF('sqr',.6,-12)],('lpdirty24',600,.15,.24,.3),(.03,.8,.45,.3,.08),(.01,1,.95,.25,.2),fx='dm .1 rm .2')
P(Z,'Hoover Nest',[WF('saw',.8,-12,n=4,det=.6,spr=.9),WF('sqr',.7,0,n=3,det=.55,warp=.3,spr=.9),WF('sqr',.6,-12,warp=.25)],('lp24',5000,.15,0,.2),None,(.005,1,1,.3,.2),'e1>pit:-.5 l1>o22:.2',{1:('sine',4)},'cho .5 rm .2',e={1:(.001,.35,0,.1)},glide=.06)
P(Z,'Pulse Width Choir',[WF('sqr',.8,n=3,det=.25,warp=.35,spr=.9),WF('sqr',.65,12,warp=.6)],('lp24',2400,.12,.06,.3),(.05,1,.5,.4),(.03,1,.95,.5,.4),'l1>o12:.22 l2>o22:-.25',{1:('sine',.5),2:('sine',.7)},'cho .4 rm .25')
P(Z,'Metal Chords',[WT('sync',.35,.8,uni=3,det=.3,spr=.9),KN(.2,3.5,.45)],('lp24',3200,.2,.15,.3),(.001,.6,.2,.3,.08),(.002,1.4,.6,.35,.4),'e1>o10:.3',e={1:(.001,.6,0,.3)},fx='dm .2 dt .36 rm .25')

# ---------------------------------------------------------------- Drums und Effekte
F='Drums & FX'
P(F,'Mason Kick',[WF('sine',1,-24),WF('white',.25,0,warp=.5)],('lp24',300,0,.45,0),(.001,.12,0,.05),(.001,1.5,0,.2,.4),'e1>pit:.95',e={1:(.001,.35,0,.1)},fx='rm 0')
P(F,'Clay Snare',[WF('white',.9,0,warp=.45),WF('tri',.9,-7)],('hp12',150,.1,0,0),None,(.001,.8,0,.25,.5),'e1>o2p:.35',e={1:(.001,.15,0,.1)},fx='rs .3 rm .14')
P(F,'Closed Wing',[WF('white',.8,0,warp=.5),KN(.6,11,.5,24,fb=.8)],('hp24',6500,.25,0,0),None,(.001,.3,0,.08,.5),fx='rm .03',df=('gain',.8,0))
P(F,'Open Wing',[WF('white',.8,0,warp=.5),KN(.6,11,.5,24,fb=.8)],('hp24',5500,.25,0,0),None,(.001,1.8,0,.5,.5),fx='rm .06',df=('gain',.75,0))
P(F,'Resonant Tom',[RS(.7,1,-12,exc=.1,spread=.42,q=.45),WF('sine',.9,-12)],('lp24',2500,0,.1,.3),(.001,.4,0,.1),(.001,2,0,.4,.6),'e1>pit:.4',e={1:(.001,.4,0,.1)},fx='rs .4 rm .14')
P(F,'Zap',[WF('saw',.8,sync=3)],('lp24',800,.4,.4,.3),(.001,.4,0,.1),(.001,.9,0,.2,.3),'e1>pit:.98 e1>o14:.5',e={1:(.001,.5,0,.1)},fx='dm .2 dt .18 rm .15')
P(F,'Riser',[WF('saw',.8,n=8,det=.7,spr=1),WF('white',.7,warp=.5)],('bp24',900,.3,0,0),None,(5,1,1,.6,0),'l2>cut1:.27 l2>pit:.7 l1>vca:.3',{1:('tri',7),2:('up',.125)},'dm .2 rs .85 rm .35')
P(F,'Falling Comb',[WF('white',.7,warp=.5),WF('saw',.4,-12)],('lp24',9000,.1,0,0),None,(.01,5,0,2,.2),'e1>dfa:.7 whl>cut1:-.3',fx='dm .25 rs .85 rm .4',df=('comb+',.15,.92),e={1:(.001,5,0,2)})

# ---------------------------------------------------------------- Kernel mit allen sechs Kernels
P('Keys','Six Tines',[KP('epiano',[.07,.35,.3,.2,.75])],('lp24',9000,0,0,.2),None,(.001,4,.6,.4,.5),'vel>o10:.05 l1>o1pan:.35',{1:('sine',3.2)},'cho .2 rm .18')
P('Keys','Broken Rhodium',[KP('epiano',[.16,.6,.45,.6,.65]),KN(.1,1,.4,-12)],('lp24',3200,.1,.05,.3),(.001,1,.3,.3),(.001,3.5,.5,.35,.5),'vel>o10:.08',fx='cho .35 rm .2',df=('drive',.2,.2))
P('Keys','Drawbar Kernels',[KP('add',[.8,.55,.35,.3,1])],('lp12',8000,0,0,.1),None,(.004,1,1,.08,0),'l1>pit:.04 whl>o12:.5',{1:('sine',6.6)},'cho .4 rm .2')
P('Bells','Kernel Carillon',[KP('bell',[.12,.2,.3,.7,.8])],('lp24',12000,0,0,.2),None,(.001,8,.7,3,.5),'vel>o12:.15',fx='rs .85 rm .38')
P('Bells','Inharmonic Rain',[KP('bell',[.25,.6,.5,1,.45],semi=12)],('hp12',250,0,0,.2),None,(.001,4,.4,2,.5),'rnd>o10:.12 rnd>o11:.4',fx='dm .3 dt .32 df .5 rs .85 rm .4')
P('Bells','Ring Chimes',[KP('ring',[.9,.17,.1,.1,1],k2_det=7),KN(.12,4,.4,12)],('lp24',9000,0,0,.2),None,(.001,5,.3,2.5,.5),fx='rs .85 rm .36')
P('Pad','Six Breaths',[KP('stack',[.06,0,.1,.3,1],uni=2,spr=1,k2_a=.45,k3_a=.6,k2_s=.6,k3_s=.6),KP('add',[.4,.2,.1,.05,1],semi=-12)],('lp24',3500,.05,0,.3),None,(.8,3,.95,2.4),'l1>o10:.05 l2>o12:.15',{1:('sine',.12),2:('sine',.07)},'cho .3 rs .88 rm .44')
P('Pad','Tremulant Cells',[KP('am',[.5,0,.02,.1,.5],uni=3,spr=1,k2_pitch=5,k2_hz=900)],('lp24',4000,.05,0,.3),None,(.6,2,.95,2),'l1>o13:.25',{1:('sine',.1)},'cho .35 rs .85 rm .4')
P('Bass','Stacked Pressure',[KP('stack',[.14,0,.18,0,.3],semi=-12),WF('sine',.6,-24)],('lp24',2600,.1,.15,.2),(.001,.3,.1,.2),(.002,1.5,.75,.12,.4),'vel>o10:.08',fx='rm 0',**MONO)
P('Bass','Metal Root',[KP('double',[.16,.067,.12,.05,.13],semi=-12)],('lp24',1800,.2,.15,.2),(.001,.35,.1,.2),(.002,1.3,.7,.12,.5),'e1>o10:.12 whl>o10:.2',e={1:(.001,.3,0,.2)},fx='rm 0',**MONO)
P('Lead','Tunnel Voice',[KP('wtfm',[.05,0,.4,.3,.8],k1_wt=2)],('lp24',6000,0,0,.3),None,(.03,1,.95,.3,.3),VIB+'whl>o12:.45 l2>o12:.12',{**V,2:('sine',.3)},'cho .2 dm .22 rm .28',glide=.06,**MONO)
P('Lead','Feedback Reed',[KP('simple',[.06,0,.55,0,1])],('lp24',5000,0,0,.3),None,(.02,1,.95,.2,.4),VIB+'whl>o12:.35 vel>o12:.15',V,'dm .2 rm .22',glide=.05,**MONO)
P('Atmo','Fractal Weather',[KP('true',[.004,0,.1,.3,1],uni=2,spr=1,k2_pitch=5,k2_hz=300,k2_s=1,k2_l1=1),KP('bell',[.05,.4,.1,1,1],lvl=.4)],('lp24',1800,.2,0,.2),None,(1.5,2,1,4),'l1>cut1:.1 l2>o10:.006',{1:('sine',.06),2:('tri',.11)},'dm .3 dt .7 df .55 rs .95 rm .5')
P('Drums & FX','Kernel Clap',[KP('noise',[.7,.5,.2,.2,.35])],('bp12',1500,.25,0,0),None,(.001,.5,0,.2,.5),fx='rs .35 rm .16')
P('Synth','True Chaos Stab',[KP('true',[.06,.1,.3,0,.35]),WF('saw',.6,-12,n=3,det=.3)],('lp24',2400,.2,.2,.3),(.001,.5,.1,.3),(.002,1,.5,.3,.4),fx='dm .2 dt .3 rm .22')

# ---------------------------------------------------------------- Filtermodelle und Digital Former
P('Bass','Nave Cellar',[WF('saw',.85,-12),WF('sqr',.6,-24)],('lp24',300,.22,.3,.3),(.001,.35,.05,.2,.12),(.002,1.2,.75,.12,.4),fx='rm 0',modell='nave',**MONO)
P('Bass','Largo Weight',[WF('saw',.8,-12,n=2,det=.25),WF('sine',.8,-24)],('lp24',35,.3,.3,.3),(.001,.4,.1,.2,.1),(.002,1.3,.8,.12,.4),fx='rm 0',modell='largo',**MONO)
P('Bass','Cuffed Root',[WF('saw',.85,-12)],('lp24',420,.2,.25,.3),(.001,.3,.05,.2,.1),(.002,1,.75,.1,.4),fx='rm 0',df=('drive',.35,1),**MONO)
P('Lead','Wave Three',[WT('sync',.3,.85,uni=2,det=.2),WF('saw',.5,-12)],('lp24',1500,.3,.25,.4),(.001,.6,.3,.3,.1),(.004,1,.9,.25,.4),VIB+'at>cut1:.15',V,'cho .15 dm .22 rm .18',glide=.05,modell='ppg',**MONO)
P('Lead','Crunch Pilot',[WF('saw',.7,0,n=2,det=.2),WF('sine',.6,-12)],('lp24',5000,.1,0,.3),None,(.004,1,.95,.2,.3),'l6>pit:.07 whl>dfa:.2 e1>dfa:.15',V,'dm .22 rm .18',df=('drive',.18,.8),e={1:(.001,.8,.2,.3)},glide=.05,**MONO)
P('Pad','Quantum Veil',[WF('saw',.75,n=5,det=.4,spr=1),WT('glass',.4,.6,12,uni=3)],('lp24',900,.3,.12,.3),(1.2,3,.5,2),(.9,3,.95,2.6),'l1>cut1:.07',{1:('sine',.1)},'cho .3 rs .88 rm .42',modell='quantum')
P('Pad','PPG Sunrise',[WT('pulse',.3,.8,uni=4,det=.35,spr=1),WT('peak',.2,.6,-12,uni=2)],('lp24',700,.28,.16,.3),(1.5,3,.5,2),(.7,3,.95,2.4),'l1>o10:.25 l2>cut1:.05',{1:('tri',.09),2:('sine',.13)},'cho .4 rs .85 rm .4',modell='ppg')
P('Pluck','Nave Drops',[WF('sqr',.8,warp=.35),WF('saw',.6,12)],('lp24',500,.3,.38,.4),(.001,.35,0,.3,.12),(.001,1.1,0,.4,.5),fx='cho .15 dm .28 dt .33 df .45 rm .25',modell='nave')
P('Motion','Ring Stepper',[WF('saw',.8,n=3,det=.3)],('lp24',3000,.2,0,.3),None,(.003,1,1,.25,.3),'l1>dfa:.35 l2>vca:-.7',{1:('sh',6),2:('up',6)},'dm .28 dt .25 df .5 rm .22',df=('ring',.55,.55))
P('Atmo','Pickup Weather',[WF('saw',.6,-12,n=6,det=.5,spr=1),WF('pink',.25,warp=.7)],('lp24',1300,.25,0,.2),None,(1.6,2,1,3.6),'l1>dfa:.2 l2>cut1:.1',{1:('sine',.07),2:('sine',.05)},'dm .3 dt .7 df .5 rs .94 rm .48',df=('drive',.3,.4),modell='quantum')

# ---------------------------------------------------------------- 0.10: Timbre-Seite der Oszillatoren
def X(o,**k): return {**o,**k}      # Skew .1 statt der Geraetevorgabe .25: die Werksklaenge bleiben so hell wie vor 0.16
P('Synth','Formant Prism',[X(WT('vowel',.2,.85,spec=.62,uni=2,det=.25),bril=.85,ktrk=.2)],('lp24',9000,.1,0,.3),None,(.01,1.5,.7,.35,.5),'l1>o10:.4 vel>o11:.08',{1:('tri',.22)},'cho .2 dm .2 rm .22')
P('Lead','Talking Bee',[X(WT('vowel',.1,.9,spec=.58),bril=.6,ktrk=0),WF('saw',.35,-12)],('lp24',6000,.15,0,.3),None,(.006,1,.95,.2,.4),VIB+'whl>o10:.6 e1>o10:.35',V,'dm .22 rm .2',e={1:(.12,.6,.3,.3)},glide=.05,**MONO)
P('Keys','Eight Bit Parlour',[X(WT('draw',.45,.85),qual=1,fx=4),X(WT('pulse',.3,.5,12),qual=1)],('lp12',6500,.1,.06,.4),(.001,.8,.2,.3,.1),(.002,2,.45,.3,.6),fx='cho .2 rm .14')
P('Bass','Harsh Hive',[X(WT('sync',.25,.85,-12),qual=2),WF('sine',.8,-24)],('lp24',600,.25,.28,.3),(.001,.35,.1,.2,.12),(.002,1.2,.8,.12,.5),'whl>o10:.4',fx='rm 0',**MONO)
P('Pad','Endless Table',[X(WT('glass',.0,.8,uni=4,det=.3,spr=1,trav=.62),trvm=3,wrap=1,bril=.3),WF('sine',.5,-12)],('lp24',5200,.1,0,.3),None,(1.2,3,.95,2.6),'l1>cut1:.06',{1:('sine',.11)},'cho .3 rs .88 rm .4')
P('Motion','Stepped Glacier',[X(WT('shard',.1,.85,trav=.8,uni=2,det=.2),trvm=1,step=1),WT('shard',.5,.5,-12)],('lp24',2600,.3,.1,.3),(.4,1.5,.5,1),(.02,1,1,.6,.4),'l1>cut1:.12',{1:('sine',.3)},'dm .28 dt .3 df .5 rm .25')
P('Synth','Four Lane Chord',[X(WF('saw',.85,n=4,det=.3,spr=1),st2=7,st3=12,st4=3)],('lp24',1400,.25,.25,.35),(.001,.6,.2,.4,.15),(.003,1.5,.6,.3,.5),fx='cho .25 dm .24 dt .33 df .4 rm .22')
P('Pluck','Square Chime',[X(RS(.9,.95,q=.62),colm=2,f0=.3,sprm=1),RS(.5,.4,12,q=.55)],a=(.001,3,.0,.8,.6),fx='cho .12 dm .22 rm .25')
P('Strings','Bowed Comb',[X(RS(.55,.95,exc=.93,q=.7,spr=.8),colm=3,atk=.55,hic=.3)],('lp24',7000,.05,0,.3),None,(.08,1,1,.7,.4),'l1>o10:.12 l6>pit:.03',{1:('tri',.25),**V},'cho .25 rs .75 rm .32')
P('Drums & FX','Bouncing Bead',[X(RS(.7,.95,rep=16,q=.5,spread=.62),acc=.55,sprm=1)],a=(.001,3,.6,.6,.5),fx='dm .15 dt .21 rm .28')
P('Atmo','Random Pollen',[X(PT(.35,.85,n=6,len=.55,spread=.75,jit=.5),pitm=2,gatk=.08,gdec=.7),PT(.6,.5,-12,n=5,len=.9)],('lp24',4200,.1,0,.2),None,(1.4,2,1,3.4),'l1>o10:.2',{1:('sine',.05)},'dm .32 dt .55 df .5 rs .92 rm .46')
P('Synth','Tape Loop',[X(PT(0,.85,spr=.5),smpm=2),X(PT(.4,.55,12,spr=.5),smpm=2)],('lp24',3200,.15,.1,.3),(.01,1.5,.4,.6),(.02,1,.95,.5,.4),'l1>pit:.05',{1:('sine',.5)},'cho .3 rm .25')
# 0.11: Pitch Map, Travel im Tempo, Sample als Anreger
P('Atmo','Chord Cloud',[X(PT(.3,.85,n=8,len=.85,spread=1,jit=.35),pitm=3,map2=7,map3=12,map4=16,map5=-12,map6=19)],('lp24',5200,.1,0,.2),None,(1.2,2,1,3.2),'l1>o10:.25',{1:('sine',.06)},'dm .25 dt .5 df .45 rs .9 rm .42')
P('Motion','Map Roulette',[X(PT(.45,.9,n=4,len=.35,spread=.75,jit=.2),pitm=4,map2=12,map3=7,map4=3,map5=10,gatk=.03,gdec=.6)],('lp24',6000,.15,0,.3),None,(.01,1,1,.5,.4),'whl>o13:-.6',fx='dm .3 dt .25 df .5 rm .25')
P('Motion','Tempo Table',[X(WT('sync',0,.85,trav=.92,uni=2,det=.2),trvm=5,step=1),WF('sqr',.5,-12)],('lp24',2200,.3,.1,.3),(.001,.8,.4,.4),(.005,1,1,.3,.4),fx='cho .15 dm .25 dt .25 df .4 rm .18')
P('Bells','Glass Exciter',[X(RS(.45,.95,exc=.45,q=.74,spread=.56),exc=1,f0=.1)],a=(.001,4,0,1.4,.55),fx='cho .15 dm .15 rm .3')
# 0.12: Arpeggiator, Effektplaetze, Takt. FX: 1 Phaser 2 Flanger 3 Chorus 4 Drive 5 Delay 6 Reverb 7 EQ 8 Compressor 9 Tremolo
DLY=dict(dl_sy=1,dl_hi=.25,dl_lo=.3)
P('Motion','Arp Colony',[WF('saw',.8,n=3,det=.25),WF('sqr',.5,-12)],('lp24',900,.3,.3,.35),(.001,.3,.05,.2,.15),(.001,.5,.3,.15,.5),'l1>cut1:.14',{1:('tri',.1)},'cho .15 dm .3 df .5 rm .2',arp=1,arp_oc=2,arp_pt=5,arp_gt=.6,lfo1_sy=1,lfo1_dv=19,dl_l=9,**DLY)
P('Motion','Swing Factory',[WT('pulse',.35,.85,uni=2,det=.2),WF('sine',.6,-12)],('lp24',1300,.35,.25,.4),(.001,.25,0,.2,.15),(.001,.45,.2,.12,.6),'l1>o10:.3',{1:('sine',.1)},'dm .22 df .4 rm .15',arp=1,arp_oc=2,arp_al=2,arp_pt=7,arp_sw=.62,lfo1_sy=1,lfo1_dv=17,dl_l=7,fx4=8,co_th=-24,**DLY)
P('Motion','Glass Sequence',[X(RS(.5,.95,q=.62,spread=.54)),WT('glass',.4,.4,12)],('lp24',8000,.05,0,.3),None,(.001,1.6,0,.6,.5),'l1>o10:.2',{1:('tri',.2)},'dm .32 df .55 rm .3',arp=1,arp_oc=3,arp_al=6,arp_pt=9,dl_l=9,fx1=1,ph_mx=.35,ph_fb=.3,**DLY)
P('Motion','Chord Machine',[WF('saw',.8,n=4,det=.3,spr=1),WF('sqr',.4,-12)],('lp24',1100,.25,.3,.3),(.001,.35,.1,.2,.2),(.001,.5,.25,.12,.5),'whl>cut1:.3',{},'dm .25 df .45 rm .22',arp=1,arp_so=6,arp_pt=8,arp_gt=.55,dl_l=9,fx1=1,ph_rt=.12,ph_mx=.45,**DLY)
P('Bass','Running Nectar',[WF('saw',.85,-12),WF('sqr',.5,-12,5)],('lpsat24',260,.4,.33,.3),(.001,.2,0,.15,.14),(.001,.5,.5,.08,.5),fx='rm .03',arp=1,arp_pt=2,arp_oc=2,arp_gt=.7,fx1=4,dr_am=0.07,dr_mx=.5,fx2=0,**MONO)
P('Keys','Tremolo Tines',[KP('epiano',[.3,0,0,0,.3],.85)],a=(.002,2,.3,.35,.6),fx='rm .18',fx1=9,tr_dp=.55,tr_rt=4.8,tr_ph=1,fx2=1,ph_mx=.3,ph_rt=.25,ph_fb=.2)
P('Lead','Flanged Drone',[WF('saw',.8,n=3,det=.3),WF('saw',.6,-12)],('lp24',3200,.2,.1,.3),(.01,.8,.5,.3),(.005,1,.95,.25,.4),VIB,V,'dm .25 df .4 rm .2',glide=.05,fx1=4,dr_ty=1,dr_am=0.17,dr_mx=.6,fx4=2,fl_mx=.45,fl_rt=.12,fl_fb=.6,dl_l=9,**DLY,**MONO)
P('Pad','Pulsing Meadow',[WT('draw',.4,.8,uni=3,det=.3,spr=1),WF('saw',.45,n=3,det=.35,spr=1)],('lp24',1500,.2,.08,.3),(1,3,.6,2),(.8,3,.95,2.4),'l1>vca:-.55 l2>cut1:.08',{1:('down',6),2:('sine',.1)},'cho .4 dm .25 df .5 rm .4',lfo1_sy=1,lfo1_dv=7,lfo1_md=1,ch_st=2,rv_md=.4,rv_co=.2,dl_l=9,**DLY)
# 0.13: Step-Sequencer, Komplex-Modulator, Effekte als Ziel
SRC.update(kx=18,ped=20,s1=25,s2=26,s3=27); DST.update(bril=36,adec=55,phc=101,dram=112,dly=114,dfb=115,rev=118,sgate=134,kbl=91)
def SQ(note,vel=None,gate=None,**par):
    """note: Tonhoehen, None = stumm; vel, gate: Werte; p1..p8: Parameterspuren"""
    v=dict(arp=2,sq_n=len(note))
    for i,n in enumerate(note,1):
        if n is None: v[f'sq3_{i}']=0
        elif n: v[f'sq0_{i}']=n
    for k,l in((1,vel),(2,gate)):
        for i in range(len(note) if l else 0): v[f'sq{k}_{i+1}']=l[i%len(l)]
    for k,l in par.items():
        for i in range(len(note)): v[f'sq{3+int(k[1:])}_{i+1}']=l[i%len(l)]
    return v
def KX(a,b=None,**k):
    v=dict(kx_na=len(a),**k)
    for c,l in(('a',a),('b',b or [])):
        for i,x in enumerate(l,1): v[f'kx{c}_{i}']=x
    if b: v['kx_nb']=len(b)
    return v
P('Bass','Sequenced Nectar',[WF('saw',.85,-12),WF('sqr',.45,-12)],('lp24',190,.5,.3,.3),(.001,.22,0,.15,.12),(.001,.6,.6,.08,.5),'s1>cut1:.25',fx='dm .12 df .35 rm .05',**SQ([0,0,12,None,0,3,None,-2,0,0,12,7,None,0,10,12],[1,.6,.8,.6],[.5,.5,.9,.5],p1=[0,.4,-.3,.7,.1,-.5,.9,.2]),dl_l=7,**DLY,**MONO)
P('Motion','Polar Sequence',[WT('glass',.3,.85,uni=2,det=.2),WF('tri',.5,-12)],('lp24',2400,.2,.15,.35),(.001,.4,.1,.3,.15),(.001,.8,.2,.3,.5),'s1>o10:.5 s2>rev:.5 whl>cut1:.3',fx='dm .3 df .5 rm .12',**SQ([0,7,12,15,19,12,10,7,0,7,14,17,22,14,10,5],[.9,.6,.7,.6],p1=[-.5,0,.5,1,.3,-.2],p2=[0,0,0,1,0,0,.6,0]),dl_l=9,**DLY)
P('Motion','Tape Runner',[X(PT(.2,.9,n=3,len=.4,spread=.1,jit=.1),gatk=.05)],('lp24',5000,.15,0,.3),None,(.001,1,.6,.3,.5),'s1>o10:.6 s2>dly:.5',fx='df .55 rm .2',**SQ([0,0,None,0,-5,None,7,0,0,12,None,0,3,None,-2,0],[1,.6,.8],[.4,.8,.3],p1=[-.5,.3,.9,-.2,.6,-.8,.1],p2=[0,0,0,0,1,0,0,.7]),arp_sw=.56,dl_l=9,**DLY)
P('Pad','Drawn Weather',[WT('vowel',.4,.8,uni=4,det=.3,spr=1),WF('saw',.4,-12,n=3,det=.3)],('lp24',1500,.25,0,.3),None,(1.1,3,.95,2.6),'kx>cut1:.16 kx>o10:.3 l1>kbl:.5',{1:('sine',.03)},'cho .3 rs .88 rm .4',**KX([.1,.5,.35,.9,.6,.2,.75,.4,.05,.6,.3,.8],[.9,.2,.7,.1,.5],kx_rt=.06,kx_en=.25,kx_sl=.35,kx_bl=.4))
P('Pluck','Drawn Envelope',[WF('saw',.8,n=2,det=.2),WT('peak',.3,.5,12)],('lp24',300,.35,0,.35),None,(.001,1.8,.0,.5,.5),'kx>cut1:.55',fx='cho .15 dm .22 df .4 rm .22',**KX([1,.35,.6,.2,.45,.1,.25,0],kx_md=2,kx_rt=1.4),dl_l=9,**DLY)
P('Motion','Phase Garden',[WF('saw',.75,n=4,det=.35,spr=1),WF('sqr',.4,-12)],('lp24',3000,.1,0,.3),None,(.02,1,1,.6,.4),'kx>phc:.6 vel>dram:.2',fx='rm .25 dm .2 df .45',**KX([.1,.9,.3,.7,.2,1,.5,.6],kx_md=1,kx_sy=1,kx_dv=17,kx_sl=.25),fx1=1,ph_dp=0,ph_fb=.65,ph_mx=.5,ph_st=2,fx4=4,dr_am=0.05,dr_mx=.4,dl_l=9,**DLY)
P('Lead','Pedal Hall',[WF('saw',.8,n=2,det=.2),WF('saw',.5,-12)],('lp24',2600,.2,.12,.35),(.002,.7,.4,.3,.12),(.004,1,.95,.25,.4),VIB+'ped>rev:.45 ped>dfb:.3 at>cut1:.15',V,'cho .15 dm .2 df .35 rm .1',glide=.05,dl_l=9,**DLY,**MONO)
P('Drums & FX','Sequenced Kit',[X(WF('sine',.95,-24),rst=1),WF('white',.4,warp=.7)],('lp24',9000,.1,0,0),None,(.001,.35,0,.1,.4),'e1>pit:.55 s1>o2lvl:.8 s2>adec:.35',e={1:(.001,.12,0,.1)},fx='dm .08 df .3 rm .08',**SQ([0,24,19,24,0,24,0,24,0,24,19,24,0,0,19,22],[1,.45,.8,.45],[1],p1=[-.5,1,.6,1,-.5,1,-.5,1,-.5,1,.7,1,-.5,-.5,.7,1],p2=[.3,-1,-.2,-1,.3,-.9,.2,-.6]),dl_l=7,**DLY)
exec(compile(open(os.path.join(H,'klaenge2.py'),encoding='utf8').read(),'klaenge2.py','exec'))
exec(compile(open(os.path.join(H,'klaenge3.py'),encoding='utf8').read(),'klaenge3.py','exec'))
exec(compile(open(os.path.join(H,'klaenge4.py'),encoding='utf8').read(),'klaenge4.py','exec'))
exec(compile(open(os.path.join(H,'klaenge5.py'),encoding='utf8').read(),'klaenge5.py','exec'))
exec(compile(open(os.path.join(H,'klaenge6.py'),encoding='utf8').read(),'klaenge6.py','exec'))
# Angeschlagene Klaenge: jeder Anschlag beginnt in derselben Phase
for c,_,v in ALL:
    if c not in('Pad','Atmo','Strings','Motion'):
        for i in(1,2,3):
            if v.get(f'osc{i}_mode')==1 and v[f'osc{i}_m1']==0: v[f'osc{i}_rst']=1

# 0.14: Doppelklaenge. Zwei Klaenge von oben mit Lautstaerke, Pan, Transponierung und Bereich
def LY(name,a,b,**k):
    ix={n:i+1 for i,(_,n,_) in enumerate(ALL)}
    ALL.append(('Layer',name,dict(ly1=ix[a],ly2=ix[b],**{'ly_'+q:z for q,z in dict(dict(mode=1),**k).items()})))
SPLIT=dict(mode=2,hi1=54,lo2=55)
LY('Bass and Keys','Deep Tenant','Tremolo Tines',**SPLIT)
LY('Nectar and Lead','Running Nectar','Pedal Hall',**SPLIT,vol2=-2)
LY('Pad with Glass','Quantum Veil','Glass Exciter',vol1=-2,vol2=-4)
LY('Sequence over Pad','Polar Sequence','Drawn Weather',vol1=-3,vol2=-3)
LY('Twin Meadow','Pulsing Meadow','Night Meadow',vol1=-3,vol2=-4,pan1=-.35,pan2=.35)
LY('Arp and Strings','Glass Sequence','Chamber Bows',vol1=-2,vol2=-4)
LY('Octave Colony','Wide Saws','Kernel Carillon',vol1=-2,vol2=-7,tr2=12)
LY('Kit and Bass','Sequenced Kit','Sequenced Nectar',mode=2,hi1=59,lo2=60,tr1=12,tr2=-24,vol1=-1)

LY('Anchor and Tines','Unison Anchor','Amber Rhodes',**SPLIT,vol2=-1)
LY('Woollen Bells','Woollen Sky','Dew Bells',vol1=-2,vol2=-5)
LY('Marching Dawn','Copper Conveyor','Unison Dawn',vol1=-3,vol2=-4)
LY('Boots and Banner','Lead Boots','Unison Banner',**SPLIT,vol2=-3)
LY('Autumn Piano','Digital Grand','Wide Autumn',vol1=-1,vol2=-7)
LY('Glass Weather','Moss Cathedral','Crystal Ladder',vol1=-3,vol2=-5)
LY('Kit and Machine','Broken Kit','Machine Room',mode=2,hi1=59,lo2=60,tr1=12,tr2=-24,vol1=-1,vol2=-2)
LY('Choir and Bronze','Choir of Reeds','Bronze Swarm',vol1=-2,vol2=-7)

assert len({n for _,n,_ in ALL})==len(ALL)
if __name__=='__main__':
    tr={}
    f=os.path.join(H,'pegel.txt')
    if os.path.exists(f): tr={l.rsplit(' ',1)[0]:float(l.rsplit(' ',1)[1]) for l in open(f,encoding='utf8')}
    num=lambda x: ('%.4f'%x).rstrip('0').rstrip('.') if abs(x)<100 else '%g'%x
    out=['// Erzeugt von Tests/klaenge.py, bitte dort aendern.','// Was nicht genannt ist, steht auf dem Standardwert (Klangregler m0-m4: Standard der gewaehlten Synthese).',
         '#pragma once','#include <cstdlib>','#include <string>','#include <utility>','#include <vector>','','struct Preset { std::string cat, name; std::vector<std::pair<std::string, float>> v; };','',
         'inline const std::vector<Preset>& presets()','{','    static const std::vector<Preset> all = []','    {','        static const char* const T[][3] = {','            { "Init", "Init", "" },']
    for c,n,v in ALL:
        v=dict(v); v['plvl']=tr.get(n,0); out.append('            { "%s", "%s", "%s" },'%(c,n,' '.join(f'{k} {num(z)}' for k,z in v.items())))
    out+=['        };','        std::vector<Preset> p;','        for (auto& t : T)','        {','            Preset q { t[0], t[1], {} }; const std::string s = t[2]; size_t i = 0;',
          "            while (i < s.size()) { const size_t a = s.find (' ', i); size_t b = s.find (' ', a + 1); if (b == std::string::npos) b = s.size(); q.v.push_back ({ s.substr (i, a - i), num (s.substr (a + 1, b - a - 1)) }); i = b + 1; }",
          '            p.push_back (std::move (q));','        }','        return p;','    }();','    return all;','}','']
    src='\n'.join(out).replace("inline const std::vector<Preset>& presets()","// eigene Umwandlung, weil atof in einem Host mit deutschem Zahlenformat am Punkt abbricht\ninline float num (const std::string& s)\n{\n    double v = 0, f = 1; bool neg = false, frac = false;\n    for (char c : s) { if (c == '-') neg = true; else if (c == '.') frac = true; else if (c >= '0' && c <= '9') { v = v * 10 + (c - '0'); if (frac) f *= 10; } }\n    return (float) ((neg ? -v : v) / f);\n}\n\ninline const std::vector<Preset>& presets()",1).replace('#include <cstdlib>\n','')
    open(os.path.join(H,'../Source/Presets.h'),'w',encoding='utf8').write(src)
    from collections import Counter; print(len(ALL)+1,dict(Counter(c for c,_,_ in ALL)))

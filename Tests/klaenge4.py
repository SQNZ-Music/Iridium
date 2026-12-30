# Vierter Satz (0.19): LFO im Hoerbereich. AU stellt ihn ein (r = Verhaeltnis zur Taste oder f = feste Frequenz), CT laesst eine Huellkurve oder das Rad die Tiefe steuern.
# Pitch: Frequenzhub 8 a^2 mal Traeger. Cutoff: a mal 11,25 Oktaven. Level und Amp: bis 0,5 AM, bei 1 reine Ringmodulation
NEU17=NEU18=True
RT=[1/8,1/4,1/3,1/2,2/3,3/4,1,5/4,4/3,1.414,3/2,1.618,7/4,2,5/2,2.756,3,7/2,4,5,5.404,6,7,8,9,11,13,16]
def AU(n,r=None,f=None,t=0): return {f'lfo{n}_au':2,f'lfo{n}_ar':RT.index(r),f'lfo{n}_at':t} if r else {f'lfo{n}_au':1,f'lfo{n}_af':f}
def CT(slot,src,cam): return {f'mod{slot}_ctl':SRC[src],f'mod{slot}_cam':cam}
S4=dict(rv_co=-.35)
# ---------------------------------------------------------------- Bass: Filter-FM
P(B,'Acid Hornet',[X(WF('saw',.9,-12),rst=1)],('lp24',260,.62,.34,.4),(.001,.28,0,.12,.25),(.001,.9,.75,.1,.4),'l1>cut1:.05',{1:('sine',5)},'rm 0',**AU(1,1/2),**CT(1,'fe1',.18),**MONO)
P(B,'Throat Drone',[X(WF('sqr',.8,-12,warp=.4),rst=1),WF('sine',.7,-24)],('lp24',420,.5,.12,.3),(.002,.7,.3,.2),(.002,1,.9,.14,.4),'l1>cut1:.1 whl>cut1:.15',{1:('tri',5)},'rm 0',**AU(1,1),**MONO)
P(B,'Sub Reactor',[X(WF('sine',.95,-24),rst=1),X(WF('sine',.5,-12),rst=1)],('lp24',2600,0,0,.3),None,(.001,1.4,.7,.14,.5),'l1>o1p:.12 l1>o2p:.2',{1:('sine',5)},'rm 0',e={1:(.001,.35,0,.1)},**AU(1,1),**CT(1,'e1',.42),**CT(2,'e1',.4),**MONO)
P(B,'Steel Growl',[X(WF('saw',.8,-12,n=2,det=.18),rst=1),X(WF('sqr',.5,-24),rst=1)],('bp12',520,.45,.2,.4),(.001,.5,.25,.2,.2),(.002,1.2,.85,.12,.5),'l1>cut1:.14 l2>cut1:.12',{1:('sine',5),2:('sine',.35)},'rm 0',**AU(1,3/2),drv=.35,**MONO)
# ---------------------------------------------------------------- Lead
P(L,'Laser Wasp',[X(WF('saw',.85),rst=1)],('lp12',1500,.55,.12,.6),(.001,.6,.5,.3),(.002,1,.95,.2,.3),'l1>cut1:.1 whl>cut1:.2 l6>pit:.09',{1:('sine',5),6:('sine',5.7,.5)},'dm .2 df .4 rm .12 rs .5',**AU(1,2),**CT(1,'whl',.2),glide=.05,dl_l=7,**D3,**S4,**MONO)
P(L,'Robot Tenor',[X(WF('saw',.75),rst=1),WF('sqr',.5,0,6,warp=.35)],('lp24',3200,.12,.06,.5),None,(.01,1,.95,.18,.3),'l1>vca:.75 whl>o11:.3',{1:('sine',5)},'dm .18 df .35 rm .14 rs .5',**AU(1,f=165),glide=.06,dl_l=7,**D3,**S4,**MONO)
P(L,'Crystal Thorn',[X(WF('sine',.9),rst=1)],('lp24',9000,0,0,.4),None,(.002,1.2,.7,.35,.4),'l1>o1p:.2 l6>pit:.08 whl>cut1:-.1',{1:('sine',5),6:('sine',5.4,.6)},'dm .26 df .42 rm .22 rs .6',e={1:(.001,.5,.25,.3)},**AU(1,3),**CT(1,'e1',.3),dl_l=9,**D3,glide=.05,**MONO)
# ---------------------------------------------------------------- Keys und Bells: FM mit Huellkurve
P(K_,'Audio Tines',[X(WF('sine',.9),rst=1),X(WF('sine',.35,12),rst=1)],('lp24',6000,0,.04,.3),(.001,.8,.2,.3),(.001,3.2,.35,.3,.6),'l1>o1p:.1 vel>o1lvl:.06',{1:('sine',5)},'cho .3 rm .16 rs .45',e={1:(.001,.4,.05,.2)},**AU(1,1),**CT(1,'e1',.34),ch_dp=.25,ch_rt=.7,**S4)
P(K_,'Ring Harmonium',[WF('tri',.7,warp=.4),WF('saw',.35,0,-5)],('lp24',2400,.05,0,.4),None,(.03,1,.95,.25,.3),'l1>o1lvl:.6 l5>vca:.06',{1:('sine',5),5:('sine',4.6)},'cho .3 rm .22 rs .6',**AU(1,3/2),ch_dp=.28,ch_rt=.6,**S4)
P(G_,'Golden Ratio Bell',[X(WF('sine',.85),rst=1),X(WF('sine',.4,12),rst=1)],('lp24',14000,0,0,.2),None,(.001,5,0,2.2,.55),'l1>o1p:.12 l1>o2p:.1',{1:('sine',5)},'dm .16 df .4 rm .36 rs .75',e={1:(.001,2.2,0,1.5)},**AU(1,1.618),**CT(1,'e1',.42),**CT(2,'e1',.3),dl_l=9,**D3)
P(G_,'Ringed Tubes',[X(RS(.35,.9,q=.76),sprm=1),X(WF('sine',.25),rst=1)],('lp24',11000,0,0,.2),None,(.001,5,0,2.4,.55),'l1>o1lvl:.85',{1:('sine',5)},'rm .38 rs .78',**AU(1,2.756),rv_co=-.1)
# ---------------------------------------------------------------- Pluck
P(Q_,'Rubber Circuit',[X(WF('saw',.85),rst=1)],('lp12',700,.55,.3,.5),(.001,.22,0,.15,.3),(.001,.5,.05,.2,.55),'l1>cut1:.04',{1:('sine',5)},'dm .24 df .42 rm .16 rs .5',**AU(1,3/2),**CT(1,'fe1',.24),dl_l=7,**D3,**S4)
P(Q_,'Bent Marimba',[X(RS(.5,.95,q=.6),colm=1)],('lp24',7000,0,.05,.4),(.001,.3,.1,.2),(.001,1.4,0,.3,.6),'l1>o1p:.05',{1:('sine',5)},'dm .16 df .35 rm .2 rs .55',e={1:(.001,.16,0,.1)},**AU(1,1/2),**CT(1,'e1',.35),dl_l=7,**D3,**S4)
# ---------------------------------------------------------------- Pads und Atmo
P(D,'Shimmer Orbit',[WT('glass',.3,.7,uni=5,det=.35,spr=.8),WF('sine',.45,-12)],('lp24',3400,.05,0,.3),None,(1.1,3,.95,2.6),'l1>o1pan:.8 l2>o10:.25',{1:('sine',5),2:('sine',.07)},'cho .25 rm .4 rs .78',**AU(1,f=47),ch_dp=.3,ch_rt=.4,**S4)
P(D,'Wavetable Storm',[X(WT('vowel',.4,.75,uni=4,det=.4,spr=1),bril=.2),WF('saw',.35,-12,n=3,det=.3)],('lp24',2300,.08,0,.3),None,(1.3,3,.95,2.8),'l1>o10:.32 l2>o10:.25 l3>cut1:.05',{1:('sine',5),2:('sine',.05),3:('tri',.11)},'rm .42 rs .82',**AU(1,1/2),**S4)
P(A_,'Frozen Radio',[X(WF('sine',.75),rst=0),WT('glass',.6,.45,uni=5,det=.5,spr=1)],('bp24',1400,.3,0,.3),None,(1.6,3,1,3.6),'l1>o1p:.2 l2>cut1:.12 l3>o20:.3',{1:('sh',5),2:('sine',.06),3:('sine',.09)},'dm .3 df .5 rm .52 rs .88',**AU(1,f=900),dl_l=11,**D3,**S4)
P(A_,'Tidal Metal',[X(RS(.55,.8,rep=16,exc=.05,q=.8,spread=.7),sprm=1,dcy=.45),WF('tri',.35,-12)],('lp24',4200,.05,0,.2),None,(.4,3,1,3.4),'l1>o1p:.3 l2>o10:.3 l4>cut1:.08',{1:('sine',5),2:('sine',.08),4:('sine',.05)},'dm .25 df .5 rm .52 rs .9',**AU(1,1.414),**S4,dl_l=11,**D3)
# ---------------------------------------------------------------- Motion, Synth, Drums
P(M_,'Gear Shift FM',[X(WF('saw',.8,-12),rst=1),WF('sqr',.45)],('lp24',900,.4,.2,.4),(.001,.18,.05,.15),(.001,.3,.2,.1,.5),'l1>cut1:.08 s1>cut1:.12',{1:('sine',5)},'dm .24 df .45 rm .14 rs .5',**AU(1,3/2),**SQ([0,0,12,0,3,0,15,10,0,None,7,0,12,10,3,None],[1,.55,.8,.5],p1=[0,.4,-.3,.8,.2]),**CT(1,'s1',.1),dl_l=7,**D3,**S4)
P(Y_,'Torn Velvet',[WF('saw',.7,n=3,det=.25,spr=.8),WF('sqr',.5,-12,warp=.4)],('lp24',1100,.3,.2,.4),(.01,.8,.45,.3),(.01,1.2,.9,.3,.4),'l1>cut1:.12 whl>cut1:.2',{1:('tri',5)},'cho .3 rm .2 rs .55',**AU(1,1/2),ch_dp=.26,ch_rt=.8,**S4)
P(F_,'Ring Snare',[X(WF('sine',1,-3),rst=1),WF('white',.9,warp=.6)],('lp24',9000,0,0,0),None,(.001,.24,0,.12,.4),'l1>o1p:.42 e1>pit:.3',{1:('sine',5)},'rm .2 rs .3',e={1:(.001,.04,0,.04)},**AU(1,f=331))
NEU17=NEU18=False

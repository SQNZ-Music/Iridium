# Dritter Satz Werksklaenge (0.17), wird von klaenge.py eingelesen. Effektregler hier in den gemessenen Gesetzen:
# rs .5 = 2 s, .7 = 4 s, .85 = 8 s Nachhall; rv_co 0 = neutral, minus = dunkler; ch_dp waechst mit der dritten Potenz; ph_md 1 Dual, 2 Spread
NEU17=True
D3=dict(dl_sy=1,dl_hi=.42,dl_lo=.12)
DK=dict(rv_co=-.4)
# ---------------------------------------------------------------- Bass
P(B,'Iron Meadow',[X(WF('saw',.85,-12),rst=1),WF('sine',.7,-24)],('lp24',330,.28,.3,.3),(.001,.4,.08,.2,.15),(.001,1.4,.75,.12,.4),fx='rm 0',fx1=1,ph_md=2,ph_mx=.35,ph_fq=.12,ph_dp=.45,ph_rt=.11,ph_q=.5,ph_st=2,ph_fb=.35,**MONO)
P(B,'Slapback Mole',[WF('sqr',.8,-12,warp=.35),WF('tri',.6,-24)],('lp12',700,.25,.22,.4),(.001,.2,.02,.12,.2),(.001,.7,.35,.1,.6),fx='dm .22 dt .09 df .12 rm 0',dl_lo=.2,dl_hi=.5,dl_pp=0,**MONO)
P(B,'Stiff Cable',[X(RS(.35,.95,-12,exc=.03,q=.66,spread=.78),sprm=1,colm=2),WF('sine',.7,-24)],('lp24',2600,.05,.1,.3),(.001,.5,.1,.2),(.001,2,.3,.14,.65),fx='rm .06',**DK)
P(B,'Hollow Trunk',[X(RS(.85,.9,-12,exc=.02,q=.58),colm=2),WF('tri',.65,-12)],('lp24',1200,.1,.2,.35),(.001,.35,.05,.2,.2),(.001,1.2,.4,.13,.6),fx='rm .05',fx4=8,co_th=-24,co_ra=4,**DK)
P(B,'Truncator',[X(WT('peak',.3,.9,-12,fx=.6),fx=4),WF('saw',.35,-12)],('lp24',900,.25,.25,.3),(.001,.3,.1,.2),(.001,.9,.65,.1,.5),'fe1>o12:.25',fx='rm 0',**MONO)
P(B,'Formant Digger',[X(WT('sync',.25,.9,-12,spec=.6),bril=.1),WF('sine',.65,-24)],('lp24',1700,.1,.12,.3),(.001,.35,.15,.2),(.002,1,.8,.12,.5),'e1>o11:.2 whl>o11:.25',e={1:(.001,.25,.1,.2)},fx='rm 0',**MONO)
P(B,'Deep Current',[WF('sine',.9,-24),WF('saw',.5,-12,n=2,det=.2)],('lp24',210,.2,.12,.25),(.001,.6,.3,.3),(.005,1.5,.95,.2,.3),'l1>cut1:.06',{1:('sine',.16)},'cho .2 rm .05',ch_dp=.26,ch_rt=.35,ch_dl=16,**DK,**MONO)
# ---------------------------------------------------------------- Lead
P(L,'Doppler Kite',[WF('saw',.8,n=2,det=.15),WF('sqr',.4,12,warp=.3)],('lp24',3400,.18,.12,.4),(.002,.7,.4,.3),(.004,1,.95,.25,.4),VIB+'whl>cut1:.2',V,'cho .38 dm .24 df .38 rm .16 rs .5',ch_dp=.42,ch_rt=.28,ch_dl=18,dl_l=9,**D3,**DK,glide=.05,**MONO)
P(L,'Jet Wasp',[WF('saw',.85),WF('saw',.6,0,8)],('lp24',5200,.1,.08,.4),None,(.003,1,.95,.2,.3),VIB,V,'dm .2 df .35 rm .14 rs .5',fx1=2,fl_mx=.42,fl_rt=.09,fl_dp=.85,fl_dl=5.5,fl_fb=.6,dl_l=9,**D3,**DK,**MONO)
P(L,'Dual Horizon',[WF('sqr',.75,warp=.4),WF('saw',.5,-12)],('lp24',4300,.12,.08,.4),None,(.006,1,.95,.25,.4),VIB+'at>phc:.3',V,'dm .25 df .4 rm .2 rs .55',fx1=1,ph_md=1,ph_mx=.45,ph_fq=.42,ph_dp=.22,ph_rt=.17,ph_fb=.45,ph_st=1,dl_l=9,**D3,**DK,glide=.07,gl_ty=1,**MONO)
P(L,'Brilliant Bee',[X(WT('peak',.35,.85,spec=.58,uni=2,det=.15),bril=.8),WF('sine',.4)],('lp24',7500,.05,0,.3),None,(.004,1,.9,.22,.4),VIB+'e1>o11:.12 whl>o11:.2',V,'dm .24 df .4 rm .18 rs .5',e={1:(.001,.5,.2,.3)},dl_l=9,**D3,**DK,**MONO)
P(L,'Modulo Singer',[X(RS(.4,.7,exc=1,q=.78),colm=4,atk=.12),WF('saw',.4)],('lp24',4200,.08,0,.4),None,(.02,1,.95,.25,.4),VIB+'whl>o10:.45',V,'dm .22 df .38 rm .22 rs .6',dl_l=9,**D3,**DK,glide=.06,**MONO)
P(L,'Warm Beacon',[WF('tri',.8),WF('saw',.45,-12)],('lp24',1500,.25,.18,.5),(.003,.6,.35,.3),(.006,1,.95,.3,.4),VIB+'at>cut1:.15',V,'cho .22 dm .28 df .42 rm .24 rs .65',modell='nave',ch_dp=.3,ch_rt=.5,dl_l=12,**D3,**DK,glide=.12,**MONO)
P(L,'Razor Thistle',[X(WF('saw',.8,sync=2.1),rst=1),X(WT('fold',.5,.5,12,fx=.4),fx=3)],('lp24',4800,.2,.15,.35),(.001,.4,.3,.2),(.001,.8,.85,.12,.4),'l1>o14:.1 whl>o14:.3',{1:('tri',.3)},'dm .22 df .35 rm .1 rs .4',fx1=4,dr_am=.34,dr_mx=.6,dl_l=7,**D3,**MONO)
# ---------------------------------------------------------------- Pad
P(D,'Wide Harbour',[WF('saw',.65,n=6,det=.4,spr=1),WF('tri',.5,-12)],('lp24',1300,.1,.05,.3),(1.2,3,.6,2),(.9,3,.95,2.4),'l1>cut1:.06',{1:('sine',.09)},'rm .4 rs .72',fx1=1,ph_md=2,ph_mx=.45,ph_fq=.3,ph_dp=.5,ph_rt=.045,ph_ph=1,ph_q=.8,ph_st=2,rv_co=-.2)
P(D,'Endless Tide',[WF('saw',.65,n=5,det=.4,spr=1),WF('saw',.4,7,n=3,det=.3)],('lp24',2300,.05,0,.3),None,(1.3,3,1,3),'l1>vca:.12',{1:('sine',.13)},'rm .42 rs .78',fx1=1,ph_md=1,ph_mx=.5,ph_fq=.36,ph_dp=.38,ph_rt=.03,ph_sh=1,ph_ph=.35,ph_fb=.3,ph_st=2,rv_co=-.25)
P(D,'Seasick Velvet',[WF('saw',.65,n=3,det=.25),WT('draw',.35,.5,-12)],('lp24',1100,.12,0,.3),None,(.6,3,.95,2),fx='cho .5 rm .34 rs .66',ch_dp=.46,ch_rt=.22,ch_dl=20,ch_st=1,rv_co=-.45)
P(D,'Flowing Marble',[WT('glass',.35,.7,uni=4,det=.3,spr=1),WF('sine',.5,-12)],('lp24',3200,.05,0,.3),None,(1,3,.95,2.6),'l1>o10:.3',{1:('sine',.06)},'rm .42 rs .76',fx1=2,fl_mx=.4,fl_rt=.04,fl_dp=.9,fl_dl=7,fl_fb=.4,fl_ph=.6,rv_co=-.1)
P(D,'Bright Cathedral',[X(WT('vowel',.4,.7,uni=5,det=.3,spr=1),bril=.4,ktrk=.4),WF('sine',.45,-12)],('lp24',4200,0,0,.2),None,(.8,3,1,2.6),'l1>o10:.2',{1:('sine',.08)},'cho .25 rm .5 rs .87',ch_dp=.28,rv_co=.35,rv_md=.3)
P(D,'Formant Clouds',[X(WT('shard',.4,.65,spec=.57,uni=4,det=.35,spr=1),bril=.05),X(WT('peak',.2,.5,-12,uni=2),bril=.6)],('lp24',2700,.05,0,.3),None,(1.2,3,.95,3),'l1>o11:.16 l2>o10:.3',{1:('sine',.05),2:('sine',.083)},'cho .25 rm .42 rs .78',ch_dp=.3,rv_co=-.3)
P(D,'Bronze Curtain',[WF('saw',.7,n=4,det=.35,spr=1),X(RS(.5,.4,-12,exc=1,q=.8,spr=1),colm=1,atk=.8)],('lp24',850,.2,.08,.3),(1.4,3,.5,2),(.9,3,.95,2.2),'l1>o20:.35',{1:('sine',.07)},'cho .25 rm .36 rs .7',modell='ppg',ch_dp=.3,rv_co=-.4)
P(D,'Quiet Motorway',[WF('sqr',.55,n=4,det=.4,warp=.45,spr=1),WF('saw',.45,-12,n=2)],('lp24',620,.22,0,.25),None,(1.5,3,1,3),'l1>cut1:.1 l2>o12:.15',{1:('sine',.05),2:('tri',.11)},'dm .22 df .5 rm .42 rs .8',fx1=1,ph_md=1,ph_mx=.4,ph_fq=.3,ph_dp=.3,ph_rt=.06,ph_ph=1,dl_l=12,**D3,rv_co=-.5)
# ---------------------------------------------------------------- Keys
P(K_,'Phased Tines',[KP('epiano',[.1,.2,.3,.12,.7]),WF('sine',.3)],('lp24',5200,0,.05,.2),(.001,1,.3,.3),(.001,4,.5,.35,.6),'vel>o10:.08',fx='rm .16 rs .45',fx1=1,ph_md=1,ph_mx=.42,ph_fq=.45,ph_dp=.14,ph_rt=.42,ph_st=1,ph_fb=.2,rv_co=-.35)
P(K_,'Rotary Attic',[WT('draw',.45,.8),WT('draw',.7,.35,12)],('lp12',5500,0,0,.1),None,(.004,1,1,.08,0),fx='cho .45 rm .16 rs .4',ch_dp=.2,ch_rt=6.4,ch_dl=5,fx4=9,tr_dp=.18,tr_rt=6.4,tr_ph=1,rv_co=-.45)
P(K_,'Square Harpsichord',[X(RS(1,.9,exc=.01,q=.67),colm=2,skew=.05),WF('sqr',.15,warp=.4)],('hp12',160,0,0,.2),None,(.001,3,0,.2,.5),fx='rm .22 rs .5',rv_co=-.2)
P(K_,'Chapel Reeds',[WF('sqr',.55,warp=.45),WT('vowel',.6,.5,uni=2,det=.12),WF('sine',.4,-12)],('lp12',3000,0,0,.2),None,(.05,1,1,.3,.1),fx='rm .36 rs .74',rv_co=-.15)
# ---------------------------------------------------------------- Pluck
P(Q_,'Prism Drops',[X(WT('glass',.55,.85,spec=.58),bril=.2)],('lp24',5200,0,.1,.3),(.001,.4,0,.3),(.001,.8,0,.35,.55),'e1>o11:.25',e={1:(.001,.2,0,.2)},fx='dm .32 df .5 rm .26 rs .62',dl_l=9,**D3,rv_co=-.2)
P(Q_,'Modulo Harp',[X(RS(.32,.95,exc=.01,q=.7),colm=4,skew=.05),X(RS(.15,.4,12,exc=0,q=.62),colm=3)],a=(.001,3,0,.8,.55),fx='dm .18 df .38 rm .28 rs .68',dl_l=9,**D3,rv_co=-.2)
P(Q_,'Comb Marsh',[WF('saw',.75,warp=.6),WF('sine',.4,-12)],('lp24',900,.3,.4,.4),(.001,.25,0,.2,.2),(.001,.6,0,.25,.5),fx='dm .4 dt .007 df .72 rm .2 rs .5',dl_lk=0,dl_t2=.0095,dl_pp=0,dl_hi=.3,rv_co=-.3)
P(Q_,'Reduced Rain',[X(WT('pulse',.5,.85,fx=.5),fx=3),WF('sine',.4,12)],('lp24',1600,.2,.35,.4),(.001,.25,0,.2,.15),(.001,.55,0,.25,.5),'fe1>o12:.2',fx='dm .35 df .55 rm .2 rs .55',dl_l=7,**D3,rv_co=-.3)
P(Q_,'Tidy Beetle',[WF('sqr',.8,warp=.4),X(RS(.7,.5,exc=0,q=.5),colm=1)],('lp24',1100,.2,.3,.4),(.001,.18,0,.15,.2),(.001,.4,0,.15,.55),fx='cho .25 rm .14 rs .45',ch_dp=.25,ch_rt=.8,rv_co=-.4)
# ---------------------------------------------------------------- Strings
P(S_,'Silk Machine',[WF('saw',.7,n=4,det=.32,spr=1),WF('saw',.4,12,n=2,det=.2)],('lp24',3600,.02,0,.3),None,(.25,1,1,.8,.1),fx='cho .5 rm .26 rs .6',ch_dp=.33,ch_rt=.55,ch_dl=11,ch_st=2,rv_co=-.25)
P(S_,'Low Procession',[WF('saw',.7,-12,n=4,det=.28,spr=1),X(RS(.45,.5,-12,exc=1,q=.7),atk=.5)],('lp24',1500,.05,.08,.3),(.2,1.5,.6,.8),(.18,1,.95,.6,.45),'l6>pit:.025',{6:('sine',5,.9)},'rm .32 rs .68',rv_co=-.35)
P(S_,'Swirling Section',[WF('saw',.7,n=5,det=.35,spr=1)],('lp24',3000,.03,0,.3),None,(.3,1,1,.9,.2),fx='rm .32 rs .7',fx1=1,ph_md=2,ph_mx=.5,ph_fq=.38,ph_dp=.35,ph_rt=.14,ph_ph=1,ph_q=.6,ph_st=1,rv_co=-.2)
P(S_,'Bowed Lattice',[X(RS(.3,.75,exc=1,q=.8,spread=.64),sprm=1,atk=.55),WF('saw',.25,n=2,det=.2)],('lp24',5200,0,0,.3),None,(.3,1,1,1.2,.4),'l1>o10:.12',{1:('sine',.18)},'rm .42 rs .78',rv_co=-.15)
# ---------------------------------------------------------------- Bells
P(G_,'Stiff Chime',[X(RS(.12,.95,12,exc=0,q=.8,spread=.95),sprm=1,skew=.05)],a=(.001,6,0,2.5,.5),fx='dm .2 df .42 rm .36 rs .78',dl_l=12,**D3,rv_co=-.1)
P(G_,'Lunar Bell',[KP('bell',[.12,.2,.2,.7,.6]),X(RS(.6,.4,exc=0,q=.8,spread=.68),colm=3)],('lp24',8000,0,0,.2),None,(.001,8,0,3,.5),fx='cho .2 rm .42 rs .85',ch_dp=.3,rv_co=-.2)
P(G_,'Shutter Glock',[KP('simple',[.1,.3,0,0,.2],semi=12)],('lp24',11000,0,0,.2),None,(.001,3,0,1,.5),fx='dm .22 df .45 rm .3 rs .68',fx4=9,tr_dp=.7,tr_sy=1,tr_dv=7,tr_sh=2,tr_ph=1,tr_sm=.3,dl_l=9,**D3,rv_co=-.2)
P(G_,'Rusty Carillon',[X(RS(.25,.9,exc=0,q=.84,spread=.8),colm=1),KP('ring',[.7,.17,.3,.2,.6],lvl=.3)],('lp24',6500,0,0,.2),None,(.001,8,0,3,.5),fx='rm .42 rs .84',rv_co=-.4)
# ---------------------------------------------------------------- Atmo
P(A_,'Abyss Phase',[WF('saw',.55,-24,n=5,det=.5,spr=1),WF('pink',.2,warp=.5)],('lp24',1800,.1,0,.2),None,(2,3,1,4),fx='rm .5 rs .9',fx1=1,ph_md=1,ph_mx=.5,ph_fq=.2,ph_dp=.6,ph_rt=.02,ph_sh=1,ph_fb=.65,ph_ph=.5,rv_co=-.5,rv_md=.3)
P(A_,'Weightless Tape',[X(PT(.4,.8,n=5,len=.7,spread=.15,jit=.5),gatk=.3,gdec=.4),WF('sine',.4,-12)],('lp24',2600,.05,0,.2),None,(1.5,3,1,3.5),'l1>o10:.3',{1:('sine',.04)},'cho .55 dm .3 df .6 rm .48 rs .85',ch_dp=.52,ch_rt=.13,ch_dl=24,dl_l=12,**D3,rv_co=-.35)
P(A_,'Tunnel Bloom',[WT('sync',.2,.6,uni=4,det=.4,spr=1),WF('white',.12,warp=.5)],('bp24',900,.35,0,.2),None,(1.8,3,1,4),'l1>cut1:.25',{1:('sine',.05)},'rm .5 rs .88',fx1=2,fl_mx=.5,fl_rt=.03,fl_dp=.95,fl_dl=9,fl_fb=.7,fl_ph=.5,rv_co=-.3)
P(A_,'Crystal Weather',[X(RS(.45,.7,rep=16,exc=.02,q=.8,spread=.85),sprm=1,dcy=.5,acc=-.25),WF('sine',.25,-12)],('hp12',180,0,0,.2),None,(.05,3,1,3),'l1>o10:.35',{1:('sine',.09)},'dm .38 df .6 rm .48 rs .86',dl_l=9,**D3,rv_co=.2)
P(A_,'Hall of Mirrors',[X(WT('vowel',.35,.7,uni=5,det=.4,spr=1),ktrk=.3,bril=.7)],('lp24',3600,.05,0,.2),None,(1.4,3,1,4),'l1>o10:.4 l2>o11:.12',{1:('sine',.045),2:('sine',.07)},'dm .42 dt .031 df .8 rm .5 rs .92',dl_lk=0,dl_t2=.043,dl_pp=1,dl_hi=.35,rv_co=-.2)
# ---------------------------------------------------------------- Motion
P(M_,'Shutter Parade',[WF('saw',.7,n=5,det=.35,spr=1),WF('sqr',.4,-12)],('lp24',2100,.12,.05,.3),None,(.02,2,1,.5),'l1>cut1:.2',{1:('tri',.1)},'dm .24 df .45 rm .26 rs .6',fx1=9,tr_dp=1,tr_sy=1,tr_dv=7,tr_sh=2,tr_ph=0,tr_sm=.2,lfo1_sy=1,lfo1_dv=17,dl_l=9,**D3,rv_co=-.3)
P(M_,'Modulo Runner',[X(RS(.5,.9,exc=0,q=.6),colm=4),WF('sine',.4,-12)],('lp24',5000,.05,0,.3),None,(.001,.5,.05,.2,.5),'s1>o10:.8',fx='dm .28 df .5 rm .2 rs .55',**SQ([0,7,12,None,3,10,15,12,0,None,7,19,5,12,None,10],[1,.6,.8,.55],p1=[-.8,-.3,.3,.8,0,-.5]),dl_l=7,**D3,rv_co=-.3)
P(M_,'Sweeping Gears',[WF('saw',.75,n=2,det=.2),WF('sqr',.5,-12)],('lp24',1700,.2,.2,.4),(.001,.2,.05,.15),(.001,.35,.15,.12,.5),fx='dm .26 df .48 rm .14 rs .5',arp=1,arp_oc=2,arp_al=2,arp_pt=6,arp_gt=.55,fx1=1,ph_md=1,ph_mx=.45,ph_fq=.35,ph_dp=.4,ph_rt=.08,ph_fb=.5,dl_l=9,**D3,rv_co=-.35)
P(M_,'Formant Machine',[X(WT('peak',.5,.85,spec=.55),bril=.15),WF('sine',.5,-12)],('lp24',3500,.1,.1,.3),(.001,.3,.2,.2),(.001,.45,.15,.12,.5),'s1>o11:.3 s2>o10:.4',fx='dm .26 df .48 rm .16 rs .5',**SQ([0,0,12,0,3,0,10,7,0,0,15,None,12,0,7,3],[1,.55,.75,.5],p1=[0,.4,-.2,.8,.1],p2=[0,-.4,.6,.2,-.6,.3,0]),dl_l=7,**D3,rv_co=-.35)
# ---------------------------------------------------------------- Synth
P(Y_,'Velvet Rotor',[WF('sqr',.65,warp=.4),WF('saw',.55,n=3,det=.25)],('lp24',1300,.2,.2,.4),(.002,.6,.35,.3),(.005,1.2,.85,.3,.4),fx='cho .45 rm .18 rs .5',ch_dp=.27,ch_rt=2.4,ch_dl=8,ch_st=1,rv_co=-.4)
P(Y_,'Quantised Brass',[X(WT('sync',.35,.8,fx=.45,uni=2,det=.15),fx=3),WF('saw',.5,-12,n=2,det=.2)],('lp24',900,.12,.38,.4),(.04,.6,.45,.3),(.02,1,.9,.22,.5),'vel>cut1:.1',fx='rm .18 rs .5',rv_co=-.35)
NEU17=False

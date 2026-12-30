# Fuenfter Satz (0.20): Rewind. Nach dem Loslassen laeuft jede Note rueckwaerts bis zu ihrem Anfang
NEU17=NEU18=True
def RW(sp=1,tm=4,mx=1): return dict(rw_on=1,rw_sp=sp,rw_tm=tm,rw_mx=mx)
P(K_,'Rewind Keys',[X(WF('tri',.8,warp=.35),rst=1),X(WF('sine',.4,12),rst=1)],('lp24',1900,.08,.25,.4),(.001,.5,.1,.3),(.001,1.6,.25,.3,.55),'whl>cut1:.2',{},'cho .25 rm .18 rs .5',ch_dp=.25,ch_rt=.6,**S4,**RW())
P(K_,'Mirror Piano',[X(RS(.5,.95,q=.62),colm=1)],('lp24',6500,0,.06,.4),(.001,.5,.2,.3),(.001,3.5,.1,.4,.6),'vel>cut1:.1',{},'rm .24 rs .6',**S4,**RW(1,3))
P(Q_,'Boomerang Pluck',[X(WF('saw',.8,n=2,det=.15,spr=.6),rst=1)],('lp24',600,.3,.36,.5),(.001,.3,0,.2,.3),(.001,.5,0,.2,.55),'whl>cut1:.2',{},'dm .26 df .42 rm .16 rs .5',dl_l=7,**D3,**S4,**RW())
P(Q_,'Undo Harp',[X(RS(.45,.95,q=.7,spread=.6),sprm=1)],('lp24',8000,0,.03,.4),None,(.001,2.6,0,.4,.55),'whl>o11:.3',{},'dm .2 df .4 rm .3 rs .65',dl_l=9,**D3,**S4,**RW(1,2.5))
P(G_,'Time Bell',[X(WF('sine',.85),rst=1)],('lp24',12000,0,0,.2),None,(.001,3.5,0,1,.5),'l1>o1p:.1',{1:('sine',5)},'rm .34 rs .7',e={1:(.001,1.6,0,1)},**AU(1,3.5),**CT(1,'e1',.36),rv_co=-.1,**RW(1,4))
P(D,'Tide Returns',[WT('glass',.35,.7,uni=5,det=.3,spr=.8),WF('saw',.35,-12,n=3,det=.2)],('lp24',1500,.1,.18,.3),(1.6,3,.4,2),(.7,3,.9,1.5),'l2>o10:.25',{2:('sine',.09)},'cho .25 rm .36 rs .75',ch_dp=.3,ch_rt=.4,**S4,**RW(1,6))
P(A_,'Memory Leak',[X(WT('vowel',.4,.7,uni=5,det=.45,spr=1),bril=.2),WF('sine',.4,-12)],('bp24',1100,.25,.15,.3),(2,3,.3,2),(.9,3,.9,3),'l2>cut1:.12 l3>o10:.3',{2:('sine',.07),3:('sine',.11)},'dm .3 df .5 rm .5 rs .85',dl_l=11,**D3,**S4,**RW(.5,8,.8))
P(L,'Tape Regret',[X(WF('saw',.8,n=2,det=.12),rst=1),WF('sqr',.4,-12,warp=.35)],('lp24',2200,.25,.18,.5),(.002,.6,.4,.3),(.004,1,.9,.2,.3),'l6>pit:.08 whl>cut1:.2',{6:('sine',5.4,.6)},'dm .2 df .4 rm .16 rs .5',glide=.07,dl_l=7,**D3,**S4,**RW(2,2),**MONO)
P(F_,'Reverse Impact',[X(WF('sine',1,-24),rst=1),WF('white',.7)],('lp24',300,.1,.6,0),(.001,.7,0,.5),(.001,1.4,0,.5,.3),'e1>pit:.25',{},'rm .3 rs .6',e={1:(.001,.25,0,.2)},**RW(1,3))
P(M_,'Ping Pong Time',[X(WF('sqr',.7,warp=.4),rst=1),WF('saw',.5,-12)],('lp24',800,.35,.3,.4),(.001,.22,.05,.15),(.001,.4,.1,.1,.4),'s1>cut1:.15',{},'dm .22 df .42 rm .16 rs .5',**SQ([0,None,7,None,12,None,3,None,0,None,10,None,7,None,15,None],[1,.7,.85,.7],p1=[0,.4,-.2,.7]),dl_l=7,**D3,**S4,**RW(1,1))
NEU17=NEU18=False

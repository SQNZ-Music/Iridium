import json,subprocess,numpy as np,sys
J=json.load(open('mess8.json')); V=J['V']; sr=48000
G=np.load('aufnahme.npy',mmap_mode='r')
C=lambda x:8.1758*2**(11.25*x)
def WF(i,sh,vol,semi=0,fine=0,dens=0,spr=.25,pw=.5,sync=0): p=f'osc{i}_'; return {p+'mode':1,p+'m0':[0,.1875,.3125,.4375,.5625,.6875][sh],p+'lvl':vol,p+'semi':semi,p+'fine':fine*200,p+'m1':dens,p+'m3':spr,p+'m2':pw,p+'m4':sync,p+'spr':1}
def RS(i,vol,semi=0,tim=0,q=.68,sprd=.5,mode=0,col=0): p=f'osc{i}_'; return {p+'mode':3,p+'m0':tim,p+'m1':0,p+'m2':0,p+'m3':sprd,p+'m4':q,p+'lvl':vol,p+'semi':semi,p+'sprm':mode,p+'colm':col,p+'spr':.5}
def F(cut,res,env=.5,key=.5,model=0,typ=1): return dict(cut1=C(cut),res1=res,env1_m=2*env-1,key1=KEY*(2*key-1),fmod1=model,type1=typ)
KEY=2
def EV(n,a,d,s,r,v=None): 
    q={f'env{n}_a':max(a,.001),f'env{n}_d':max(d,.005),f'env{n}_s':s,f'env{n}_r':max(r,.005)}
    if v is not None: q['env0_v']=v
    return q
OFFR=dict(rv_mr=.05,rv_md=0,rv_pd=0)
def REV(g=.3,t=.5,c=.5): return dict(rm=g,rs=t,rv_co=2*c-1,**OFFR)
def DLY(m=.25,t=.38,f=.6): return dict(dm=m,dt=2*t*t,df=f*f,dl_hi=.4,dl_lo=.15,dl_lk=1,dl_pp=0)
def CHO(m=.4,d=.35,sp=.2): return dict(cho=m,ch_dp=d,ch_rt=20*sp*sp,ch_dl=18,ch_fb=0,ch_st=0)
def LFO(rate,sh=0): return dict(lfo1_sh=sh,lfo1_rt=rate)
VEL=.5; NOF=dict(cut1=19912,type1=1,pvar=0)
SAW,SIN,TRI,SQR,PNK=0,1,2,3,4
fx=lambda *t:{f'fx{i+1}':x for i,x in enumerate(t)}
def mod(i,s,d,a): return {f'mod{i}_src':s,f'mod{i}_dst':d,f'mod{i}_amt':a}
B=dict(pvar=0,osc1_rst=0)
RATE=lambda x:100*x**4
def sounds():
    dW=lambda o:1+8*(o-1)+3; dSy=1+5
    return [
    ('Saw Bass',{**WF(1,SAW,.9),**WF(2,SQR,.6,-12),**F(.42,.45,.72),**EV(1,0,.6,.1,.2),**EV(0,0,1.5,.8,.15,VEL)}),
    ('Filter Lead',{**WF(1,SAW,.8),**WF(2,SAW,.6,0,.03),**F(.55,.35,.62,.6,1),**EV(1,0,.8,.3,.3),**EV(0,0,2,.9,.3,VEL),**LFO(RATE(.5)),**fx(5,6),**DLY(),**REV(.2),**mod(1,1,31,.01)}),
    ('PWM Pad',{**WF(1,SQR,.7,0,-.02,pw=.35),**WF(2,SQR,.7,0,.02,pw=.6),**F(.6,.15,.5,.5,2),**EV(0,1.5,3,.9,2,.6*2-1),**LFO(RATE(.25)),**fx(3,6),**CHO(),**REV(.35,.65),**mod(1,1,dW(1),.2),**mod(2,1,dW(2),-.2)}),
    ('Super Saw',{**WF(1,SAW,.8,dens=.8,spr=.45),**WF(2,SAW,.6,-12,dens=.4,spr=.35),**F(.8,.1),**EV(0,.01,2,.9,.5,VEL),**fx(6),**REV(.25)}),
    ('Reso Pluck',{**RS(1,1,0,.3,.66),**EV(0,0,4,0,.6,VEL),**fx(6),**REV(.3)}),
    ('Stiff Bell',{**RS(1,1,12,.15,.8,.95,1),**RS(2,.5,0,.6,.75,.5,0,1),**EV(0,0,8,0,3,VEL),**fx(5,6),**DLY(.2,.45,.6),**REV(.35,.7)}),
    ('Sync Lead',{**WF(1,SAW,.9,sync=.25),**F(.78,.2,.5,.5,3),**EV(3,0,1,.2,.3),**EV(0,0,2,.9,.2,VEL),**mod(1,9,dSy,.35)}),
    ('Noise Sweep',{**WF(1,PNK,.9),**WF(2,SAW,.35,-12),**F(.5,.5,.5,.5,0,12),**EV(0,.5,2,1,1,VEL),**LFO(RATE(.35),1),**fx(1),**dict(ph_mx=.5,ph_dp=.3,ph_rt=.45,ph_fb=.3,ph_fq=.5,ph_q=.5,ph_ph=.5,ph_sh=1,ph_st=1,ph_md=1),**mod(1,1,25,.2)}),
    ('Drive Keys',{**WF(1,SQR,.8,pw=.3),**WF(2,TRI,.6,12),**F(.45,.3,.68,.6,4),**EV(1,0,.5,0,.3),**EV(0,0,2,.3,.3,.8),**fx(4,6),**dict(dr_ty=0,dr_am=.45,dr_mx=1,dr_gn=-4,dr_tn=1),**REV(.2)}),
    ('Flanged Strings',{**WF(1,SAW,.7,dens=.5,spr=.3),**WF(2,SAW,.5,12,.02),**F(.7,.05),**EV(0,.4,2,.95,.8,.2),**fx(2,6),**dict(fl_mx=.45,fl_dp=.4,fl_rt=20*.3**4,fl_fb=.1,fl_dl=25.1*.16,fl_ph=.5,fl_sh=1),**REV(.35,.6)})]
PH=[(t,d,n,v) for s,t,d,n,w,v,j in V if s==1]; LEN=17.
def play(L,phrase=PH,length=LEN,f='/tmp/v.f32'):
    t=''
    for n,p in L:
        t+='S\n'+''.join(f'P {k} {v}\n' for k,v in {**B,**p}.items())+''.join('N %g %g %d %d\n'%q for q in phrase)+f'E {length}\n'
    r=subprocess.run(['./vergleich',f],input=t,text=True,capture_output=True); 
    if r.stderr: print(r.stderr[:300])
    return np.fromfile(f,'f4').reshape(len(L),-1,2)
OFFS=2.0
def dev(s): t=(s-1)*18; return np.asarray(G[int((t+OFFS)*sr):int((t+OFFS+LEN)*sr)],float)
dB=lambda v:20*np.log10(np.asarray(v)+1e-9); rms=lambda z:float(dB(np.sqrt((z**2).mean())))

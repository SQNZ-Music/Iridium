# Vergleicht Messung 6 mit dem Nachspiel aus mess6.cpp: python3 cmp6.py aufnahme.npy nachspiel.f32
import numpy as np,json,sys,os
A=np.load(sys.argv[1],mmap_mode='r'); B=np.memmap(sys.argv[2],dtype='<f4').reshape(-1,2); sr=48000
P=json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'mess67.json')))['6']; off=.3208958; dB=lambda v:20*np.log10(np.asarray(v)+1e-9)
def H(z,fr):
    n=len(z); w=np.blackman(n); t=np.arange(n)/sr
    return np.array([np.sqrt(sum(abs((z[:,c]*w*np.exp(-2j*np.pi*q*t)).sum())**2 for c in (0,1)))*2/w.sum() if q<20000 else 0 for q in fr])
N={1:'SinMod SawSquare SinSaw',2:'Modulo Skew0 Skew.5',3:'Skew.75 Skew1 F0=0',4:'F0=.5 F0=1 HiCut0',5:'HiCut.3 HiCut.6 HiCut1',6:'Stretch Stiffness Exciter',7:'QC0 QC.66 QC1',8:'Spek.5 Spek.75 Spek.75KT0',9:'Drive Reduce Truncate',10:'Drive'}
g=None
def run(verb=False):
    global g; out={}
    for s in range(1,11):
        I=[p for p in P if p[0]==s]
        for i,p in enumerate(I):
            f=440*2**((p[3]-69)/12); o,d=(.01,.12) if s<8 else (.2,min(.6,p[2]-.25)) ; fr=[f*k for k in range(1,25)]
            seg=lambda X,b:np.asarray(X[int((p[1]+b+o)*sr):int((p[1]+b+o+d)*sr)],float)
            a,b=dB(H(seg(A,off),fr)),dB(H(seg(B,0),fr)); ok=(a>-75)&(a>a.max()-45)
            if ok.any(): out[s,i]=(b-a)[ok],a,b,p
    return out
R=run(); g=np.median(np.concatenate([v[0] for k,v in R.items() if k[0]==4])); print('Grundabstand (Resonator) %.2f dB'%g)
for s in range(1,11):
    nn=N[s].split()
    for o in range(len(nn)):
        r=[R[k] for k in R if k[0]==s and (s==10 or k[1]//6==o)]
        if not r: print(s,nn[o],'stumm'); continue
        q=np.concatenate([x[0] for x in r])-g; print('%2d %-11s Versatz %6.2f dB  Streuung %.2f  schlimmster %.1f | je Stufe %s'%(s,nn[o],np.median(q),np.sqrt(((q-np.median(q))**2).mean()),abs(q-np.median(q)).max(),' '.join('%.1f'%np.median(x[0]-g) for x in r)))

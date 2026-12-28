from an4 import *
B=np.fromfile('/tmp/o3.f32','f4').reshape(-1,2).astype(float); b=lambda s,q,o=.7,d=1.2:B[int((40*s+2*q+o)*sr):int((40*s+2*q+o+d)*sr),1]
C=2*C0
off=np.median(dB(harm(g(0,0,1,.3,1.2),4*C0*2**(-.23/1200),60))-dB(harm(b(0,0,.3,1.2),4*C0,60))); print('Pegelversatz',off)
N=['Stimmen','Res 25','Res 50','Res 90','Res 100','HP 24','BP 24','sat','dirty','Spread']
for s in range(10):
    nt=C0 if 1<=s<=4 else 4*C0 if s in(0,9) else C; ct={C0:-.372,C:-.36,4*C0:-.23}[nt]; E=[]
    for q in range(17):
        if s==9 or (s==0 and 0<q<9): 
            if s==0: E.append(round(float(dB(np.sqrt((g(0,q,1,.2,1.3)**2).mean()))-dB(np.sqrt((b(0,q,.2,1.3)**2).mean()))-off),2)); 
            continue
        o,d=(.2,1.3) if s==0 else (.7,1.2); x=dB(harm(g(s,q,1,o,d),nt*2**(ct/1200),340)); y=dB(harm(b(s,q,o,d),nt,340))+off; m=min(len(x),len(y)); x=x[:m];y=y[:m]; ok=(x>max(-95,x.max()-60))&(nt*np.arange(1,m+1)<14000)
        if s in(5,6): ok[:3]=False
        e=(y-x)[ok]; E.append((round(float(np.median(e)),2),round(float(np.percentile(abs(e),90)),1)) if len(e) else None)
    print(N[s],E)
for q in(0,8,12,16):
    F=[]
    for X,k in((g(9,q,1,.1,1.0),2**(-.23/1200)),(b(9,q,.1,1.0),1)):
        w=np.hanning(len(X)); Z=abs(np.fft.rfft(X*w,len(X)*8)); fr=np.fft.rfftfreq(len(X)*8,1/sr)/(4*C0*k); r=[]
        for lo,hi in((.9,1.1),(1.9,3.4),(3.5 if q>14 else 2.9,8)): i=(fr>lo)&(fr<hi); r.append((round(fr[i][Z[i].argmax()],3),round(float(dB(Z[i].max()/w.sum()*2)),1)))
        F.append(r)
    print('Spread',FULL[q],*F)

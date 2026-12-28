import sys
from an5 import *
SR=int(sys.argv[1]) if len(sys.argv)>1 else 48000
B=np.fromfile(f'/tmp/o4{"" if SR==48000 else "b"}.f32','f4').reshape(-1,2).astype(float)
def har(x,f,N,r): w=np.blackman(len(x)); t=np.arange(len(x))/r; return np.array([2*abs((x*w*np.exp(-2j*np.pi*f*k*t)).sum())/w.sum() for k in range(1,N+1) if f*k<20000])
b=lambda s,q,o=.7,d=1.2:B[int((40*s+2*q+o)*SR):int((40*s+2*q+o+d)*SR),1]
f=130.8001454; F=130.8128
off=dB(har(g(0,0),f,1,sr))[0]-dB(har(b(0,0),F,1,SR))[0]; print('Versatz',off)
N=['FM Linear','FM Quad','FM dB','Feedback','','','','True FM','Ring','AM']
for s in(0,1,2,3,7,8,9):
    E=[]
    for q in range(17):
        x=dB(har(g(s,q),f,100,sr)); y=dB(har(b(s,q),F,100,SR))+off; ok=x>max(-75,x.max()-50); e=(y-x)[ok]; E.append((round(float(np.median(abs(e))),2),round(float(np.percentile(abs(e),90)),1)) if len(e) else None)
    print(N[s],E)
r=[]
for q in range(17):
    x=b(4,q); n=len(x); X=abs(np.fft.rfft(x*np.hanning(n),4*n)); r.append(round(np.fft.rfftfreq(4*n,1/SR)[X.argmax()]/65.4064,3))
print('Ratio',r)
rms=lambda x:float(dB(np.sqrt((x**2).mean())))
for s in(5,6):
    print('Attack' if s==5 else 'Decay')
    for q in(1,4,7,10,13,16): print(FULL[q],[(round(rms(g(s,q,1,o,.05)),1),round(rms(b(s,q,o,.05))+off,1)) for o in(.05,.1,.2,.4,.8,1.5)])

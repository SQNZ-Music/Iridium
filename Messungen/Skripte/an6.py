import numpy as np
from an import harm,dB,f0x,sr
A=np.load('rec6.npy').astype(float); T6=[2.00454+40*s for s in range(10)]
CW,CV=[0,32,48,64,80,96],[1,64,83,102,114,127]; AW,AV=[0,25,51,76,102,127],[1,25,51,76,102,127]
g=lambda s,w,v,c=1,o=.2,d=.62: A[int((T6[s]+6*w+v+o)*sr):int((T6[s]+6*w+v+o+d)*sr),c]
law=lambda x:8.1758*2**(11.25*x)
def U(fr,fc,FS=44100): return 1j*np.tan(np.pi*fr/FS)/np.tan(np.pi*min(fc,17950)/FS)
F0=65.40639*2**(-.36/1200)

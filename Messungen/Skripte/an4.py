import numpy as np
from an import harm,dB,f0x,sr
from an2 import U,law
A=np.load('rec4.npy').astype(float); T0=[12.304+40*s for s in range(10)]
FULL=[0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127]; FINE=list(range(41,58)); C0=32.703196
g=lambda s,q,c=1,o=.7,d=1.2: A[int((T0[s]+2*q+o)*sr):int((T0[s]+2*q+o+d)*sr),c]

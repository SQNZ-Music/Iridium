import numpy as np
from an import harm,dB,f0x,sr
A=np.load('rec5.npy').astype(float); T5=[.0230+40*s for s in range(10)]
FULL=[0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127]
g=lambda s,q,c=1,o=.7,d=1.2: A[int((T5[s]+2*q+o)*sr):int((T5[s]+2*q+o+d)*sr),c]
def on(s,note_g=1): 
    c=int((T5[s]-.3)*sr); m=np.abs(A[max(0,c):c+int(.8*sr)]).max(1); return (max(0,c)+np.argmax(m>.01))/sr

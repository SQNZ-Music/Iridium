from an2 import *
from scipy.optimize import least_squares
def fit(h,fr,fc0,win=.2):
    ok=(fr<6*fc0)&(h>-75); best=None
    def mod(p): u=U(fr,fc0*2**(p[1]/12)); return p[2]-dB(abs((u*u+1.992*u+1)*(u*u+abs(p[0])*u+1)))
    for k0 in (.002,.02,.1,.5,1.2,1.9):
        for d in(-.2,0,.2):
            r=least_squares(lambda p:(mod(p)-h)[ok],[k0,d,h[1]],loss='soft_l1',f_scale=.3,x_scale=[.01,.02,1])
            if best is None or r.cost<best.cost: best=r
    p=best.x; return abs(p[0]),p[1],p[2],np.sqrt(np.mean((mod(p)-h)[ok]**2))
n=np.arange(1,341)

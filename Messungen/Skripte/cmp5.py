from an6 import *
B=np.fromfile('/tmp/o5.f32','f4').reshape(-1,2).astype(float); b=lambda s,w,v,o=.2,d=.62:B[int((40*s+6*w+v+o)*sr):int((40*s+6*w+v+o+d)*sr),1]
F=65.40639; h0,y0=dB(harm(g(0,0,0),F0,200)),dB(harm(b(0,0,0),F,200)); off=np.median((h0-y0)[:20]); print('Versatz',off,'Unterschied Saegezahn',np.percentile(abs(h0-y0-off),90))
rms=lambda x:float(dB(np.sqrt(((x-x.mean())**2).mean())))
for s,nm in enumerate(['Largo','Nave','PPG','Quantum','Drive','Gain','Comb +','Comb -','Bits','Ring']):
    print(nm,'(Median / 90 % Abweichung der Teiltoene in dB, Pegelunterschied)')
    for w in range(6):
        r=[]
        for v in range(6):
            x=dB(harm(g(s,w,v),F0,60)); y=dB(harm(b(s,w,v),F,60))+off; ok=x>max(-85,x.max()-60); e=(y-x)[ok]; r.append('%5.2f/%5.1f %+5.1f'%(np.median(abs(e)) if len(e) else 0,np.percentile(abs(e),90) if len(e) else 0,rms(b(s,w,v))+off-rms(g(s,w,v))))
        print('  ',' | '.join(r))

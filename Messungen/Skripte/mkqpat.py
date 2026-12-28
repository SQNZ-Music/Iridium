import struct, math
def fld(s): return s.encode('ascii')[:32].ljust(32,b'\0')
env=lambda t: math.log(1+t/.06)/math.log(1000)
def patch(name,ps):
    h=struct.pack('<II',0x0033ECB4,11)+fld(name)+fld('Osmia')+fld('Osmia Messung')+b'\0'*128
    h+=struct.pack('<HH',len(ps),0)+b'\0'*192+struct.pack('<HHI',0,0,0)+bytes([1,0,0,0])+b'\0'*72
    assert len(h)==512
    return h+b''.join(struct.pack('<f',v)+fld(n)+fld(hint) for n,v,hint in ps)
def base(typ,hint,a=0.0,d=0.0,s=1.0,r=env(.05)):
    return [('Osc1Type',typ,hint),('Osc1CoarsePitch',24,''),('Osc1FinePitch',.5,''),('Osc1Keytrack',.75,''),('Osc1Vol',1,''),('Osc1Pan',.5,''),('Osc2Vol',0,''),('Osc3Vol',0,''),
      ('PitchVariation',0,''),('EnvelopeVariation',0,''),('PolyMonoMode',0,'Poly'),('GlideOnOff',0,'Off'),
      ('AmpEnvDelay',0,''),('AmpEnvAttack',a,''),('AmpEnvDecay',d,''),('AmpEnvSustain',s,''),('AmpEnvRelease',r,''),('AmpEnvAttackCurve',1,'RC'),('AmpEnvDecayCurve',0,'Exp'),('AmpEnvReleaseCurve',0,'Exp'),('AmpVeloAmount',.5,'')]
byp=[('FilterState',1,'Bypass')]
def filt(res): return [('FilterState',0,'Active'),('Filter12Type',3,''),('Filter1CutOff',1,''),('Filter1Reso',res,''),('Filter1Keytrack',.5,''),('Filter1EnvAmount',.5,''),('Filter1VeloAmount',.5,'')]
def mod(idx,dst,amt): return [('MatrixOnOff1',1,'Active'),('MatrixSrc1',14,'Wheel'),('MatrixDst1',idx,dst),('MatrixAmount1',(amt+1)/2,'')]
W=(1,'Waveform'); R=(3,'Resonator')
P={ 'Mess 1 Toene':[(n,1.0 if n=='AmpVeloAmount' else v,h) for n,v,h in base(*W)]+byp, 'Mess 2 Filter':base(*W)+filt(0)+mod(99,'Filter1 Cutoff',-1), 'Mess 3-7 Resonanz Link':base(*W)+filt(.75)+mod(99,'Filter1 Cutoff',-1),
    'Mess 8 Huellkurve':base(*W,a=env(1),d=env(2),s=.5,r=env(2))+byp, 'Mess 9 Warp':base(*W)+byp+mod(0,'WF1 Warp',1), 'Mess 10 Resonator':base(*R)+byp+mod(0,'RS1 Timbre',1) }
for n,p in P.items(): open(f'Iridium-Messpresets/{n}.qpat','wb').write(patch(n,p))
# Gegenprobe: einlesen wie im Format beschrieben
import glob
for f in sorted(glob.glob('Iridium-Messpresets/*')):
    b=open(f,'rb').read(); n=struct.unpack_from('<H',b,232)[0]; assert len(b)==512+68*n
    d={b[512+68*i+4:512+68*i+36].rstrip(b'\0').decode():(round(struct.unpack_from('<f',b,512+68*i)[0],4),b[512+68*i+36:512+68*i+68].rstrip(b'\0').decode()) for i in range(n)}
    print(f.split('/')[-1],len(b),'v',struct.unpack_from('<I',b,4)[0],'inst',b[436],{k:d[k] for k in('Osc1Type','FilterState','MatrixDst1','MatrixAmount1','AmpEnvAttack') if k in d})

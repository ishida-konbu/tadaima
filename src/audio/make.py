import numpy as np, wave,sys,math
from numpy.fft import rfft, irfft, rfftfreq
R=48000
N=15*R
rng=np.random.default_rng(943466)
def n(sec): return int(round(sec*R))
def time(sec): return np.arange(n(sec))/R
def arr(x): return np.asarray(x)
def smooth(x):
 x=np.clip(x,0,1)
 return x*x*(3-2*x)
def window(x,a,b,c,d):return smooth((x-a)/(b-a))*(1-smooth((x-c)/(d-c)))
def rms(x):return np.sqrt(np.mean(np.square(x)))
def db(x):return 20*np.log10(np.maximum(x,1e-10))
def amp(v):return 10**(v*.05)
def norm(s):return s/rms(s)
u=rng.uniform
rand=rng.standard_normal
t=time(15)
def phase(freq):return 2*np.pi/R*np.cumsum(freq)
def osc(t,f,p=0):return np.sin(2*np.pi*f*t+p)
def noise(t, points):
 # Equal energy per octave if all gains are even.
 ff=rfftfreq(len(t),1/R)
 spec=np.interp(np.log(np.maximum(1,ff)),np.log(points[::2]),points[1::2])
 W=rfft(rand(len(t)))*amp(spec)/np.sqrt(np.maximum(8,ff))
 W[0]=0
 return norm(irfft(W,n=len(t)))
def low(w,hz,order=2):
 ff=rfftfreq(len(w),1/R)
 return irfft(rfft(w)/np.sqrt(1+(ff/hz)**(2*order)),n=len(w))
def modified(w, points):
 ff=rfftfreq(len(w),1/R)
 spec=np.interp(np.log(np.maximum(1,ff)),np.log(points[::2]),points[1::2])
 return irfft(rfft(w)*amp(spec),n=len(w))
def env(t,start,attack,tail):
 s=np.maximum(0,t-start)
 return (1-np.exp(-s/attack))*np.exp(-s/tail)
def add(track,sec,s):
 i=n(sec)
 left=max(0,-i)
 right=min(len(track)-i,len(s))
 if right>left:track[i+left:i+right]+=s[left:right]
def stereo(w,x=0):
 return np.asarray([w*np.sqrt(1-x),w*np.sqrt(1+x)])
def space(dur=0.5, predelay=.012, width=.65,seed=77):
 # Dense room response following a sparse cluster of directional wall reflections.
 rr=np.random.default_rng(seed)
 ts=time(dur+predelay)
 H=np.zeros((2,len(ts)))
 decay=10**(-3*(ts-predelay)/dur)
 on=smooth((ts-predelay)/(.035*dur+.004))
 for c in range(2):
  noise=rr.standard_normal(len(ts))
  trail=low(noise,5700,1)*10**(-4*ts/dur)+.66*low(noise,1800,1)*10**(-1.3*ts/dur)+.45*low(noise,600,2)
  H[c]=norm(trail*on*decay)/np.sqrt(len(ts))*.58
 for i in range(38):
  tau=predelay+rr.uniform(0,.11*dur)*(i/38)**.45
  pan=rr.uniform(-.99,.99)
  lag=pan*.00057
  g=rr.choice([1,-1])*rr.uniform(.5,1.5)*10**(-5*(tau-predelay)/dur)/np.sqrt(38)
  for c in range(2):
   loc=n(tau+lag*(1-c))
   H[c,loc]+=g*np.sqrt(1+pan*(2*c-1))
 for c in range(2):
  H[c]=modified(H[c],[15,-32,75,-2,290,1,900,1,3200,-3,6000,-9,16000,-26])
  H[c]/=np.linalg.norm(H[c])
 return width*H+(1-width)*H[::-1]
def reverb(w,H):
 size=2**math.ceil(math.log2(len(w)+H.shape[1]))
 return irfft(rfft(w,n=size)*rfft(H,n=size),n=size)[:,:len(w)+H.shape[1]-1]
inside=space(.49,.0033,.89,128);room=space(.85,.007,.94,43)
length=space(2.32,.068,.98,234);deep=space(4.95,.177,.94,523)
def put(bus,sec,w,dB=-24,x=0,send=.33,H=inside,delay=0):
 # ITD with high-frequency pinna shadowing. Use the same source in the room reflections.
 w=w*amp(dB)
 if send:
  rev=reverb(w,H)*send
  for ch in range(2):add(bus[ch],sec+delay,rev[ch])
 for ch in range(2):
  v=(ch*2-1)*x
  z=w if v>=0 else low(w,15000*2**(v*2.0),1)
  add(bus[ch],sec+(-min(v,0)*.00053),z*np.sqrt(1+v*.80))
def bus():return np.zeros((2,N))
air,exterior,feet,clocks,cups,resonance,shift=tuple(bus() for _ in range(7))
# Subtle rising and falling air rumble, reflected wind, condenser noise, wall hum.
def wash(b, pts, dB, spread, sway, pan=0):
 a=noise(t,pts);l=noise(t,pts);r=noise(t,pts)
 b+=amp(dB)*arr([np.sqrt(1-pan),np.sqrt(1+pan)])[:,None]*(np.sqrt(1-spread**2)*a+spread*arr([l,r]))*sway
wash(air,[1,-90,22,-23,42,0,95,-1,150,-9,400,-11,900,-17,3100,-21,6800,-24,13200,-33,20000,-65],-40,.52,1+.13*osc(t,.39,1)+.08*osc(t,.83,5),-.12)
wash(air,[1,-90,42,-10,173,0,335,-1,663,-6,1130,-11,3100,-10,8500,-10,14600,-17,23000,-65],-49,.86,1+.07*osc(t,.66,4)+.03*osc(t,1.85,3))
fan=0
for j,freq in enumerate([49.96,99.97,150.03,199.89,251.11,299.79,353.3,398.91,501.63,902.22]):
 p=u(0,6.2)
 fan+=amp([-10,0,-10,-7,-19,-15,-13,-23,-27,-31][j])*osc(t,freq,p+.18*osc(t,.5,u(0,6.2)))*(1+.16*osc(t,.59,p))
put(air,0,fan,-45,.35,.58,room)
# Traffic outside and vehicle drifting past in the street.
wash(exterior,[1,-90,30,-25,61,-6,118,-3,330,0,650,-5,1280,-7,2250,-9,3800,-14,6000,-20,10000,-27,21000,-65],-38,.52,1+.12*osc(t,.42,.2)+.087*osc(t,.63,2))
for a,c in [(2,0),(14.8,1)]:
 z=(t-a)/1.61
 dist=np.sqrt(1+z*z)
 sweep=z/dist
 passby=(1/dist**1.55)*window(t,a-5,a-3.5,a+3.5,a+5)
 tire=noise(t,[1,-90,51,-25,120,-1,290,1,460,-1,950,0,1390,3,2800,-2,4100,-8,5600,-16,13000,-42])
 tire*=1+.08*osc(t,2.4)+.03*osc(t,7.1)
 motor=phase((1-.045*sweep)*(82.16+t*.97))
 car=.68*np.sin(motor)+.26*np.sin(1.998*motor+.35)+.36*np.sin(3*motor)+.18*np.sin(5*motor)+.14*np.sin(9*motor)+.08*np.sin(10*motor)+tire
 exterior+=stereo(car*(-1)**c*passby,(1-2*c)*.62*sweep)*amp(-36.5)
# Small bird chirps outside, with realistic breaks and inflection.
def chirp(sec,f,dur,lvl,pan):
 q=time(dur)
 z=q/dur
 f0=f*(.82+.40*smooth(z/.4)-.29*smooth((z-.36)/.59)+.016*osc(q,36,.9)+.006*osc(q,91,1.8))
 p=phase(f0)
 w=(np.sin(p)+.13*np.sin(2.01*p)+.04*np.sin(3*p)+.08*noise(q,[200,-50,1800,-5,3700,0,5000,-18,9200,-38]))*window(z,0,.12,.51,1)*(.85+.15*osc(q,45))
 put(exterior,sec,w,lvl+1.65,pan,.76,room,.028)
for e in [(.43,3100,.127,-49.5,-.41),(.62,3030,.09,-51,-.42),(1.64,2680,.175,-51,.49),(1.95,2620,.146,-52,.46),(3.04,3140,.13,-52,-.53),(3.24,3035,.099,-50,-.55),(4.79,3030,.114,-50,-.49),(13.78,3090,.127,-49.5,-.41),(13.97,3030,.09,-51,-.42)]:chirp(*e)
# Fabric brushing against the wooden floor, brief weight transfer between heel and toe, timber resonance.
def mode(q,start,f,attack,tail,p=0):return np.sin(2*np.pi*(q-start)*f+p)*env(q,start,attack,tail)
for j,a in enumerate([.65,1.47,2.30,3.14,4,4.94,6.05]):
 q=time(1.15)
 side=(-1)**(j+1)
 sec=a-.32
 scale=u(.95,1.04)
 vol=[-.9,.2,-.3,.8,-.7,.35,-1.7][j]
 pan=side*u(.14,.23)
 for k in range(2):
  p=.32+k*u(.076,.129)
  r=u(.76,1.11)*[1,.48][k]
  # Soft pressure cavity and the first few modes of the flooring.
  lowbody=noise(q,[1,-70,30,-18,68,-2,140,0,270,-10,750,-21,1400,-38,3500,-58])
  thunk=lowbody*env(q,p,.0025,.032)*.94
  thunk+=.83*mode(q,p+.001,u(57,66),.004,.063,u(0,1))+.61*mode(q,p+.004,94*scale,.0022,.060)+.54*mode(q,p,133*scale,.0009,.038)
  thunk+=.24*mode(q,p+.003,215*scale,.002,.046)+.16*mode(q,p,276*scale,.004,.026)+.11*mode(q,p+.0021,364*scale,.001,.035)+.054*mode(q,p+.0013,581,.001,.022)
  thunk+=.255*noise(q,[1,-80,145,-25,400,-3,890,0,2600,-9,4200,-22,11000,-40])*env(q,p,.00078,.017)
  put(feet,sec,thunk*r,-19.6+vol,pan,.34,inside)
  if j>=3:put(feet,sec+.044+.009*(j-3)**2,low(thunk,1850),-42+vol,pan*.5,.92,length)
 # Cloth swish before and underneath impact.
 for k in range(3):
  friction=noise(q,[1,-60,84,-20,225,-5,430,-2,890,-1,1300,0,1850,-3,2880,-3.2,4800,-7,8500,-14,14000,-29,22000,-44])
  micro=np.clip(.90+.23*noise(q,[1,0,55,0,280,-11,1230,-26,5000,-48]),.17,1.75)
  trail=[.149,.282,.406][k]+u(-.029,.027)
  dur=[.082,.051,.062][k]*u(.76,1.7)
  flutter=friction*micro*window(q,trail-.048,trail+.009,trail+dur*.25,trail+dur)
  put(feet,sec,flutter,[-42,-34,-38][k]+vol+u(-2,1.9),pan,.38,inside)
 # Sweeping cotton rustle close to lens.
 brush=noise(q,[1,-90,115,-21,240,-7,430,0,810,-6,1930,-8,3980,-10,8100,-20,15000,-35])
 put(feet,sec,brush*window(q,.04,.156,.207,.35)*(.75+.25*osc(q,18,2)),-39+vol,pan*2,.19)
 # Tiny floorboard clicks near the loaded foot.
 if j in (0,1,3,5,6):
  creak=0
  for e in range([3,6,2,3,5,8,3][j]):
   p=.43+e*.009+u(0,.008)
   creak+=u(.6,1.2)*(mode(q,p,u(670,1110),.0002,.005)+.43*mode(q,p,u(1180,2050),.0005,.0033)+mode(q,p+.0003,344,.0009,.011))
  put(feet,sec,creak,-44+vol,pan,.41)
# Two alternately tuned catches of a spring wall movement, followed by its delayed reflection down the hallway.
def tick(hi):
 q=time(.26)
 a=1.0 if hi else .827
 w=0
 for k,start in enumerate([.0,.0114,.0188,.047]):
  w+=[1,.62,.38,.09][k]*(mode(q,start,1370*a,.00016,.0056)+.55*mode(q,start,2210*a,.00013,.0048)+.48*mode(q,start,3522,.00008,.0024)+.62*mode(q,start,617*a,.00019,.012)+.7*noise(q,[1,-90,384,-19,1200,0,5800,-1,16000,-19])*env(q,start,.00018,.0043))
 w+=.27*mode(q,.011,493*a,.0005,.018)+.119*mode(q,.023,3764*a,.0002,.025)
 return w
ticks=[tick(False),tick(True)]
for j in list(range(11))+[13,14]:
 sec=.236+j
 s=smooth((j-2)/8) if j<12 else 0
 w=ticks[j%2]
 put(clocks,sec,low(w,7900/(1+3*s)),(-24.0 if j>12 else -29.8)-3.5*s,.32,.54+1.20*s,room if s<.3 else length,.012+s*.31)
 if s>0:
  put(clocks,sec+.048+.461*s,low(w,3500),-34.5+.6*s,-.42,.95,deep)
  put(clocks,sec+.127+.653*s,low(w,1900),-42.4+.6*s,.54,.95,length)
# A small water glass against wood. The quiet sound from far away first reappears at our elbow.
q=time(1.49)
china=0
for k,pos in enumerate([0,.033,.157]):
 w=.68*mode(q,pos,645,.0006,.024)+.5*mode(q,pos,296,.00025,.027)+.43*mode(q,pos,862,.00036,.012)
 w+=noise(q,[1,-80,150,-15,970,0,3200,1,7000,-2,15200,-18])*env(q,pos,.00009,.0045)
 for f,A,D in [(1153,.34,.117),(1574,.45,.287),(1581,.255,.235),(2552,.166,.19),(3650,.094,.081),(4938,.079,.083),(7210,.07,.042),(9274,.04,.025)]:
  w+=A*np.sin(2*np.pi*(q-pos)*f+0.43*osc(q-pos,4.75)*np.exp(-4*(q-pos)))*env(q,pos,.00037,D)
 china+=w*[1,.47,.16][k]
for sec,level,x in [(.045,-35.4,-.14),(13.045,-26.35,-.45)]:
 put(cups,sec,china,level,x,.55 if sec<1 else .34,room)
 wood=.93*mode(q,.004,246,.00077,.049)+.61*mode(q,.006,281,.0014,.034)+.45*mode(q,.006,529,.00086,.032)
 put(cups,sec-.008,wood,level-2,x*.43,.42,inside)
# Impossible space opens. Draw out room harmonics in the resonance of the space.
s=smooth((t-2.72)/8.25)
g=window(t,1.88,10.72,10.94,11.06)**1.24
exterior*=1-.94*s
air*=1-.55*s
wash(resonance,[1,-90,22,-28,32,-5,48,0,68,-4,94,-5,133,-10,163,-9,210,-15,400,-21,680,-27,1200,-36,3400,-58],-23,.28,g*(1+.14*osc(t,.47)+.09*osc(t,2)))
wash(resonance,[1,-90,44,-31,81,-10,123,0,161,-1,182,-6,201,1,260,-13,404,-20,616,-15,690,-19,1830,-26,4300,-29,8200,-49],-30.4,.71,g*(.89+.11*osc(t,.64)))
for j,(f,v,sl,pan) in enumerate([(44,-20,.07,.07),(44.78,-25,-.011,-.14),(70.29,-25,-.088,.23),(95.8,-27,-.047,-.19),(98.2,-26,.04,.23),(140.58,-29,-.096,-.42),(143.2,-31,-.059,.43),(192.59,-31,-.046,-.24),(196.7,-31,.038,.21),(281.2,-34,-.075,-.33),(383.9,-37,-.045,-.31),(389.4,-37,.043,.67),(574.2,-39,-.065,-.59),(605,-43,-.07,.22),(764,-44,-.032,-.44)]):
 f0=f*(1+sl*s+.0027*osc(t,u(.25,.56),u(0,6))+.00045*osc(t,u(1.1,2.1),u(0,6)))
 p=phase(f0)+u(0,6.28)
 env1=g**u(.76,1.56)*(.82+.17*osc(t,u(.13,.66),u(0,6))+.075*osc(t,u(1.15,1.91),u(0,6)))
 resonance+=stereo(np.sin(p)*env1*amp(v),pan)
# Accelerating air as gap widens and tail stretches.
faint=window(t,3.55,9.12,10.77,10.991)
wash(resonance,[1,-90,38,-41,82,-11,210,-3,402,0,900,-7,1440,-10,2130,-9,3200,-20,8100,-41],-32.5,.86,faint*(.86+.14*osc(t,.36)+.08*osc(t,1.53)))
p=phase(683.3*(1-.293*s)+2.8*osc(t,.72))
resonance+=(arr([np.sin(p),np.sin(p+1.08)])+arr([np.sin(2.013*p),np.sin(2.013*p-.62)])*.42)*faint**1.88*amp(-43)
# Pause. Contraction begins at 12.45, comes to a stop at 12.88.
still=window(t,10.896,10.972,12.795,12.92)
ret=smooth((t-12.756)/.144)
air*=1-.89*still;exterior*=1-.98*still
clocks*=1-.99*still; resonance*=1-.99*still
air*=1+1.46*ret;exterior*=1+15.67*ret
q=time(1.29)
z=q/.43
pass0=window(z,0,.79,.86,1.09)
p=phase(72+65*z*z-93*smooth((z-.69)/.31))
body=(np.sin(p)+.44*np.sin(p*1.99+.3)+.22*np.sin(p*2.97+.43)+.19*np.sin(p*4.14))*pass0
put(shift,12.45,body,-19.7,.03,.24,inside)
for k,(a,b,c,d,level,pan,pts) in enumerate([
(0,.64,.79,1.04,-23,-.21,[1,-90,26,-25,42,-1,80,0,130,-2,190,-9,390,-14,990,-33,3700,-60]),
(.13,.74,.84,1.06,-24,.43,[1,-90,71,-27,138,-3,230,0,410,-3,880,-11,2000,-24,9700,-56]),
(.21,.82,.85,1.03,-28,-.62,[1,-80,96,-20,288,-3,460,0,950,-6,1400,-9,2100,-12,5600,-29,9400,-45]),
(.52,.83,.89,1.02,-31,.13,[1,-90,190,-18,820,0,2600,-1,4800,-7,8500,-16,18300,-31])
]):
 w=noise(q,pts)*window(z,a,b,c,d)
 put(shift,12.45,w,level,pan,.36,inside)
# The soft low-end puff at the end of the contraction.
w=.88*mode(q,.401,52,.008,.061)+.46*mode(q,.394,87,.004,.064)+.4*mode(q,.395,132,.003,.048)
put(shift,12.45,w,-18,.03,.29,room)
# A few settling cracks in the old chair at the end of the contraction.
q=time(.42)
timber=0
for i in range(7):
  p=[.002,.017,.021,.026,.035,.071,.074][i]
  timber+=[.33,.79,.73,.66,.36,.34,.24][i]*(.54*mode(q,p,760,.00029,.008)+.43*mode(q,p,1395,.00034,.007)+mode(q,p,365,.00048,.019)+.85*mode(q,p+.0011,227,.001,.029)+.31*noise(q,[1,-60,530,-1,2300,-2,5460,-15,17000,-31])*env(q,p,.00023,.0046))
put(cups,12.886,timber,-29.3,.18,.31,inside)
# Mix. Subsonic rolloff and soft, linked peak control.
tracks=[air,exterior,feet,clocks,cups,resonance,shift]
for b in tracks:print('peak, mean',np.round([db(np.max(np.abs(b))),db(rms(b))],1))
mix=sum(tracks)
mix=arr([modified(w,[1,-80,17,-35,27,-10,32,-6,40,-2,65,0,144,0,1000,0,5600,0,13000,-1.5,17500,-4,22000,-18]) for w in mix])
mix*=window(t,0,.015,14.954,15)
level=float(sys.argv[1]) if len(sys.argv)>1 else 3.8
mix*=amp(level)
peak=np.max(np.abs(mix),axis=0)+1e-12
threshold=amp(-6.5)
over=np.maximum(0,peak-threshold)
mix*=(np.minimum(peak,threshold)+.266*np.tanh(over/.266))/peak
for j in range(30):
 w=mix[:,j*24000:(j+1)*24000]
 print(j/2,np.round([db(np.max(abs(w))),db(rms(w))],2))
with wave.open('room.wav','wb') as a:
 a.setparams((2,2,R,N,'NONE',''))
 a.writeframes(np.round(32766*mix+rng.uniform(-.49,.49,mix.shape)).T.astype('<i2').tobytes())

import cv2, numpy as np, sys
v=cv2.VideoCapture(sys.argv[1])
motion, bright=[],[]
prev=None
while True:
 ok,f=v.read()
 if not ok: break
 g=cv2.resize(cv2.cvtColor(f,cv2.COLOR_BGR2GRAY),(400,225),interpolation=cv2.INTER_AREA)
 if prev is not None: motion.append(cv2.absdiff(g,prev).mean())
 bright.append(g.mean())
 prev=g
v.release()
print('Decoded video frames',len(bright))
print('Adjacent frame average pixel changes every second. Min, median, max, peak time, mean brightness')
for i in range(15):
 m=motion[i*30:i*30+30]
 print(i,*(round(float(x),2) for x in (min(m),np.median(m),max(m),i+(np.argmax(m)+1)/30,np.mean(bright[i*30:i*30+30]))))
assert len(bright)==450 and min(motion)>0 and min(bright)>8

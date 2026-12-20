"""Original stereo water Foley generated offline at the app's native cue rate."""
from pathlib import Path
import math
import random
import sys
import wave
import array

RATE = 24000

def sea_soundscape(root):
    root = Path(root)
    root.mkdir(parents=True, exist_ok=True)
    # duration, low wash, spray, droplets, contact, pull length
    presets = [
        (1.21, 1.15, .68, 242, .06, .50), # 23: crossing the water line
        (1.04, .48, .73, 125, .04, .27),  # 24: draining water
        (.75, .75, .31, 54, .09, .35),    # 25-26: slow strokes
        (.69, .67, .37, 49, .07, .33),
        (.61, .96, .78, 104, .035, .22),  # 27-28: overhead arm re-entry
        (.65, 1.11, .74, 110, .042, .24),
        (5.20, .75, .27, 122, .00, .00),  # 29: crossfaded surface loop
        (.29, .27, .65, 41, .04, .14)     # 30: the lighter foot splash
    ]
    for ident,(length,body,air,bubbles,contact,tail) in enumerate(presets,23):
        rng=random.Random(8461+ident*177)
        seam=RATE//2 if ident==29 else 0
        frames=round(RATE*length)
        count=frames+seam
        left=[0.0]*count
        right=[0.0]*count
        bass=mid=dull=whirl=slow=detail=0.
        for i in range(count):
            t=i/RATE
            f=rng.uniform(-1,1)
            bass+=.024*(f-bass)
            mid+=.116*(f-mid)
            dull+=.51*(f-dull)
            whirl+=.011*(rng.uniform(-1,1)-whirl)
            slow+=.0038*(whirl-slow)
            detail+=.23*(rng.uniform(-1,1)-detail)
            if seam:
                wavelet=.60+.18*math.sin(3.42*t)+.13*math.cos(6.22*t+.93)
                swell=wavelet*(.84+2.51*abs(whirl))
                spray=wavelet*(.30+4.6*abs(slow))
            else:
                a=t/max(.01,contact)
                attack=(1-math.exp(-a*4.3))
                swell=attack*math.exp(-t/tail*1.53)*(.53+.47*math.sin(10*t+1.69)**2)
                spray=attack*(math.exp(-abs(t-contact)*18)+.47*math.exp(-t/tail*1.6))
                if ident==23:
                    spray+=.67*math.exp(-abs(t-.22)*17)
                    swell+=.58*math.exp(-abs(t-.21)*11)
                if ident==24:
                    spray+=.49*math.exp(-abs(t-.29)*19)+.30*math.exp(-abs(t-.53)*26)
            lo=body*swell*((bass-slow)*2.76+(mid-bass)*.64)
            hi=air*spray*((dull-mid)*.66+(f-dull)*.084)
            broad=lo+hi
            space=(.37*body*swell*whirl+.16*air*spray*detail)
            left[i]=broad+space
            right[i]=broad-space
        # Short chirped resonances in small groups, with separate stereo
        # positions and decay times for droplets and submerged air bubbles.
        for event in range(bubbles):
            when=(rng.random()*length if seam else min(length-.006,contact*.52+rng.expovariate(2.4/length)))
            start=int(RATE*when)
            natural=math.exp(rng.uniform(math.log(190),math.log(3850)))
            span=rng.uniform(.014,.059)*(780/natural)**.37
            amp=(.019 if seam else .067)*rng.uniform(.41,1.28)*(.85 if natural>1900 else 1.2)
            if not seam:amp*=math.exp(-when/(length*.75))
            p=rng.uniform(-.77,.77)
            dt=math.tau*natural/RATE
            ang=0.
            for j in range(min(int(span*RATE),count-start)):
                time=j/(span*RATE)
                ang+=dt*(1+.32*time)
                d=amp*math.sin(ang)*math.exp(-4.3*time)*min(1,j/9)
                left[start+j]+=d*(1+p)
                right[start+j]+=d*(1-p)
        if seam:
            for channel in (left,right):
                for j in range(seam):
                    k=j/seam
                    channel[j]=channel[j+frames]*math.cos(math.pi*k/2)+channel[j]*math.sin(math.pi*k/2)
        gain=.87/max(.02,max(abs(x) for channel in (left,right) for x in channel))
        payload=array.array('h')
        for i in range(frames):
            env=gain*(1 if seam else min(1,i/85,(frames-i)/640))
            for v in (left[i],right[i]):payload.append(int(31300*math.tanh(v*env*1.25)))
        if sys.byteorder!='little':payload.byteswap()
        with wave.open(str(root/f'{ident}.wav'),'wb') as wav:
            wav.setparams((2,2,RATE,0,'NONE',''))
            wav.writeframes(payload.tobytes())

if __name__=='__main__':
    sea_soundscape(sys.argv[1])

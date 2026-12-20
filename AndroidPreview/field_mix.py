"""Render short game sound effects offline, at 24 kHz, with a restrained mix ceiling."""
import math,random,struct,wave
from pathlib import Path
from FieldClips import takes

SR=24000
def samples(raw):
    return [t[0]/32768 for t in struct.iter_unpack('<h',raw)]
def read(path):
    with wave.open(str(path)) as f:
        assert f.getframerate()==SR and f.getsampwidth()==2
        return samples(f.readframes(f.getnframes())), f.getnchannels()
def write(path, data, channels=2):
    with wave.open(str(path),'wb') as f:
        f.setparams((channels,2,SR,0,'NONE','not compressed'))
        f.writeframes(struct.pack('<'+'h'*len(data),*(int(max(-.963,min(.963,v))*32767) for v in data)))
def limited(x):
    a=abs(x)
    return x if a<=.58 else math.copysign(.58+.375*math.tanh((a-.58)/.375),x)
def take(a,t):
    i=int(t)
    if t<0 or i>=len(a)-1:return 0
    return a[i]+(a[i+1]-a[i])*(t-i)
def layer(source,target,ids):
    target.mkdir(exist_ok=True)
    # takes() contains signed S16LE bytes, never individual amplitude samples.
    carbine,heavy,compact,tail=map(samples,takes())
    # Only the first event from each recording is used. One attack per shot.
    for slot in ids:
        src,channels=read(source/f'{slot}.wav')
        assert channels==2
        trigger={0:carbine,9:carbine,6:heavy,8:heavy,10:compact,11:heavy,12:carbine,13:heavy}[slot]
        rate={0:1.07,9:1.012,6:.96,8:1.038,10:1.19,11:.89,12:1.14,13:.92}[slot]
        gains={0:.53,9:.58,6:.55,8:.52,10:.50,11:.43,12:.48,13:.51}
        out=[]; body=0.;shimmer=0.
        for i in range(len(src)//2):
            dry=take(trigger,i*rate)
            body+=.103*(dry-body)
            top=take(tail,i*rate*.84)
            shimmer+=.36*(top-shimmer)
            blast=(dry+.29*body)*gains[slot]+.14*(top-shimmer)+.29*shimmer
            for ch in (0,1):
                # Preserve the supplied mix. Taper repeated tails on fast cues.
                direct=src[2*i+ch]*(.80 if slot<10 else .68)
                if slot in (10,11,12,13) and i>1550:
                    direct*=.23+.77*math.exp(-(i-1550)/790)
                reflection=take(trigger,(i-625-104*ch)*rate)*.114
                out.append(limited(direct+blast+reflection))
        for ch in (0,1):
            data=out[ch::2]
            bias=abs(sum(data)/len(data))
            rms=math.sqrt(sum(x*x for x in data)/len(data))
            hot=sum(abs(x)>.94 for x in data)/len(data)
            if bias>.005 or rms<.01 or rms>.29 or hot>.01:
                raise ValueError(f'Check mix {slot} channel {ch} bias={bias:.6f} rms={rms:.5f} hot={hot:.5f}')
        write(target/f'{slot}.wav',out)
def accessories(target):
    action,channels=read(target/'3.wav')
    assert channels==1
    pull=action[:11600]
    for i in range(430):pull[-i-1]*=i/430
    write(target/'3.wav',pull,1)
    seat=action[17940:21900]
    for i in range(108):
        seat[i]*=i/108
        seat[-i-1]*=i/108
    write(target/'15.wav',[limited(x*1.25) for x in seat],1)
    # Metallic first contact, lower second rebound and a short final roll.
    rng=random.Random(127)
    brass=[]
    for i in range(8640):
        v=0.
        for start,gain in ((0,1),(.161,.36),(.226,.141),(.281,.073)):
            t=i/SR-start
            if t>=0:
                v+=gain*min(1,t*4000)*(.57*math.sin(t*math.tau*3183)*math.exp(-39*t)
                    +.274*math.sin(t*math.tau*4377)*math.exp(-64*t)
                    +.172*math.sin(t*math.tau*7590)*math.exp(-43*t)
                    +rng.uniform(-.42,.42)*math.exp(-470*t))
        brass.extend((v*.58,v*.91))
    write(target/'14.wav',brass)
    layer_src=samples(takes()[-1])
    # Separate stereo ambience for court, indoor hall and street.
    for location,(delay,decay,amt) in enumerate(((.035,.12,.38),(.014,.174,.42),(.082,.105,.26),(.128,.157,.205))):
        buf=[0.]*(SR*2)
        for ch in (0,1):
            for tap in range(32):
                offset=int(SR*(delay+tap*.0139+rng.random()*.007+ch*.0031))
                level=amt*math.exp(-tap*.0139/decay)*rng.choice([-1.,1.])
                lo=0.
                for i,s in enumerate(layer_src):
                    lo+=.24*(s-lo)
                    buf[2*(offset+i)+ch]+=level*(lo+.09*s)
        write(target/f'{16+location}.wav',buf)
    # CI only uses an existing non-private sound in this slot. The
    # offline mixer inserts the user's own sample before the final signature.
    alt,channels=read(target/'11.wav')
    assert channels==2
    write(target/'20.wav',alt)
    # Short procedural splashes and vest feedback. No microphone or network.
    for slot,seconds in ((21,.39),(22,.24)):
        mix=[]
        for ch in range(2):
            buf=[0.]*int(seconds*SR)
            for k in range(22 if slot==21 else 3):
                when=int(SR*rng.random()*(.19 if slot==21 else .025))
                freq=rng.uniform(420,1600) if slot==21 else rng.uniform(89,140)
                low=0.
                for n in range(len(buf)-when):
                    t=n/SR
                    low+= (.25 if slot==21 else .07)*(rng.uniform(-1,1)-low)
                    env=min(t*670,1)*math.exp(-t*(32 if slot==21 else 24))
                    ph=math.tau*freq*t*(1+(.89 if slot==21 else -1.8)*t)
                    buf[when+n]+=env*(low*.62+math.sin(ph)*(.076 if slot==21 else .48))
            mix.append(buf)
        write(target/f'{slot}.wav',[limited(x) for pair in zip(*mix) for x in pair])
if __name__=='__main__':
    import sys
    layer(Path(sys.argv[1]),Path(sys.argv[2]),[0,6,8,9])

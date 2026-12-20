"""Pack the glyph index, credited ElevenLabs mixes, and original feedback sounds offline."""
import math, base64, re, random
from pathlib import Path
import struct
import sys
import wave

out = Path(sys.argv[1])
source = Path(__file__).resolve().parents[1] / "UE5/AimLabUE/Source/AimLabUE"
letters = sorted({ord(c) for h in source.glob("Range*") for c in h.read_text(encoding="utf-8") if ord(c) >= 127} | set(range(32, 127)))
assert len(letters) <= 441, "Enlarge glyph atlas"
(out / "Glyphs.java").write_text("package com.aimlab.trainer.surf;\n"
    "final class Glyphs { static final int[] LIST={" + ",".join(map(str, letters)) + "}; }\n")
sounds = out / "assets"
sounds.mkdir(exist_ok=True)
# Bake stereo into the offline SoundPool clips. A centred direct signal
# preserves mono playback. Filtered taps have different delays on each side.
def pcm(source):
    return [p[0]/32768 for p in struct.iter_unpack('<h', source)]
def mix_court(cue, frames, click):
    signal=pcm(frames)
    n=len(signal)+int(24000*.38)
    low=body=0.
    direct=[0.]*n
    walls=[0.]*n
    for j,v in enumerate(signal):
        low+=.072*(v-low)
        body+=.59*(v-body)
        direct[j]=v+.235*(v-body)+low*(.27 if cue==6 else .12)
        walls[j]=body-.49*low
    # Soft mechanical movement after the initial transient, from the reload cue.
    offset={0:64,6:91,7:73,10:49,11:109,12:37,13:86}[cue]*24
    for j in range(24*88):
        direct[offset+j]+=(click[j+24*53]-click[j+24*52])*.116*min(j/65,1,(24*88-j)/420)
    channels=[]
    for side in (0,1):
        out=direct.copy()
        # First reflections off the two facing walls, then the far wall.
        taps=[(13.2, .178),(31.7,.128),(57.5,.081),(92.7,.047)] if not side else [
              (19.1,.163),(26.9,.114),(49.8,.092),(83.1,.056)]
        rng=random.Random(1000+side+cue*2)
        for j in range(37):
            delay=58.+j*8.4+rng.random()*6
            taps.append((delay,rng.choice([-1,1])*.066*math.exp(-(delay-58)/108)))
        for ms,amt in taps:
            off=int(ms*24)
            for j in range(len(signal)):
                out[j+off]+=amt*walls[j]
        channels.append(out)
    peak=max(max(abs(v) for v in data) for data in channels)
    buf=bytearray()
    for l,r in zip(*channels):
        buf.extend(struct.pack('<hh',*(int(math.tanh(v*1.12/peak)*35900) for v in (l,r))))
    return buf
def save(i, frames, channels=1):
    with wave.open(str(sounds / f"{i}.wav"), "wb") as file:
        file.setparams((channels,2,24000,0,"NONE","not compressed"))
        file.writeframes(frames)
reloadCue=(source/"RangeLoad.inl").read_text().split("{",1)[1].split("}",1)[0]
reloadBytes=base64.b64decode("".join(re.findall(r'"([^"]+)"',reloadCue)),validate=True)
save(3,reloadBytes)
bank=(source/"RangeSounds.inl").read_text().split("{",1)[1].split("}",1)[0].split(",")
assert len(bank)==3
for i,clip in zip((0,6,7),bank):
    frames=base64.b64decode("".join(re.findall(r'"([^"]+)"',clip)), validate=True)
    assert 18000<len(frames)<24000
    save(i,mix_court(i,frames,pcm(reloadBytes)),2)
rng=random.Random(32)
for k,duration in [(1,.19),(2,.28),(4,.08),(5,.58)]:
    frames=bytearray()
    for i in range(int(duration*24000)):
        t=i/24000
        noise=rng.uniform(-1,1)
        if k in (1,2):
            # A short metallic plate response sits under the gunshot.
            a=max(0,t-.052)
            freq=1550 if k==1 else 2040
            v=0 if t<.052 else sum(math.sin(math.tau*freq*m*a)*math.exp(-a*r) for m,r in [(1,24),(1.38,43),(2.2,78)])*.11
        elif k==4:
            v=0
            for offset in [0,.024]:
                a=t-offset
                if 0<=a<.11:
                    v+=(noise*.65+math.sin(math.tau*(640-a*5200)*a)*.29+math.sin(9214*a)*.12)*math.exp(-a*67)
        else:
            v=sum(.26*math.sin(math.tau*f*(t-o))*math.exp(-(t-o)*9) for o,f in [(0,660),(.13,880),(.24,1320)] if t>=o)
        frames.extend(struct.pack("<h",int(21500*min(1,max(-1,v))*min(1,(duration-t)*90))))
    save(k,frames)

# CI exercises both sample slots with the standard soundtrack.
# A private build may supply its own short stereo cues at packaging time.
for original,variant in ((6,8),(0,9)):
    (sounds/f"{variant}.wav").write_bytes((sounds/f"{original}.wav").read_bytes())

# Original field-game mixes from two CC0 recordings, shared with the UE project.
bonus = (source / "RangeBonus.inl").read_text().split("{",1)[1].split("}",1)[0].split(",")
assert len(bonus)==2
for i,clip in enumerate(bonus,10):
    frames=base64.b64decode("".join(re.findall(r'"([^"]+)"',clip)),validate=True)
    assert len(frames)==21600
    save(i,mix_court(i,frames,pcm(reloadBytes)),2)
    # B3 is a shorter, brighter cut. L6 has a slower, layered chamber tail.
    source_pcm=pcm(frames)
    speed=1.146 if i==10 else .862
    cut=bytearray()
    low=0
    for n in range(int((len(source_pcm)-1)/speed)):
        t=n*speed
        j=int(t)
        dry=source_pcm[j]+(source_pcm[j+1]-source_pcm[j])*(t-j)
        low+=.205*(dry-low)
        if i==10:
            sample=(dry-.44*low)*math.exp(-n/3800)
        else:
            sample=dry*.62+low*.54+(.22*source_pcm[j-514] if j>=514 else 0)
        cut.extend(struct.pack('<h',int(max(-1,min(1,sample))*30600)))
    save(i+2,mix_court(i+2,cut,pcm(reloadBytes)),2)
from field_mix import accessories, layer
layer(sounds, sounds, (0,6,8,9,10,11,12,13))
accessories(sounds)

from ocean_audio import sea_soundscape
sea_soundscape(sounds)

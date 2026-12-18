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
(out / "Glyphs.java").write_text("package com.aimlab.trainer.vista;\n"
    "final class Glyphs { static final int[] LIST={" + ",".join(map(str, letters)) + "}; }\n")
sounds = out / "assets"
sounds.mkdir(exist_ok=True)
def save(i, frames):
    with wave.open(str(sounds / f"{i}.wav"), "wb") as file:
        file.setparams((1,2,24000,0,"NONE","not compressed"))
        file.writeframes(frames)
bank=(source/"RangeSounds.inl").read_text().split("{",1)[1].split("}",1)[0].split(",")
assert len(bank)==3
for i,clip in zip((0,6,7),bank):
    frames=base64.b64decode("".join(re.findall(r'"([^"]+)"',clip)), validate=True)
    assert 18000<len(frames)<24000
    save(i,frames)
reloadCue=(source/"RangeLoad.inl").read_text().split("{",1)[1].split("}",1)[0]
save(3,base64.b64decode("".join(re.findall(r'"([^"]+)"',reloadCue)),validate=True))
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

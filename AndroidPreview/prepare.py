"""Create the type atlas index and six original UI sounds. No external assets."""
import math
from pathlib import Path
import struct
import sys
import wave

out = Path(sys.argv[1])
source = Path(__file__).resolve().parents[1] / "UE5/AimLabUE/Source/AimLabUE"
letters = sorted({ord(c) for h in source.glob("Range*.h") for c in h.read_text(encoding="utf-8") if ord(c) >= 127} | set(range(32, 127)))
assert len(letters) <= 441, "Enlarge glyph atlas"
(out / "Glyphs.java").write_text("package com.aimlab.trainer.preview;\n"
    "final class Glyphs { static final int[] LIST={" + ",".join(map(str, letters)) + "}; }\n")
sounds = out / "assets"
sounds.mkdir(exist_ok=True)
for k, (tone,end,duration) in enumerate([(420,77,.086),(880,1175,.105),(1318,1760,.19),
                                        (233,699,.36),(622,777,.069),(659,988,.40)]):
    rate = 24000
    frames = bytearray()
    for i in range(int(duration*rate)):
        t = i/rate
        fade = min(1, t*500) * (1 - t/duration)**2
        phase = 2 * math.pi * (tone*t + (end-tone)*t*t/(2*duration))
        val = math.sin(phase) + .23*math.sin(2*phase) + .17*math.sin(1.5*phase)
        frames.extend(struct.pack("<h",int(11800*fade*val)))
    with wave.open(str(sounds / f"{k}.wav"), "wb") as file:
        file.setparams((1,2,rate,0,"NONE","not compressed"))
        file.writeframes(frames)

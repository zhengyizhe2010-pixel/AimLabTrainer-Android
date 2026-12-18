"""Produce only a temporary test atlas. Android uses its system fonts."""
import sys, pathlib, struct
from PIL import Image,ImageDraw,ImageFont
head=pathlib.Path(__file__).resolve().parents[1]/"UE5/AimLabUE/Source/AimLabUE"
letters=sorted(set("".join(f.read_text() for f in head.glob("Range*.h"))+"".join(map(chr,range(32,127))))-set("\r\n\t"))
assert len(letters)<=441
font=ImageFont.truetype("/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc",36,index=2)
sheet=Image.new("L",(1024,1024))
d=ImageDraw.Draw(sheet)
for i,g in enumerate(letters):
    d.text((48*(i%21)+24,48*(i//21)+22),g,fill=255,font=font,anchor="mm")
with open(sys.argv[1],"wb") as out:
    out.write(struct.pack("<i",len(letters)))
    for c in letters:out.write(struct.pack("<i",ord(c)))
    for c in letters:out.write(struct.pack("<f",font.getlength(c)))
    out.write(sheet.tobytes())

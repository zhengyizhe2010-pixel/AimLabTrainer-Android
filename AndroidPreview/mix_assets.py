"""Add five private rifle cues to an unsigned Studio build, before signing.
Never upload original recordings or the signing identity to the repository.
"""
from pathlib import Path
import io, struct, sys, wave, zipfile
base, directory, target = map(Path,sys.argv[1:])
names = {f"assets/{i}.wav" for i in (0,6,8,9,20)}
if base.resolve()==target.resolve(): raise ValueError("Use a separate output path")
with zipfile.ZipFile(base) as template, zipfile.ZipFile(target,"w") as result:
    assert "META-INF/MANIFEST.MF" not in template.namelist()
    assert names.issubset(template.namelist()) and "lib/arm64-v8a/libloft.so" in template.namelist()
    for entry in template.infolist():
        item=entry.filename
        data=template.read(item)
        if item in names:
            data=(directory/Path(item).name).read_bytes()
            with wave.open(io.BytesIO(data)) as cue:
                assert cue.getsampwidth()==2 and cue.getframerate()==24000 and cue.getnchannels()==2
                assert 4800<=cue.getnframes()<=(84000 if item=="assets/20.wav" else 36000)
            assert entry.compress_type==zipfile.ZIP_STORED
        new=zipfile.ZipInfo(item,entry.date_time)
        new.compress_type=entry.compress_type
        new.external_attr=entry.external_attr
        if new.compress_type==zipfile.ZIP_STORED:
            multiple=16384 if item.endswith(".so") else 4
            padding=(-(result.fp.tell()+30+len(item.encode())+4))%multiple
            new.extra=struct.pack("<HH",0x5354,padding)+bytes(padding)
        result.writestr(new,data)
with zipfile.ZipFile(target) as check:
    assert check.testzip() is None
    print("Built AimLab Studio audio package with",len(names),"rifle cues.")

"""Pack verified CC0 textures for an offline OpenGL ES 3 array.
Only the build machine needs a network connection. No plug-in code is downloaded.
"""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import os
import subprocess
import sys
from PIL import Image
index = json.loads(Path(__file__).with_name("materials.json").read_text(encoding="utf-8"))
cache = Path(os.environ.get("LOFT_TEXTURE_CACHE",str(Path(sys.argv[1])/"art-cache")))
output = Path(sys.argv[1])/"assets"
output.mkdir(parents=True,exist_ok=True)
cache.mkdir(parents=True,exist_ok=True)
def fetch(job):
    path,url,expected = job
    assert url.startswith("https://dl.polyhaven.org/file/ph-assets/")
    if not path.exists() or hashlib.sha256(path.read_bytes()).hexdigest()!=expected:
        subprocess.run(["curl","--fail","--silent","--show-error","--location","--max-time","65",
            "--retry","2","--user-agent","AimLabTrainer/2.3 (noncommercial game art)",
            "-o",str(path),url],check=True)
    if hashlib.sha256(path.read_bytes()).hexdigest()!=expected:
        raise RuntimeError(f"Texture hash mismatch: {path.name}")
jobs=[]
for spec in index[:-1]:
    for k in ("Diffuse","arm","nor_gl"):
        jobs.append((cache/(spec["name"]+"-"+k+".jpg"),*spec[k]))
jobs.append((cache/"sky.jpg",*index[-1]["sky"]))
for part in ('leaves_diff','leaves_alpha'):
    jobs.append((cache/("tree_small_02-"+part+".jpg"),*index[-1][part]))
with ThreadPoolExecutor(max_workers=5) as pool:
    list(pool.map(fetch,jobs))
def decode(p):
    with Image.open(p) as im:
        return im.convert("RGB").resize((768,768),Image.Resampling.LANCZOS)
def layer(i,raw):
    assert len(raw)==768*768*4
    (output/f"ph{i}.bin").write_bytes(raw)
for i,spec in enumerate(index[:-1]):
    base,nor,packed=[decode(cache/(spec["name"]+"-"+k+".jpg")) for k in ("Diffuse","nor_gl","arm")]
    # Store ambient occlusion with base colour and roughness with tangent normals.
    layer(2*i,Image.merge("RGBA",(*base.split(),packed.getchannel("R"))).tobytes())
    layer(2*i+1,Image.merge("RGBA",(*nor.split(),packed.getchannel("G"))).tobytes())
layer(20,decode(cache/"sky.jpg").convert("RGBA").tobytes())
leaves=decode(cache/"tree_small_02-leaves_diff.jpg")
opacity=decode(cache/"tree_small_02-leaves_alpha.jpg").getchannel('R')
layer(21,Image.merge('RGBA',(*leaves.split(),opacity)).tobytes())
print("Packed 10 PBR materials and sky, verified source SHA-256s")

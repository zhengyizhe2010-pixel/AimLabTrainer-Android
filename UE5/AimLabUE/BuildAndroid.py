"""Build the Unreal Editor module, cook the Entry map and archive a UE Android APK."""
import argparse
import json
import os
from pathlib import Path
import platform
import subprocess
import sys
import zipfile

def run():
    root = Path(__file__).resolve().parent
    project = root / "AimLabUE.uproject"
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--engine", type=Path, default=os.environ.get("UE_ROOT"))
    args.add_argument("--output", type=Path, default=root / "Saved" / "AndroidBuild")
    args.add_argument("--check", action="store_true", help="Check project metadata without calling Unreal")
    opt = args.parse_args()
    info = json.loads(project.read_text(encoding="utf-8"))
    expected = info["EngineAssociation"]
    config = (root / "Config/DefaultEngine.ini").read_text(encoding="utf-8").splitlines()
    required = ("PackageName=com.aimlab.trainer.ue5", "StoreVersion=250", "VersionDisplayName=2.50",
                "bPackageDataInsideApk=True", "bBuildForArm64=True", "GameDefaultMap=/Engine/Maps/Entry")
    for setting in required:
        if setting not in config:
            sys.exit("Check the Android profile setting " + setting)
    print("UE", expected, "Android ARM64 project configuration OK", flush=True)
    if opt.check:
        return
    if not opt.engine:
        args.error("Supply --engine or UE_ROOT for a licensed installation with Android support.")
    engine = opt.engine.resolve() / "Engine"
    version = json.loads((engine / "Build/Build.version").read_text(encoding="utf-8"))
    if f"{version['MajorVersion']}.{version['MinorVersion']}" != expected:
        args.error(f"Select UE {expected} for this project.")
    host = platform.system()
    folder = engine / "Build/BatchFiles"
    if host == "Windows":
        build, uat, target = folder/"Build.bat", folder/"RunUAT.bat", "Win64"
    elif host in ("Linux","Darwin"):
        target = "Mac" if host == "Darwin" else "Linux"
        build, uat = folder/target/"Build.sh", folder/"RunUAT.sh"
    else:
        args.error("Unsupported Unreal build host")
    for tool in (build,uat):
        if not tool.is_file():
            sys.exit(f"Missing {tool}")
    dest = opt.output.resolve()
    dest.mkdir(exist_ok=True,parents=True)
    common = [f"-project={project}", "-NoHotReloadFromIDE", "-utf8output"]
    subprocess.run([str(build),"AimLabUEEditor",target,"Development",*common],cwd=root,check=True)
    subprocess.run([str(uat),"BuildCookRun",*common,"-noP4","-unattended","-build","-cook",
                    "-platform=Android","-clientconfig=Development","-cookflavor=ASTC",
                    "-map=/Engine/Maps/Entry","-pak","-stage","-package","-archive",
                    f"-archivedirectory={dest}"],cwd=root,check=True)
    for apk in dest.rglob("*.apk"):
        with zipfile.ZipFile(apk) as z:
            if "lib/arm64-v8a/libUnreal.so" in z.namelist() and z.testzip() is None:
                print("Archived ARM64 Unreal package",apk)
                return
    sys.exit("No complete ARM64 APK containing libUnreal.so in the archive.")

if __name__ == "__main__":
    run()

from pathlib import Path
import hashlib, shutil
root=Path(__file__).resolve().parents[1]
build=root/".pio/build/n16r8"
out=root/"dist-wokwi"
out.mkdir(exist_ok=True)
for name in ("firmware.merged.bin","firmware.elf","firmware.bin"):
    shutil.copyfile(build/name,out/name)
for name in ("diagram.json","README.md","requirements.txt"):
    shutil.copyfile(root/name,out/name)
(out/"scripts").mkdir(exist_ok=True)
shutil.copyfile(root/"scripts/sim_client.py",out/"scripts/sim_client.py")
(out/".vscode").mkdir(exist_ok=True)
shutil.copyfile(root/".vscode/tasks.json",out/".vscode/tasks.json")
(out/"wokwi.toml").write_text('[wokwi]\nversion = 1\nfirmware = "firmware.merged.bin"\nelf = "firmware.elf"\nrfc2217ServerPort = 4000\n')
(out/"SHA256SUMS.txt").write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(out).as_posix()}\n" for p in sorted(out.rglob("*")) if p.is_file() and p.name!="SHA256SUMS.txt"))
print("L1-SIM PACKAGE PASS")

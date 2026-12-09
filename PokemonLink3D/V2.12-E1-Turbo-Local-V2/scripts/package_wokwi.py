from pathlib import Path
import shutil,hashlib
root=Path(__file__).resolve().parents[1]
build=root/".pio/build/n16r8"
out=root/"dist-wokwi"
out.mkdir(exist_ok=True)
for name in ("firmware.merged.bin","firmware.elf","firmware.bin"):
 shutil.copyfile(build/name,out/name)
for name in ("diagram.json","README.md"):
 shutil.copyfile(root/name,out/name)
shutil.copytree(root/"profiles",out/"profiles",dirs_exist_ok=True)
(out/"scripts").mkdir(exist_ok=True)
shutil.copyfile(root/"scripts/profile.py",out/"scripts/profile.py")
shutil.copyfile(root/"scripts/update_firmware.py",out/"scripts/update_firmware.py")
(out/".vscode").mkdir(exist_ok=True)
shutil.copyfile(root/".vscode/tasks.json",out/".vscode/tasks.json")
(out/"wokwi.toml").write_text('[wokwi]\nversion = 1\nfirmware = "firmware.merged.bin"\nelf = "firmware.elf"\n')
(out/"SHA256SUMS.txt").write_text("".join(f"{hashlib.sha256((out/n).read_bytes()).hexdigest()}  {n}\n" for n in ("firmware.merged.bin","firmware.elf","firmware.bin")))
assert all((out/n).is_file() for n in ("diagram.json","wokwi.toml","firmware.merged.bin","firmware.elf"))
print("WOKWI PACKAGE PASS:",out)

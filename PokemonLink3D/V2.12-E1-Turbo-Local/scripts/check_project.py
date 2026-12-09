from pathlib import Path
import json,configparser,tomllib,csv,copy
root=Path(__file__).resolve().parents[1]
old=root.parent/"V2.12-E1-Turbo"
ref=(old/"sketch/sketch.ino").read_text()
prefix=ref[:ref.index("// E1 Turbo:")].replace("// Pokemon Link 3D V2.12-E1 Turbo | single-file Arduino/Wokwi sketch.","// Pokemon Link 3D V2.12-E1 Turbo Local | original compact mesh.")
assert (root/"include/totodile_model.h").read_text()=="#pragma once\n"+prefix
assert (root/"include/renderer.h").read_text()=='#pragma once\n#include "totodile_model.h"\n'+(old/"turbo.inc").read_text()
assert "NV=1143, NF=2282, NG=1937" in prefix
fast=json.loads((root/"profiles/diagram.fast.json").read_text())
real=json.loads((root/"profiles/diagram.real.json").read_text())
old_diag=json.loads((old/"sketch/diagram.json").read_text())
assert fast["connections"]==real["connections"]==old_diag["connections"]
assert fast["parts"][0]["attrs"]=={"flashSize":"16","psramSize":"8","psramType":"octal","cpuFrequency":"32"}
assert real["parts"][0]["attrs"]["cpuFrequency"]=="max"
clone=copy.deepcopy(real);clone["parts"][0]["attrs"]["cpuFrequency"]="32"
assert clone==fast
assert json.loads((root/"diagram.json").read_text()) in (fast,real)
cfg=configparser.ConfigParser();cfg.read(root/"platformio.ini");env=cfg["env:n16r8"]
assert env["board"]=="esp32-s3-devkitc-1"
assert env["board_build.arduino.memory_type"]=="qio_opi" and env["board_build.psram_type"]=="opi"
assert env["board_upload.flash_size"]=="16MB" and "-DBOARD_HAS_PSRAM" in env["build_flags"]
assert env["board_build.f_cpu"]=="240000000L"
parts=list(csv.reader(x for x in (root/"partitions.csv").read_text().splitlines() if x and not x.startswith("#")))
end=0x9000
for name,typ,sub,offset,size,flags in parts:
 offset,size=int(offset,0),int(size,0)
 assert offset>=end and offset%0x1000==0 and size%0x1000==0
 if typ=="app":assert offset%0x10000==0 and size==int(env["board_upload.maximum_size"])
 end=offset+size
assert end==16*1024*1024
config=tomllib.loads((root/"wokwi.toml").read_text())["wokwi"]
assert config["version"]==1 and config["firmware"]==".pio/build/n16r8/firmware.merged.bin" and config["elf"]==".pio/build/n16r8/firmware.elf"
main=(root/"src/main.cpp").read_text()
assert "TURBO LOCAL READY" in main and "MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT" in main and "BENCH DONE" in main
print("LOCAL CONFIG PASS: identical model/renderer, 16 MiB partitions, QIO/OPI, FAST/REAL wiring, merged image path")

from pathlib import Path
import hashlib, shutil, struct, json, tomllib
root=Path(__file__).resolve().parents[1]
out=root/"dist-wokwi"
out.mkdir(exist_ok=True)
for board,offset,limit,chip in [("link",0,16*1024**2,9),("cyd",0x1000,4*1024**2,0)]:
    build=root/".pio/build"/board
    target=out/board;target.mkdir(exist_ok=True)
    data=(build/"firmware.merged.bin").read_bytes()
    elf=(build/"firmware.elf").read_bytes()
    assert 0x10000<len(data)<=limit
    assert data[offset]==data[0x10000]==0xe9
    assert struct.unpack_from("<H",data,offset+12)[0]==chip
    assert struct.unpack_from("<H",data,0x10000+12)[0]==chip
    assert data[0x8000:0x8002]==b"\xaa\x50"
    assert elf[:4]==b"\x7fELF" and struct.unpack_from("<H",elf,18)[0]==94
    for n in ("firmware.merged.bin","firmware.elf","firmware.bin"):
        shutil.copyfile(build/n,target/n)
    print(f"IMAGE PASS {board}: {len(data)} bytes, chip {chip}, bootloader {offset:#x}")
for p in ("README.md","diagram.json","requirements.txt",".vscode/tasks.json","scripts/sim_client.py","scripts/l2_client.py"):
    dst=out/p;dst.parent.mkdir(exist_ok=True,parents=True);shutil.copyfile(root/p,dst)
cfg=(root/"wokwi.toml").read_text().replace(".pio/build/","")
(out/"wokwi.toml").write_text(cfg)
parsed=tomllib.loads(cfg)
diagram=json.loads((out/"diagram.json").read_text())
assert [m["part"] for m in parsed["mcu"]]==[p["id"] for p in diagram["parts"][:2]]
assert [m["rfc2217ServerPort"] for m in parsed["mcu"]]==[4000,4001]
for m in parsed["mcu"]:
    assert (out/m["firmware"]).is_file() and (out/m["elf"]).is_file()
(out/"SHA256SUMS.txt").write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(out).as_posix()}\n" for p in sorted(out.rglob("*")) if p.is_file() and p.name!="SHA256SUMS.txt"))
print("L2 DUAL PACKAGE PASS")

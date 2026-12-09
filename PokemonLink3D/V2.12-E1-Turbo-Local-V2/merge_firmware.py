"""Merge exactly the images and offsets used by PlatformIO upload."""
Import("env")
from pathlib import Path
import subprocess

def merge_firmware(source, target, env):
    board = env.BoardConfig()
    build = Path(env.subst("$BUILD_DIR"))
    app = build / (env.subst("$PROGNAME") + ".bin")
    out = build / "firmware.merged.bin"
    esptool = Path(env.PioPlatform().get_package_dir("tool-esptoolpy")) / "esptool.py"
    images = [(offset, env.subst(str(path))) for offset, path in env.get("FLASH_EXTRA_IMAGES", [])]
    images.append((env.subst("$ESP32_APP_OFFSET"), str(app)))
    assert len(images) >= 3, f"Missing bootloader/partition images: {images}"
    cmd = [env.subst("$PYTHONEXE"), str(esptool), "--chip", board.get("build.mcu", "esp32s3"),
           "merge_bin", "-o", str(out), "--flash_mode", board.get("build.flash_mode", "qio"),
           "--flash_size", board.get("upload.flash_size", "16MB")]
    for offset, path in images:
        cmd += [hex(offset) if isinstance(offset, int) else str(offset), path]
    subprocess.check_call(cmd)
    if not out.is_file() or out.stat().st_size > 16 * 1024 * 1024:
        raise RuntimeError("Invalid merged image")
    print("WOKWI MERGED:", out, out.stat().st_size, "bytes")

env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_firmware)

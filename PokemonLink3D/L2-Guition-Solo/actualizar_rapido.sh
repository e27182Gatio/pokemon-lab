#!/bin/bash
# Ejecutar con bash actualizar.sh desde el ZIP extraído.
set -eu
cd "$(dirname "$0")"
port=${1:-/dev/cu.usbserial-110}
if [ ! -c "$port" ]; then echo "Puerto no disponible: $port. Revisa ls /dev/cu.*"; exit 1; fi
shasum -a 256 -c SHA256SUMS.txt
if [ ! -x .venv/bin/python ]; then python3 -m venv .venv; fi
source .venv/bin/activate
python -m pip install 'esptool>=5,<6' pyserial
version() {
python - "$port" "$1" <<'PY'
import sys, serial, time
from solo import query
with serial.Serial(sys.argv[1],115200,timeout=.5,write_timeout=3) as s:
    time.sleep(3)
    s.reset_input_buffer()
    query(s,"DEVICE","OK GUITION SOLO 1")
    v=query(s,"VERSION","OK VERSION ")
    print(v)
    if v.split()[2] not in sys.argv[2].split(",") or "sd=1" not in v.split():
        raise SystemExit("Comprueba la versión y la microSD. Proceso detenido.")
PY
}
version 1.3.0,1.4.0,1.4.1,1.5.0,1.6.0,1.7.0,1.8.0,1.9.0,2.0.0,2.1.0,2.2.0
dest="$HOME/Documents/PokemonLink-Backups/pre230-$(date +%Y%m%d-%H%M%S)"
echo "Respaldo privado en $dest"
python backup.py "$port" "$dest"
esp() { python -m esptool --chip esp32 -p "$port" -b 115200 "$@"; }
echo "Modo rápido. Se conservan los PK3. No se guarda una imagen completa de la flash."
esp read-flash 0x8000 0xc00 "$dest/particiones.bin"
python - "$dest/particiones.bin" <<'PY'
import struct,sys,pathlib
raw=pathlib.Path(sys.argv[1]).read_bytes()
if len(raw)!=3072 or not any(struct.unpack_from("<HBBII",raw,i)==(0x50aa,0,16,0x10000,0x140000) for i in range(0,3072,32)):
    raise SystemExit("Tabla de particiones diferente. No se instalará.")
if pathlib.Path("firmware.bin").stat().st_size>0x140000:
    raise SystemExit("Imagen demasiado grande.")
PY
read -r -p "Revisa los conteos y el respaldo. Escribe INSTALAR para actualizar: " answer
[ "$answer" = INSTALAR ] || exit 0
esp write-flash 0x10000 firmware.bin
esp verify-flash 0x10000 firmware.bin
sleep 2
version 2.3.0
python backup.py "$port" "$dest/despues"
python - "$dest" <<'PY'
import json,sys,pathlib
p=pathlib.Path(sys.argv[1])
def records(root):
    return {(b["bank"],e["slot"]):(root/e["file"]).read_bytes() for b in json.loads((root/"index.json").read_text()) for e in b["records"]}
before=records(p)
if before!=records(p/"despues"):
    raise SystemExit("Diferencia en registros. No escribas en las cajas. Conserva ambos respaldos.")
print("V2.3.0 verificada.",len(before),"registros sin cambios.")
PY

python sd.py --puerto "$port" cristal

# Pokémon Link · Guition Solo 1.4.0

Para la JC2432W328 con ESP32 clásico, flash de 4 MiB y Solo 1.3.0 funcional. Conserva ST7789, ajustes de color, orientación, NVS plsolo1/box, archivos /PL12/BxxA.BIN y BxxB.BIN y el protocolo USB. No requiere un S3. Cada caja tiene 30 casillas en dos páginas. IN0 usa la memoria interna y SD1 a SD8 usan microSD FAT32 o exFAT.

## Actualizar desde el ZIP de firmware en Mac

Cierra el monitor serial. Descomprime el ZIP y abre Terminal en la carpeta que contiene firmware.bin. Si ya tienes un entorno virtual con esptool 5 y pyserial, actívalo y omite la instalación.

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install 'esptool>=5,<6' pyserial
shasum -a 256 -c SHA256SUMS.txt
ls /dev/cu.*
```

Confirma el puerto. Con la V1.3.0 todavía instalada y la tarjeta puesta, exporta las nueve cajas a una carpeta nueva. Durante la lectura deja libre la pantalla. Comprueba que index.json y los PK3 esperados estén presentes. El respaldo exporta registros ocupados y su posición. Para conservar también el historial, copia la carpeta PL12 desde la tarjeta con la placa apagada.

```bash
port=/dev/cu.usbserial-110
dest="$HOME/Documents/PokemonLink-Backups/solo-$(date +%Y%m%d-%H%M%S)"
python backup.py "$port" "$dest" &&
python -m esptool --chip esp32 -p "$port" -b 115200 read-flash 0 0x400000 "$dest/flash130.bin" &&
python -m esptool --chip esp32 -p "$port" -b 115200 verify-flash 0 "$dest/flash130.bin"
```

Solo si la verificación y el inventario son correctos, con la tabla de particiones de Solo 1.3.0 sin modificar, instala únicamente la aplicación. No uses erase-flash. Conserva la copia privada de la flash.

```bash
python -m esptool --chip esp32 -p "$port" -b 115200 write-flash 0x10000 firmware.bin &&
python solo.py "$port" --box 1
```

## Prueba en la placa

En Serial USB Terminal, 115200 8N1, terminación LF, envía DEVICE, VERSION, BANK 1, STATUS y GET 1 por separado. VERSION informa del medio activo, estado de la SD y detección del touch. SDTEST vuelve a IN0. CALIBRATE inicia la calibración si el controlador I2C responde. Toca las dos cruces soltando entre ellas. La consola registra las coordenadas al tocar.

- Toca una casilla ocupada para ver la ficha, con naturaleza, movimientos, IV y EV. El nivel y los PS se muestran para registros de equipo de 100 bytes. La estrella marca los shiny.
- MOVER en la barra inferior reubica dentro de la misma caja. Para cambiar de caja, toca COPIAR / MOVER A OTRA CAJA junto al CRC. Selecciona destino y modo, toca REVISAR, comprueba la primera casilla libre y toca CONFIRMAR. VOLVER cancela.
- Prueba primero COPIAR a una caja vacía. Apaga y vuelve a verificar los dos registros por GET. MOVER guarda y relee el destino antes de quitar el original. Un corte entre escrituras puede dejar dos copias. Si hay un error comprueba ambas cajas antes de reintentar. Nunca extraigas la SD encendida.
- Sin touch, BOOT corto avanza y BOOT largo abre o vuelve. En la cuadrícula, mantener 2,2 segundos y soltar cambia de banco. Desde USB, COPY 1 2 XXXXXXXX copia la casilla 1 del banco activo a la primera libre del banco 2. Sustituye las ocho X por el CRC de GET 1. El origen queda seleccionado. No hay borrado por USB.
- Si el registro falta, revisa el banco y el diagnóstico antes de importar. Para reimportar un PK3 usa python solo.py "$port" archivo.pk3 --box 2 en una caja disponible. Se ocupa la primera casilla libre y se verifica la lectura. No se restaura automáticamente la posición ni el historial.

## V1.4.0

CAJAS / BUSCAR abre el selector. BUSCAR permite escribir 158 para Totodile o 000 para todos. SHINY SI limita la búsqueda. VER muestra cuatro coincidencias por página. SHINIES busca directamente. Toca una fila para abrir la ficha. Las cajas inaccesibles se cuentan aparte.

Prueba USB local opcional con V1.3 o V1.4, monitor cerrado, sin tocar la pantalla. Este ejemplo lee SD1 casilla 1, guarda una copia nueva en Mac y agrega una copia a SD8 solo si está vacía. Conserva el original. Si se interrumpe, revisa ambas cajas antes de repetir.

    python roundtrip.py /dev/cu.usbserial-110 1 1 8 F4C06184 prueba_usb.pk3

Rojo Fuego y Verde Hoja para Switch intercambian por conexión inalámbrica local entre consolas compatibles. No se ha identificado una interfaz oficial para importar o exportar estos PK3. No envíes archivos PK3 a HOME. La prueba USB comprueba transporte local únicamente.

## Desarrollo

Desde PokemonLink3D/L2-Guition-Solo ejecuta sh tests/run.sh con g++, Python 3 y pyserial. La compilación requiere el directorio hermano L2-SIM-Dual. El flujo guition-solo.yml genera el atlas con build_assets.py y ejecuta pio run. El binario de aplicación corresponde a .pio/build/guition/firmware.bin. El proyecto gestiona archivos PK3 locales. No se conecta a una consola ni a HOME.

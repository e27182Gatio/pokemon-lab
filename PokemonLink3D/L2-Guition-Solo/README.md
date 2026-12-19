# L2 GUITION SOLO · prototipo para ESP32 clásico de 4 MB

Mac con pyserial → USB-C → ESP-32S en JC2432W328 → pantalla y NVS local.
Sin Wokwi, S3, microSD ni conexión a consola. Perfil provisional ST7789 horizontal 320×240, HSPI SCK14 MOSI13 CS15 DC2 BL27. GPIO0 BOOT avanza la selección tras arrancar. No mantener al encender. Táctil pendiente. Para añadir el S3 más adelante reservar un enlace separado, no conectar aún.

Compilar desde esta carpeta con PlatformIO (requiere también ../L2-SIM-Dual/include). GitHub Actions L2 GUITION SOLO entrega el paquete con los binarios y solo.py. No usar el firmware de simulación en esta placa. No subir copias flash ni PK3 al repositorio.

## Antes de instalar
Respaldar y verificar la flash completa. La instalación sustituye el firmware y tabla de particiones. Verificar el modelo y los pines primero. No usar en S3. En la carpeta del artefacto descomprimido, con el entorno Python de esptool 5 activo:

```sh
shasum -a 256 -c SHA256SUMS.txt
python -m esptool --chip esp32 --port /dev/cu.usbserial-110 --baud 115200 write-flash 0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin
```
Solo tras ver la caja y comprobar NVS, importar una copia local PK3 de 80 o 100 bytes. El cliente comprueba la identidad del firmware, envía y relee los bytes. Un duplicado no ocupa espacio. Sin comandos de borrado. Volver a consultar después de desconectar y reconectar.
```sh
python solo.py /dev/cu.usbserial-110
python solo.py /dev/cu.usbserial-110 ~/Documents/PokemonLink-Backups/totodile-l2.pk3
python solo.py /dev/cu.usbserial-110
```
Esperado en caja inicialmente vacía: count=1, PK3 1 F4C06184 para la muestra shiny. Si la pantalla queda en blanco, no adivinar GPIO ni borrar flash. Anotar salida serial y revisar revisión de placa.

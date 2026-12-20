# Pokémon Link · GUITION SOLO 1.2.1

Actualización exclusiva para la misma GUITION ESP32 clásica de 4 MB con V1.2 instalada y funcional. Sin S3, consola ni Wokwi. Conserva plsolo1 / box, el protocolo USB y los 30 registros originales. Usar solo.py de V1.2.1 después de actualizar. No publicar respaldos ni datos personales.

## Instalar desde el ZIP L2-Guition-Solo-V1.2.1

Desde el entorno virtual de esptool 5 con pyserial, en la carpeta extraída, cerrar otros monitores seriales. Primero verificar que la consulta indique el inventario esperado. Guardar la flash actual en un archivo nuevo, aparte de la copia de fábrica.

```bash
shasum -a 256 -c SHA256SUMS.txt
python ../L2-Guition-Solo-V1.2/solo.py /dev/cu.usbserial-110
```

Solo para la tabla de particiones de Solo V1.2, sin borrar NVS ni reescribir el arranque:

```bash
port=/dev/cu.usbserial-110
backup="$HOME/Documents/PokemonLink-Backups/SOLO12-$(date +%Y%m%d-%H%M%S).bin"
python -m esptool -p "$port" -b 115200 read-flash 0 ALL "$backup" &&
python -m esptool -p "$port" -b 115200 verify-flash 0 "$backup" &&
python -m esptool -p "$port" -b 115200 write-flash 0x10000 firmware.bin
```

Consultar de nuevo con solo.py. Si hay error de NVS o cambia la cantidad de registros, detenerse y conservar el respaldo.

## Diagnóstico V1.2.1

Ejecuta `python solo.py /dev/cu.usbserial-110 --sd` o toca PROBAR SD. Cada prueba vuelve a IN0 y muestra su número. Prueba 4, 2 y 1 MHz hasta el primer éxito. SPI fallo indica que la tarjeta no se inicializó. Fallo volumen significa que respondió pero no se pudo montar el sistema de archivos. Fallo al abrir raíz indica que el volumen se montó pero no se pudo abrir el directorio principal. OK indica acceso al directorio raíz, sin probar escritura. El diagnóstico no crea archivos ni formatea la tarjeta.

## Uso
- Toca una vez y luego las cruces amarillas superior izquierda y superior derecha. Se guardan intercambio de ejes y orientación (no escala). GPIO 33/32, I2C 0x15 provisional. Sin respuesta, usar BOOT y anotar el mensaje de inicio a 115200.
- Dos páginas de 15. Tocar un registro abre la ficha. Estrella dorada para shiny. En caja BOOT corto avanza, largo abre ficha o ajustes si la casilla está vacía. En ficha BOOT corto recorre ocupadas, largo vuelve.
- Ajustes permite cambiar inversión y RGB/BGR, recalibrar y volver a probar SD (SPI 18/19/23 CS5). En ajustes BOOT corto invierte colores. No formatea ni mueve el inventario. SdFat 2.2.3 admite FAT32 y exFAT.
- Se dibujan franjas de 48 líneas solo al cambiar contenido. Falta validar táctil, colores, SD y tiempos en hardware.
- Atlas y nombres procedentes del proceso de L2-SIM-Dual, consultar sus créditos. Para compilar usar .github/workflows/guition-solo.yml de esta rama.

## Cajas y PK3 en 1.2.1
IN0 conserva los 30 registros de la flash interna. CAMBIAR SD recorre SD1 a SD8 y vuelve a IN0. Cada caja tiene dos páginas. Ficha > MOVER > casilla vacía cambia de sitio en la misma caja. Se puede cambiar de página o cancelar. AJUSTES > PROBAR SD vuelve a IN0. Insertar o retirar la tarjeta con la placa apagada. Mantener copia de seguridad. No formateamos. No tocar la pantalla durante operaciones USB.

Cada caja SD se guarda en /PL12/B01A.BIN y B01B.BIN (análogamente hasta 08), dos instantáneas alternas con CRC. La primera modificación crea la primera copia. En caso de corrupción se intenta la revisión válida más reciente. No es un respaldo externo. Si las dos están corruptas la caja no se carga. Las cajas SD no contienen PK3 sueltos.

Ejemplo de copia por USB para la casilla 1 interna:
```sh
python solo.py /dev/cu.usbserial-110 --box 0 --export 1 --out copia.pk3
python solo.py /dev/cu.usbserial-110 copia.pk3 --box 1
python solo.py /dev/cu.usbserial-110 --box 1
```
No se elimina el original ni se sobrescribe el archivo exportado. Se conservan los PK3 de 80 o 100 bytes. Los duplicados se comprueban por caja. El inicio es siempre IN0.
Para el futuro visor 3D, identificar la especie con dex(m.species), el color con m.shiny y cargar el modelo aparte del inventario. Esta versión solo usa gráficos 2D.

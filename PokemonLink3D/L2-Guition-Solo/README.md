# Pokémon Link · GUITION SOLO 1.1

Actualización exclusiva para la misma GUITION ESP32 clásica de 4 MB con V1.0 instalada y funcional. Sin S3, consola ni Wokwi. Conserva plsolo1 / box, el protocolo USB y los 30 registros originales. El cliente solo.py es el de V1.0. No publicar respaldos ni datos personales.

## Instalar desde el ZIP L2-Guition-Solo-V1.1

Desde el entorno virtual de esptool 5 con pyserial, en la carpeta extraída, cerrar otros monitores seriales. Primero verificar que la consulta indique el inventario esperado. Guardar la flash actual en un archivo nuevo, aparte de la copia de fábrica.

```bash
shasum -a 256 -c SHA256SUMS.txt
python solo.py /dev/cu.usbserial-110
```

Solo para la tabla de particiones de Solo V1.0, sin borrar NVS ni reescribir el arranque:

```bash
port=/dev/cu.usbserial-110
backup="$HOME/Documents/PokemonLink-Backups/SOLO10-$(date +%Y%m%d-%H%M%S).bin"
python -m esptool -p "$port" -b 115200 read-flash 0 ALL "$backup" &&
python -m esptool -p "$port" -b 115200 verify-flash 0 "$backup" &&
python -m esptool -p "$port" -b 115200 write-flash 0x10000 firmware.bin
```

Consultar de nuevo con solo.py. Si hay error de NVS o cambia la cantidad de registros, detenerse y conservar el respaldo.

## Uso
- Toca una vez y luego las cruces amarillas superior izquierda y superior derecha. Se guardan intercambio de ejes y orientación (no escala). GPIO 33/32, I2C 0x15 provisional. Sin respuesta, usar BOOT y anotar el mensaje de inicio a 115200.
- Dos páginas de 15. Tocar un registro abre la ficha. Estrella dorada para shiny. En caja BOOT corto avanza, largo abre ficha o ajustes si la casilla está vacía. En ficha BOOT corto recorre ocupadas, largo vuelve.
- Ajustes permite cambiar inversión y RGB/BGR, recalibrar y volver a probar SD (SPI 18/19/23 CS5). En ajustes BOOT corto invierte colores. No formatea ni mueve el inventario. Una tarjeta exFAT puede no montar.
- Se dibujan franjas de 48 líneas solo al cambiar contenido. Falta validar táctil, colores, SD y tiempos en hardware.
- Atlas y nombres procedentes del proceso de L2-SIM-Dual, consultar sus créditos. Para compilar usar .github/workflows/guition-solo.yml de esta rama.

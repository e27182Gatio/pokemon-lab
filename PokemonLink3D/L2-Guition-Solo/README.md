# Pokémon Link · Guition Solo 1.4.1

Para la JC2432W328 con ESP32 clásico, flash de 4 MiB y Solo 1.3.0 o 1.4.0 funcional. Conserva ST7789, ajustes de color, orientación, NVS plsolo1/box, archivos /PL12/BxxA.BIN y BxxB.BIN y el protocolo USB. No requiere un S3. Cada caja tiene 30 casillas en dos páginas. IN0 usa la memoria interna y SD1 a SD8 usan microSD FAT32 o exFAT.

## Actualizar desde Solo 1.3.0 o 1.4.0 en Mac

Cierra el monitor serie con Ctrl+] y deja la microSD puesta. Extrae el ZIP y abre la carpeta que contiene firmware.bin en VS Code. En Terminal ejecuta `bash actualizar.sh`. Si cambió el puerto usa `bash actualizar.sh /dev/cu.usbserial-110` con el nombre actual. Se requiere python3 e Internet para instalar las dependencias. La herramienta crea .venv, comprueba los hashes, la versión de origen y la SD. Exporta las nueve cajas y verifica una copia completa de los 4 MiB de flash en ~/Documents/PokemonLink-Backups. Si las cantidades son las esperadas, escribe INSTALAR. Solo se actualiza la aplicación en 0x10000. Al final compara todos los PK3 por banco y posición. No toques la pantalla hasta terminar. La copia de la flash no incluye la microSD. Para conservar su historial completo respalda también PL12 con la placa apagada.

## Buscar en Guition

Toca CAJAS para ver la ocupación, las estrellas y el total de especies únicas. Pulsa una caja para abrirla. SHINY lista todos los variocolor. BUSCAR # abre un teclado para números nacionales de 1 a 386. El 0 incluye todas las especies. TODOS alterna con SOLO SHINY. Toca el resultado para abrir la ficha. Las cajas marcadas REVISAR o SIN SD se excluyen del índice. Los contadores cuentan ejemplares, incluso copias. DEX cuenta especies distintas. Si cambias de tarjeta, apaga primero la placa.

En la cuadrícula, BOXES, FIND 158 y FIND SHINY por USB consultan el índice sin cambiar de banco. Sal de la búsqueda táctil antes de consultar por serie. Los resultados indican banco y casilla. BANK 1 selecciona SD1. GET 1 lee su primera posición.

## Enlace experimental con Rojo Fuego y Verde Hoja de Switch

La Guition mantiene sus cajas. El Mac gestiona el USB y los archivos. Para un intercambio real se necesita además un host externo PokeLDN ya configurado con radio compatible independiente. La propuesta de L1-Switch-LDN usa una placa ESP32-S3 aparte. No instales el firmware de radio en la Guition. Esta entrega no incorpora software de Nintendo ni configura la radio. No se ha validado con una consola física.

Con el monitor cerrado, ejecuta en la carpeta extraída:

```bash
source .venv/bin/activate
python link.py probar 1/1
```

Esto lee dos veces SD1, casilla 1. El CRC debe coincidir. Si cambió el puerto, coloca --port /dev/cu.usbserial-110 antes de la acción. Para preparar la oferta selecciona dos Pokémon propios diferentes con registro de equipo de 100 bytes. Ejemplo con acompañante en 2/2 y oferta en 1/1, solo si esas posiciones están ocupadas y son aptas para el juego:

```bash
python link.py preparar sesion01 2/2 1/1
```

El segundo se ofrece. Los registros son copias en formato de almacenamiento .ek3, sin alterar los bytes ni liberar el origen. El CRC no valida la legalidad. Evita ejemplares de simulación o de valor en pruebas reales. Si tienes dos copias del mismo Totodile no sirven como pareja. Mantén la carpeta privada.

### Solo con host externo listo y probado

Se espera un proyecto PokeLDN con su propio .venv/bin/python, radio independiente seleccionada en el host y bin/frlg_trade_host.py con soporte para --out-format ek3 y --out-size 100. Documentación externa en https://decryptu.github.io/pokeldn/usage.html. Los requisitos de esa aplicación son independientes. Prueba primero la radio con el diagnóstico L1 del repositorio. No compartas el puerto de la Guition con la radio.

```bash
python link.py intercambiar sesion01 "$HOME/Documents/pokeldn"
```

Revisa la oferta, confirma en Terminal y comprueba el compañero en la consola antes de aceptar en el juego. Solo se solicita un intercambio en Direct Corner. El intercambio real afecta a la partida y puede ser irreversible. Si hay una interrupción, comprueba la partida y recibido.ek3 antes de hacer nada más. El programa bloquea reintentos en la misma sesión. El archivo por sí solo no demuestra que se completó el intercambio.

Una vez confirmado en el juego, importa el archivo recibido a la primera posición libre de una caja, por ejemplo SD3:

```bash
python link.py recibir sesion01 3
```

El firmware controla tamaño, checksum interno y duplicados en destino. El Mac relee y compara los 100 bytes. No hay importación automática a HOME.

## Prueba en la placa

En Serial USB Terminal, 115200 8N1, terminación LF, envía DEVICE, VERSION, BANK 1, STATUS y GET 1 por separado. VERSION informa del medio activo, estado de la SD y detección del touch. SDTEST vuelve a IN0. CALIBRATE inicia la calibración si el controlador I2C responde. Toca las dos cruces soltando entre ellas. La consola registra las coordenadas al tocar.

- Toca una casilla ocupada para ver la ficha, con naturaleza, movimientos, IV y EV. El nivel y los PS se muestran para registros de equipo de 100 bytes. La estrella marca los shiny.
- MOVER en la barra inferior reubica dentro de la misma caja. Para cambiar de caja, toca COPIAR / MOVER A OTRA CAJA junto al CRC. Selecciona destino y modo, toca REVISAR, comprueba la primera casilla libre y toca CONFIRMAR. VOLVER cancela.
- Prueba primero COPIAR a una caja vacía. Apaga y vuelve a verificar los dos registros por GET. MOVER guarda y relee el destino antes de quitar el original. Un corte entre escrituras puede dejar dos copias. Si hay un error comprueba ambas cajas antes de reintentar. Nunca extraigas la SD encendida.
- Sin touch, BOOT corto avanza y BOOT largo abre o vuelve. En la cuadrícula, mantener 2,2 segundos y soltar cambia de banco. Desde USB, COPY 1 2 XXXXXXXX copia la casilla 1 del banco activo a la primera libre del banco 2. Sustituye las ocho X por el CRC de GET 1. El origen queda seleccionado. No hay borrado por USB.
- Si el registro falta, revisa el banco y el diagnóstico antes de importar. Para reimportar un PK3 usa python solo.py "$port" archivo.pk3 --box 2 en una caja disponible. Se ocupa la primera casilla libre y se verifica la lectura. No se restaura automáticamente la posición ni el historial.

## Desarrollo

Desde PokemonLink3D/L2-Guition-Solo ejecuta sh tests/run.sh con g++, Python 3 y pyserial. La compilación requiere el directorio hermano L2-SIM-Dual. El flujo guition-solo.yml genera el atlas con build_assets.py y ejecuta pio run. El binario de aplicación corresponde a .pio/build/guition/firmware.bin. El proyecto gestiona archivos PK3 locales. No se conecta a una consola ni a HOME.

## Prueba opcional de ida y vuelta por USB

Se conserva roundtrip.py de la V1.4.0. Consulta python roundtrip.py -h. Guarda un archivo nuevo, escribe en una caja vacía distinta de la original y verifica ambos extremos. Esta prueba sí escribe en destino. Para solo lectura usa python link.py probar 1/1.

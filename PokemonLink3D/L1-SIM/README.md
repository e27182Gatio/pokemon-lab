# Pokémon Link L1-SIM — laboratorio local (NO LDN real)
ESP32-S3 N16R8, 16 MiB flash, 8 MiB PSRAM configurada, ILI9341 SPI 320×240, mismo circuito que Turbo Local V2. La Raspberry Pi y la IA están fuera de esta fase. No necesita Switch ni GBA ni claves. El host Python sustituye solo la fuente de registros de prueba; RFC2217 no es LDN/Pia ni simula un intercambio real. Los registros sintéticos NO están validados como Pokémon legales para transferir a un juego.

## Mac: instalación manual sin PlatformIO
1. Descargar artifact **l1-sim-wokwi** de un run exitoso del workflow L1-SIM, descomprimir en una carpeta nueva y abrirla con File > Open Folder en VS Code. Conservar Turbo V2 y L1.
2. Iniciar Wokwi: Start Simulator, mantener su pestaña visible (abrir terminal abajo o a un lado). El TFT indica L1-SIM y espera PK3; serial L1-SIM READY. Config RFC2217 puerto local 4000 a 115200.
3. Desde la terminal integrada, preparar entorno Python (una vez):
```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install pyserial==3.5
```
Si pyserial no funciona en tu Python, usar Python 3.12/3.13. No Homebrew ni GitHub CLI obligatorio. El puerto se abre en loopback 127.0.0.1. No exponerlo a Internet.
4. Enviar una prueba:
```sh
python scripts/sim_client.py send --species totodile
python scripts/sim_client.py send --species charizard --shiny
python scripts/sim_client.py suite
```
Alternativa: Tasks: Run Task > L1-SIM: Totodile / Shiny / Suite (usa .venv/bin/python). No ejecutar varios clientes a la vez. Si el puerto 4000 está ocupado, cambiar rfc2217ServerPort y usar --port en CLI. El simulador puede avanzar más lento que el reloj Mac.
5. Desconexión: `python scripts/sim_client.py disconnect` cierra en mitad de un PUT. Mantén Wokwi visible: tras 3 s de tiempo virtual aparecerá LINE_TIMEOUT. El registro anterior debe mantenerse. Luego ejecutar `send` para reconectar. Tras 15 s virtuales sin mensajes se cierra una sesión inactiva. El cierre TCP por sí solo no se notifica al firmware UART.
6. Persistencia: después de STORED, reiniciar el ESP32 dentro de la misma simulación y consultar `python scripts/sim_client.py status`. Debe indicar restored=1 al arrancar y conservar CRC. NVS guarda un único registro válido, no una colección. No se garantiza que Wokwi conserve flash si detienes toda la simulación, cambias BIN o abres otra instancia; probar en hardware después.

## Formato y protocolo
- PK3 caja 80 B / equipo 100 B; little endian, PID y OT ID, cuatro subbloques de 12 B permutados por PID%24, XOR PID^OT ID, suma de 24 u16 de datos descifrados. Shiny por XOR <8. Para 100 B: nivel y HP de cola; para 80 B muestra XP, no inventa nivel. IV/EV en orden HP/ATK/DEF/SPE/SPATK/SPDEF. Los IDs internos Hoenn no se presentan como National Dex. Se decodifican nombres ingleses básicos y se sustituyen otros caracteres por ?. Huevos y bad egg rechazados. No es un verificador de legalidad ni protege frente a un cliente malicioso.
- Protocolo de laboratorio ASCII, una línea por comando: HELLO, STATUS, PING, PUT <CRC32 de 8 hex> <PK3 hex>, END. Máx 100 B de payload, longitud de línea limitada. OK STORED solo después de guardar y leer NVS; OK DUPLICATE evita escrituras repetidas. Un único registro se reemplaza al confirmar; los errores de validación, frame truncado y timeout no alteran el registro previo. CRC32 cubre todo PK3, no solo los datos cifrados. NVS contiene CRC y registro en un blob; se verifica al arrancar. Un error de escritura/readback no permite afirmar persistencia; la RAM conserva último registro.
- ILI9341 muestra nombre, ID interno, shiny, nivel/HP (si 100 B), entrenador, XP, IV/EV, movimientos y naturaleza numéricos, estado de transferencia. Iconos esquemáticos propios de Totodile, Pikachu y Charizard; genérico para los demás. No integra motor 3D ni sprites comerciales; versión de pantalla básica.
- Las pruebas host compilan el mismo decoder/protocolo C++ con UBSan, usan almacenamiento simulado y 96 vectores Python (24 órdenes × 2 shiny × 2 tamaños). Prueban CRC, errores, duplicado, timeout, desconexión simulada, restauración y fallo de almacenamiento. No ejecutan NVS real, ILI9341 o RFC2217; requiere prueba Wokwi local.
- Referencias: https://docs.wokwi.com/vscode/project-config ; https://bulbapedia.bulbagarden.net/wiki/Pok%C3%A9mon_data_structure_(Generation_III) ; https://bulbapedia.bulbagarden.net/wiki/Pok%C3%A9mon_data_substructures_(Generation_III).
- No flashear a hardware real sin comprobar conexiones y respaldar memoria. No conexión a Switch, ni escritura en partidas. Mantener L1 y Turbo Local V2 separados.

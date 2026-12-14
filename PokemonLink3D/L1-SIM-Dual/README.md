# Pokémon Link L1-SIM Dual
Dos ESP32 simultáneos. El ESP32-S3 N16R8 recibe PK3 sintéticos por RFC2217 4000, valida y guarda en NVS. El ESP32 clásico de 4 MB simula la CYD ESP32-2432S028, consulta al S3 por UART y muestra únicamente la información recibida. No hay Nintendo Switch real, LDN, Raspberry ni IA en esta fase. No se modifica L1-SIM ni Turbo V2.

## Abrir el ZIP en Mac, sin PlatformIO
Requiere Wokwi for VS Code **5.0.0 o posterior**. Descarga el artifact l1-sim-dual-wokwi de un run exitoso; descomprime y abre la carpeta con wokwi.toml. Start Simulator. Los dos firmwares tienen terminal independiente y usan el mismo reloj simulado. Mantén visible Wokwi. Arranque: L1-SIM DUAL LINK READY y L1-SIM DUAL CYD READY.
```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python scripts/sim_client.py send --species totodile
python scripts/sim_client.py send --species charizard --shiny
python scripts/dual_client.py suite
```
No requiere PlatformIO local; se usa en CI. No compartir los puertos con otros clientes. RFC2217 solo localhost, 4000 S3 y 4001 CYD. No exponer a Internet.
## Pantalla y tacto
Ficha y detalles IV/EV, movimientos, naturaleza, nivel/HP si 100 B, entrenador, nombre, normal/shiny y checksum. Botones ACTUALIZAR (consulta inmediata al S3) y DETALLES/FICHA. No inician intercambio real. La pantalla usa el mismo estilo de iconos esquemáticos de L1-SIM, no el motor 3D. Toca los botones en la pantalla Wokwi; la terminal CYD registra UI TOUCH x=... y=... y UI REFRESH/DETAIL. Si no detecta FT6206, se muestra TOUCH NO DETECTADO. El driver táctil virtual usa FT6206 I2C, no el XPT2046 resistivo de muchas CYD. No grabar este BIN directamente en una CYD física: verificar modelo, touch y pinout primero.
## UART simulado
115200 8N1: S3 GPIO17 TX -> CYD GPIO35 RX, CYD GPIO22 TX -> S3 GPIO18 RX, GND común. 3.3 V lógica. Pantalla SPI CYD GPIO14 CLK,13 MOSI,15 CS,2 DC; I2C sim GPIO32 SDA y33 SCL. Los pines de touch difieren de hardware real; el pinout físico completo debe verificarse. 
CYD envía Q + secuencia cada 700 ms virtuales; S3 responde con estado de sesión, evento, PK3 hex y CRC32 de toda la respuesta. La CYD verifica CRC, secuencia y checksum interno antes de actualizar la ficha. Respuestas repetidas/tardías, truncadas o corruptas se descartan. Tras 3 segundos virtuales sin respuesta válida, muestra UART SIN ENLACE / DATOS ANTIGUOS y conserva última ficha en RAM; reintenta automáticamente. Reiniciar CYD recupera desde S3; S3 guarda un único registro NVS. NVS no garantiza persistencia entre cierres completos de Wokwi.
## Pruebas manuales
```sh
python scripts/sim_client.py suite
python scripts/dual_client.py off
python scripts/sim_client.py send --species pikachu --shiny
python scripts/dual_client.py on
python scripts/dual_client.py bad
python scripts/dual_client.py status
```
OFF/ON suprimen/restauran respuestas en el S3 (simulación de pérdida, no cortan cable real). BAD altera CRC de próxima respuesta. S3 sigue recibiendo y guardando aunque CYD esté offline. La suite comprueba ambos puertos, CRC rechazado, ficha antigua, recuperación, acciones de interfaz por serial. El toque físico/clic se comprueba manualmente; la suite no inyecta toques al controlador. Desconexión host a S3: sim_client.py disconnect. Verifica temporización en tiempo virtual, no tiempo de pared.
## Verificación
Pruebas host del mismo decoder/protocolo C++ (UBSan): 96 PK3, 24 órdenes, errores y persistencia simulada, CRC UART, secuencia, timeout, recuperación y límites. CI compila y verifica ambos BIN/ELF. Esto no sustituye ejecutar Wokwi local, ni confirma una transferencia inalámbrica real. Los PK3 sintéticos no son verificados para legalidad de juego.
Referencia: https://docs.wokwi.com/vscode/project-config (Multiple boards). 

## FIX1 — estabilidad de la pantalla
Corrige el timeout falso causado por reutilizar el timestamp previo a recibir UART. Se refresca el reloj tras la recepción y se protege el cálculo modular frente a muestras anteriores. Actualización por regiones, aviso de detalles sin PK3 y contadores TX/RX/ERR. El táctil se rearma después de 80 ms virtuales de liberación continua. No cambia diagram.json, UART ni formato PK3. Validar con el ZIP de este commit: CYD READY | FIX1, UART OK sostenido, DETALLES vacío visible y un toque por pulsación. Pruebas host no sustituyen Wokwi.

## FIX2 — reinicio por software y prueba NVS
Solo cambia el firmware Link y el cliente Python (no cambia cableado ni CYD FIX1). Con Wokwi ejecutándose y un PK3 de prueba guardado: `python scripts/sim_client.py persistence`. El cliente consulta INFO, cierra sesión, envía REBOOT por UART del anfitrión, espera un nuevo arranque con NVS=OK, restored=1 y FIX2, consulta nuevamente y compara INFO y CRC. No reenvía ni reemplaza el PK3. El comando se rechaza durante una sesión activa. No borra memoria. Se espera NVS PERSISTENCE PASS. El nuevo ZIP puede comenzar con Flash vacía; primero enviar un PK3, después probar sin detener el simulador. La ejecución real de ESP.restart y conservación NVS en Wokwi aún requieren prueba local. Si el emulador cierra el puerto o reinicia todo, no interpretar un timeout como prueba de pérdida de datos.

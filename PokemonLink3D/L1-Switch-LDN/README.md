# Pokémon Link — L1 Switch / FRLG

**Alcance:** primera integración del adaptador USB con la radio LDN de PokeLDN, para Pokémon Rojo Fuego/Verde Hoja de Nintendo Switch o Switch 2. Sin GBA. Mac como anfitrión provisional, Raspberry Pi como anfitrión futuro. No es aún un firmware autónomo de intercambio ni una integración de pantalla. No se modifican las versiones Turbo Local.

## Arquitectura
Switch (comunicación inalámbrica local) ↔ ESP32-S3 (firmware radio PokeLDN) ↔ USB ↔ Mac/Linux (PokeLDN, lógica LDN/Pia/FRLG). La pantalla del ESP32-S3 se integrará más adelante mediante el protocolo de pantalla o adaptación del firmware. El firmware radio upstream sustituye temporalmente el firmware Turbo si se graba en la misma placa: conservar respaldo y no flashear la placa antes de comprobar variante, pinout, firmware y respaldo. No mezclar BIN ni compartir una UART con el monitor Wokwi. Wokwi no valida el enlace RF real.

## Fuentes y licencia
- Nintendo FAQ: https://en-americas-support.nintendo.com/app/answers/detail/a_id/71365/
- https://github.com/Decryptu/pokeldn
- https://decryptu.github.io/pokeldn/hardware.html
- API revisada en commit bf735dc6f36d26df7feef15f3f91be44eea8df4f: docs/hardware_esp32.md, pokeldn/ldn/esp32.py, docs/usage.md.
- PokeLDN es externo, AGPLv3, no afiliado a Nintendo. No se distribuye su código ni firmware en esta carpeta; se utiliza su API como dependencia local. Si se distribuyen modificaciones o una obra combinada, revisar y cumplir AGPLv3, incluida oferta de fuente cuando corresponda. Los derechos de marcas/personajes son independientes. Atribución a Decryptu y colaboradores, MercuryEnigma y tornadus.
- Las claves necesarias para etapas futuras deben permanecer exclusivamente en el equipo del usuario. Esta fase no necesita prod.keys ni las lee, no recoge tráfico, no escribe partidas ni realiza intercambios.

## Prueba sin hardware (Mac)
Desde esta carpeta: `python3 link_l1.py status` y `python3 -m unittest discover -s tests -v`. Requiere Python 3.11+ para upstream. Las pruebas usan un doble de la radio, no prueban una consola. En VS Code hay tareas Estado y Pruebas.

## Preparación física, cuando llegue la placa
1. Verifica que sea ESP32-S3 N16R8. Cierra Wokwi/monitor serial y conserva los BIN de Turbo Local V2 y cualquier dato de la placa.
2. Revisa https://github.com/Decryptu/pokeldn/releases y usa la aplicación oficial del proyecto upstream para instalar el firmware Wireless S3, siguiendo su documentación. No flashear automáticamente desde este proyecto. Verifica que la versión de radio hable el mismo protocolo que el commit fijado; si no, actualizar el pin de forma controlada o usar la compilación correspondiente.
3. Para el adaptador de diagnóstico en Mac, clona PokeLDN en ~/Documents/pokeldn como dependencia separada:
```bash
cd ~/Documents
git clone https://github.com/Decryptu/pokeldn.git
cd pokeldn
git checkout --detach bf735dc6f36d26df7feef15f3f91be44eea8df4f
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
```
No requiere PlatformIO ni GitHub CLI. Si Python 3.15 de tu Mac no admite alguna dependencia, usa Python 3.12 o 3.13 compatible con upstream. No ejecutamos esta instalación en el Mac del usuario.
4. En la carpeta L1 de pokemon-lab, usando ese entorno virtual:
```bash
cd ~/Documents/pokemon-lab/PokemonLink3D/L1-Switch-LDN
python link_l1.py ports
python link_l1.py probe --upstream ~/Documents/pokeldn --port /dev/cu.usbmodemXXXX
```
Sustituye el puerto por el mostrado, solo si pertenece a tu placa y no hay una sesión activa. Abrir el puerto/HELLO puede reiniciar el dispositivo o terminar un modo radio previo. La prueba usa HELLO y STATUS de la API existente, comprueba target y protocolo, cierra el puerto siempre. No envía comandos de escaneo, conexión, escritura ni transferencia. RADIO_READY solo significa que la radio respondió al anfitrión; no acredita Switch detectada. No compartir logs con claves o identificadores privados.

## Criterios
- L1a: revisión upstream y adaptador preparado (este commit).
- L1b: HELLO/STATUS de placa real con target esp32s3 y versión coincidente (pendiente).
- L2: detectar sesión de la Switch propia, después de L1b.
- L3/L4: enlace/intercambio voluntario en Direct Corner; dos Pokémon de oferta y confirmar en consola, con respaldo previo de partida. No asumir que leer datos equivale a mover un Pokémon.
- L5/L6: validar PK3 y presentar el Pokémon recibido en pantalla. No simular recepción real en Wokwi.
- Raspberry/IA: fuera del alcance actual. La transferencia autónoma requiere portar y validar la lógica anfitriona; no se declara realizada.

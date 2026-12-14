# Pokémon Link L2-SIM Dual
Versión separada de L1-SIM Dual FIX2 (9988412e5b02e43fd5a32281ed4646be88985a4a). Dos firmwares, mismo diagrama y UART. El S3 guarda 30 PK3 y 32 eventos circulares en NVS (una instantánea con CRC). La CYD presenta dos páginas de 15, ficha táctil, sprite, movimientos/naturaleza en español, cinco últimos eventos. El historial completo se consulta por Mac. No contiene reloj real; historial por revisión secuencial. Repetir bytes exactos no ocupa slot; si lleno rechaza; no hay sobrescritura automática. Los registros simulados no se consideran legales para el juego.
## Instalar
Descargar artifact l2-sim-dual-wokwi del run exitoso, descomprimir carpeta nueva, abrir VS Code con Wokwi >=5.0.0, iniciar simulador. No PlatformIO local. Preparar:
```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python scripts/l2_client.py send --species totodile
python scripts/l2_client.py send --species pikachu --shiny
python scripts/l2_client.py send --species charizard --shiny
python scripts/l2_client.py list
python scripts/l2_client.py history
python scripts/l2_client.py persistence
```
Abrir caja, tocar una casilla ocupada, navegar ANTERIOR/SIGUIENTE, HISTORIAL. Salida SIM en ficha muestra solicitud en terminal CYD; confirmar exclusivamente en Mac. Ejemplo:
```sh
python scripts/l2_client.py export --slot 1 --output totodile.pk3
python scripts/l2_client.py export --slot 1 --output totodile-salida.pk3 --confirm
```
Sin --confirm se exporta copia y se conserva casilla; con --confirm se guarda y verifica archivo nuevo antes de quitar casilla mediante CRC exacto. No se conecta a Nintendo Switch. No sobrescribe archivos. La suite siguiente exige inventario vacío y lo deja lleno, prueba llenado, rechazo, salida simulada y reinicio: `python scripts/l2_client.py suite`.
## Arte y datos
Sprites de frente de Rojo Fuego/Verde Hoja procedentes de https://github.com/PokeAPI/sprites/tree/d7b009d97244ac1454f6ef44ed808ad5b9f8edab/sprites/pokemon/versions/generation-iii/firered-leafgreen . Se generan 772 sprites base (386 normal + shiny) a 32x32, 4bpp y paleta RGB565 individual. No todas las formas alternativas. Los derechos del arte y marcas pertenecen a sus titulares; proyecto fan personal no oficial, no se concede licencia comercial sobre sprites. Datos de nombres e índices: https://github.com/PokeAPI/pokeapi/tree/8ad646541e6b13fd4a51734ea7444bfd4da224be/data/v2/csv . Español es-ES, transliteración ASCII por fuente de pantalla; 354 movimientos y 25 naturalezas en orden PID. CI exige cobertura completa, sin sprites inventados. No se incluyen fuentes gráficas de terceros directamente en el repositorio; se generan en CI desde revisiones fijadas. 
## Límites
UART con secuencia y CRC, timeout 3 s virtuales; pantalla mantiene caché en RAM. Pantalla simulada FT6206, no flashear en CYD real sin comprobar controlador y pinout. 30 slots/32 eventos, no importación automática del NVS FIX2. Pruebas host y compilación no sustituyen pruebas reales en Wokwi; LDN y Raspberry quedan pendientes. El comando sim_client.py se conserva como módulo generador; usar l2_client.py para L2.

# Pokémon Link L3-SIM Universal
Pantalla de recepción estilo Switch para **L2-SIM Dual** en ejecución. No emula Nintendo Switch, no ejecuta ROM, no implementa LDN ni convierte formatos. La prioridad es ver exactamente qué Pokémon llegó desde el ESP32-S3.
## Mac (sin PlatformIO)
Mantén tu simulación L2 abierta y visible (RFC2217 puerto 4000). Descomprime `l3-sim-universal-mac` en otra carpeta, abre esa carpeta en VS Code y ejecuta:
```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python server.py
```
Se abre http://127.0.0.1:8765/. Si no, abre la URL manualmente. No uses al mismo tiempo l2_client.py y la interfaz; cierran y abren el mismo puerto serial. No detengas Wokwi. La CYD sigue consultando al S3 por UART independientemente.
1. Selecciona juego (por defecto Leyendas Z-A).
2. Actualiza inventario: LIST consulta el S3, no usa datos prefijados.
3. Selecciona un Pokémon y pulsa Recibir copia. GET obtiene el PK3 exacto, verifica CRC y checksum, compara SHA256 contra la selección, almacena el recibo y muestra sprite, shiny, nivel si existe, naturaleza, movimientos y CRC.
4. Rojo Fuego/Verde Hoja permite además Transferir y liberar casilla con confirmación. Guarda primero el PK3 íntegro en SQLite, luego solicita SEND con CRC. Si falta ACK, estado incierto, sin borrar el recibo; verifica manualmente el inventario antes de reintentar.
5. Perfiles modernos son vistas previas del PK3 original, no PB7/PK8/PB8/PA8/PK9/PA9. No comprueba especies o legalidad del juego de destino. No libera origen en esos perfiles.
Historial persistente en `switch-received.sqlite3` (SQLite; últimas 100 visibles, base completa conservada). En cada fila se puede descargar el PK3 original. Cierra con Ctrl+C. No abrir a la red; servidor exclusivamente loopback y POST con token/origen. No se envían datos a servicios externos en ejecución.
## Hardware
No se modifica firmware L2, no se reemplaza BIN/ELF ni configuración Wokwi. Si no tienes L2: https://github.com/e27182Gatio/pokemon-lab/actions/runs/49390290118/artifacts/16807478318 . FIX2 queda independiente.
## Fuentes
Arte de Rojo Fuego/Verde Hoja de PokeAPI/sprites revisión d7b009d97244ac1454f6ef44ed808ad5b9f8edab; datos PokeAPI/pokeapi revisión 8ad646541e6b13fd4a51734ea7444bfd4da224be. Derechos del arte y marcas de sus titulares; proyecto fan no oficial. 386 especies base y variantes shiny, sin formas alternativas. El ZIP incluye catálogo y sprites para uso offline. Generación se realiza en CI.
## Pruebas
`python -m unittest discover -s tests -v` en checkout con catálogo generado y L2 al lado. Incluye 96 vectores, UART de prueba, CRC, recibo persistente, idempotencia, salida confirmada y ACK perdido. Prueba real con Wokwi queda a cargo del usuario.

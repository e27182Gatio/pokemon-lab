# Pokémon Link 3D — Turbo Local V2

## Mac: sin PlatformIO
Descarga el artifact **turbo-local-v2-wokwi** de la compilación exitosa en Actions, descomprime el ZIP en una carpeta NUEVA (no sobrescribir Turbo Local V1). Abre esa carpeta en Visual Studio Code: File > Open Folder. Cmd+Shift+P > Wokwi: Start Simulator. El paquete contiene diagram.json, wokwi.toml, firmware.merged.bin y firmware.elf, con rutas relativas correctas. No requiere PlatformIO. Wokwi requiere su extensión/licencia. Perfil inicial FAST 32 MHz; puedes probar el mismo límite de frecuencia que usaste en V1. No confundir CPU firmware 240 MHz con el límite de instrucciones del simulador.

## Firmware
N16R8, QIO/OPI, 16 MiB Flash, 8 MiB PSRAM, mismo ILI9341 SPI (CS 10, DC 9, MOSI 11, SCK 12) y modelo exacto 1143 vértices, 2282 triángulos, 1937 normales. Misma tabla de particiones que V1. El firmware arranca con dos núcleos si logra reservar recursos; un núcleo controla toda la pantalla SPI. La tarea fijada al otro núcleo rasteriza la segunda franja mientras el principal rasteriza y transmite la primera. Cada franja tiene buffers de color/profundidad independientes, se sincronizan por colas y se transmiten en orden. No se afirma DMA asíncrona: buffers de color SRAM apta para DMA y writePixels bloqueante. En caso de no crear tarea/reservar segundo par al arranque, modo Mono. No hay recuperación garantizada si se bloquea un worker en ejecución.
- Dos pares de 40 filas: 102400 B; Mono 51200 B de buffers (20/10 filas de respaldo si falla la reserva inicial). Cuando se elige Mono con worker disponible, los buffers siguen reservados.
- PSRAM: índice opcional de triángulos por franja, 109536 B máximo, preserva orden de caras; desactivable y respaldo sin índice. La prueba de 64 KiB se libera. No usa PSRAM en buffers SPI.
- Divisiones enteras de 32 bits cuando se puede, respaldo 64 bits con mismo redondeo.
- Rotación basada en tiempo de simulación (0,96 rad/s con límite de paso de 250 ms ante pausas); benchmark usa 45 poses deterministas, no depende de FPS.
- b: 45 cuadros en modo activo, c: 45 Mono + 45 Dual mismos ángulos y configuración, pausa automáticamente. m: Mono/Dual; k: índice PSRAM ON/OFF; a: rotación; f: cuadro; p: parcial/completo; g/l: Gouraud/Low Poly; s: shiny; i: memoria/núcleo; t: prueba PSRAM; h: ayuda. El benchmark mide tiempo de cuadro, no incluye la limpieza inicial/impresión serial; trabajo de los dos núcleos puede solaparse, no sumar tiempos individuales como tiempo total. c no cambia calidad, paleta, región ni índice entre fases. Para comparación V1/V2 usa misma frecuencia y configuración. FPS de referencia usuario V1: 6,42 (tiempo simulado, 12 muestras); no es benchmark físico.
- Pruebas host: 96 poses contra V1; 1152 variantes de cuadro completo (3 alturas, índice on/off, mono/parallel); 108 cuadros parciales con rotación y cambio de paleta/iluminación. Validación igualdad RGB565 exacta. Hilos host prueban aislamiento de buffers, no ejecución FreeRTOS real. CI compila PlatformIO, verifica imagen y empaqueta. La prueba Wokwi/FreeRTOS, rendimiento y compatibilidad física quedan pendientes de ejecutar.

## Desarrollo
Abrir carpeta de fuentes V2 en VS Code con PlatformIO, pio run -e n16r8. Mantiene el toolchain de V1. CI ofrece paquete independiente para evitar descargas en Mac. Usa scripts/profile.py fast/real si deseas cambiar perfiles; detén Wokwi primero. REAL puede saturar el computador. No flashees el BIN completo a hardware antes de verificar modelo/pinout/voltajes y respaldar datos. El táctil y audio aún no están implementados. Créditos del modelo titokun, autorización declarada por usuario.

## Actualizar firmware desde VS Code sin PlatformIO
Requisitos: Python 3.9+ y GitHub CLI (gh). Instalar una vez en Mac con Homebrew:
```sh
brew install gh
gh auth login --hostname github.com --web
```
La sesión de GitHub en VS Code no garantiza sesión de gh. El script utiliza la credencial gestionada por gh, nunca imprime ni guarda el token. Si ya usas gh autenticado, omite login. No requiere un PAT manual.
En el paquete ZIP actualizado, las tareas ya vienen incluidas. Detener Wokwi, guardar cambios de wokwi.toml, Cmd+Shift+P > Tasks: Run Task > Pokemon Link 3D: Actualizar firmware V2. Después iniciar Wokwi. El actualizador no reinicia ni modifica Wokwi durante ejecución; debes detenerlo antes. O ejecutar desde la raíz de la carpeta abierta:
```sh
python3 scripts/update_firmware.py update
```
Para instalar en una carpeta de simulación V2 existente, conservar sus archivos, abrir terminal en esa carpeta:
```sh
mkdir -p scripts
curl -fL https://raw.githubusercontent.com/e27182Gatio/pokemon-lab/main/PokemonLink3D/V2.12-E1-Turbo-Local-V2/scripts/update_firmware.py -o scripts/update_firmware.py
python3 scripts/update_firmware.py install-tasks
```
Si tasks.json tiene comentarios JSONC, el instalador se negará a sobreescribirlo; usar el comando manual de actualización o añadir la tarea manualmente. En una carpeta de fuentes sin .pio compilado, el actualizador permite primera instalación (ningún BIN/ELF previo). Requiere wokwi.toml con claves firmware y elf, rutas relativas dentro de la carpeta.
Selecciona la compilación exitosa de main más reciente con artifact no expirado, entre hasta 100 ejecuciones exitosas del workflow e1-turbo-local-v2.yml. Valida SHA-256 del ZIP según API de GitHub y hashes de los tres binarios según manifiesto, bootloader ESP32/tabla de particiones/app y ELF Xtensa; no extrae ni ejecuta código del ZIP. No usa otras ramas ni workflows. Requiere acceso al artifact autenticado; un fallo de red o de integridad no activa archivos. Esta verificación no sustituye la confianza en el repositorio y en sus workflows.
Guarda binarios versionados en .firmware/versions/<run>-<artifact>/; respalda BIN/ELF activos y config previa en .firmware/backups/; cambia exclusivamente las rutas firmware/elf de wokwi.toml mediante reemplazo atómico, sin tocar diagram.json, perfiles ni fuentes. No borra versiones o respaldos. Una ejecución repetida no vuelve a descargar una versión ya activa y validada. No se autoactualiza el propio script; si cambia, actualizarlo por Git o con nueva descarga revisada.
Tarea Pokemon Link 3D: Restaurar firmware anterior (o python3 scripts/update_firmware.py restore) activa el respaldo más reciente, verifica sus hashes y respalda primero la versión activa, de modo que se puede deshacer la restauración. Tarea Estado del firmware muestra rutas, hashes y metadatos si existen. El restaurador no necesita red ni gh. Conservar los directorios .firmware mientras estén referenciados por wokwi.toml.
Pruebas de Python: python3 -m unittest discover -s tests -v desde la carpeta V2. Usan artifacts sintéticos, no credenciales ni red. La descarga real requiere verificar en el Mac con la cuenta autenticada.

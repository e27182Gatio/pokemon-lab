# Pokémon Link 3D V2.12-E1 Turbo Local (macOS)
Mismo renderer Turbo, modelo de Totodile 1143 vértices / 2282 triángulos / 1937 grupos de normales. No modifica E1, E1-SAFE, Turbo web o V2.12. SPI, paletas, Gouraud/Low Poly, Z-buffer, región parcial. Firmware preparado para ESP32-S3 N16R8: Flash QSPI 16 MiB, PSRAM OPI 8 MiB, CPU configurada a 240 MHz. La frecuencia máxima simulada se controla independientemente por diagram.json. PlatformIO espressif32 6.12.0 (Arduino 2.x) y bibliotecas Adafruit fijadas; no es el mismo core 3.2.1 usado en el CI Arduino CLI original. Se usa C++17.

## Mac — inicio rápido
1. Instalar extensiones PlatformIO IDE y Wokwi Simulator. Abrir SOLO la carpeta de esta versión con File > Open Folder, no todo pokemon-lab. Desde terminal:
   ```sh
   git clone https://github.com/e27182Gatio/pokemon-lab.git
   cd pokemon-lab/PokemonLink3D/V2.12-E1-Turbo-Local
   code .
   ```
   Si code no existe, abrir esa carpeta desde File > Open Folder. Si ya clonaste el repo, usar git pull antes de entrar.
2. PlatformIO: botón Build (✓) o abrir PlatformIO: New Terminal y ejecutar `pio run -e n16r8`. Primera compilación descarga paquetes. El script post-build genera .pio/build/n16r8/firmware.merged.bin (bootloader, particiones y aplicación), además de ELF.
3. Wokwi: Start Simulator desde Cmd+Shift+P. La licencia/activación se gestiona mediante Wokwi. El perfil inicial FAST usa límite de 32 MHz en el simulador; la CPU firmware sigue declarada a 240 MHz. El monitor UART muestra TURBO LOCAL READY. No hay que pegar código en navegador.
4. Cambiar perfil con Terminal > Run Task > Wokwi: FAST (32 MHz) / Wokwi: REAL (max), o:
   ```sh
   python3 scripts/profile.py fast
   python3 scripts/profile.py real
   ```
   Detener la simulación antes de cambiar, reiniciar después. No requiere recompilar. REAL puede volver a saturar el Mac; ejecutar benchmark puntual y volver a FAST. Si FAST también es pesado, editar solo cpuFrequency de diagram.json a "16" o "auto". El script reemplaza diagram.json con el perfil elegido (cualquier edición manual de ese archivo debe guardarse antes). No toca conexiones de los archivos de perfil.
5. Monitor serie a 115200: b benchmark 45 cuadros y pausa automática; a reanuda/detiene rotación; f cuadro; p parcial/completo; g/l calidad; s normal/shiny; +/- rotación; r reset; i información; t prueba PSRAM; h ayuda.
6. Comparar b en FAST/REAL, y p + b para pantalla completa. Anotar también el porcentaje de velocidad real de simulación en Wokwi. FPS calculado por tiempo simulado, no igual a FPS del hardware ni visible en Mac. No se fuerza PSRAM para los buffers, se conserva SRAM con franjas de 40/20/10 líneas; diagnóstico t reserva 64 KiB de PSRAM, verifica dos patrones y libera. PSRAM TEST PASS valida solo esa región, no toda la capacidad; si no se detecta, UNAVAILABLE y se mantiene renderizado por franjas cuando el firmware arranca. No se puede garantizar arranque de un firmware compilado para OPI en una placa sin PSRAM.

## N16R8 y conexiones
Mismo circuito validado por el usuario: GPIO10 CS, GPIO9 D/C, GPIO11 MOSI, GPIO12 SCK, 3V3/GND, TFT ILI9341 320x240 con orientación horizontal. UART0 TX/RX para monitor serie, USB CDC deshabilitado al arrancar para mantener las conexiones del diagrama. Confirmar pinout de tu placa y pantalla físicas antes de cablear; la simulación no valida alimentación, temperatura, autonomía ni señales eléctricas.
Particiones: factory 6 MiB, almacenamiento SPIFFS reservado (no utilizado), NVS, otadata y coredump; sin actualización OTA implementada. Imagen completa generada a partir de los offsets de PlatformIO, no se rellena toda la Flash de 16 MiB. No flashear a ciegas sobre hardware con datos: esta configuración cambia la tabla de particiones.

## Pruebas
`python3 scripts/check_project.py` comprueba igualdad del modelo y renderer con Turbo original, coherencia de perfiles, particiones y configuración. Requiere checkout del repositorio (fuentes hermanas).
`python3 scripts/verify_image.py` valida imagen compilada, offsets de bootloader/particiones/aplicación, ELF.
CI ejecuta las pruebas C++ anteriores y compila con PlatformIO; publica los binarios y ELF. La prueba de ejecución de Wokwi y de PSRAM se debe realizar en VS Code del usuario; no se incluye una licencia o token de Wokwi. No se asegura mayor velocidad que en navegador.

Referencia: https://docs.wokwi.com/vscode/platformio ; https://docs.wokwi.com/guides/esp32 ; https://docs.platformio.org/en/latest/boards/espressif32/esp32-s3-devkitc-1.html
Wokwi original: https://wokwi.com/projects/482957073149680641
Modelo: titokun, autorización declarada previamente por usuario en V2.8; no se modifica malla.

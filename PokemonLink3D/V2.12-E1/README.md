# Pokémon Link 3D V2.12-E1 — firmware C++ nativo

Proyecto Wokwi de referencia: https://wokwi.com/projects/482954671314629633
Web V2.12 intacta: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-12/

## Wokwi (navegador)
1. Detener simulación. Copiar TODO el archivo `sketch/sketch.ino` a la pestaña sketch.ino. Es autónomo; no necesita cabeceras adicionales ni subir JSON.
2. Conservar el circuito ya validado o reemplazar diagram.json con `sketch/diagram.json`. Librerías: `sketch/libraries.txt`.
3. Iniciar simulación, esperar E1 READY y la figura rotatoria. Abrir monitor serie a 115200. Usar comandos g/l (Gouraud/Low Poly), s (normal/shiny), a (rotación), r (reinicio de ángulo), +/- (giro), i (memoria), h (ayuda).
4. Reportar la salida de memoria y FPS. Los valores de la emulación no son benchmark del hardware real.

## Motor
Malla autorizada exacta en topología: 1143 vértices, 2282 triángulos; posiciones cuantizadas Q14 (error máximo 0.00003051 unidades normalizadas); 1937 grupos de normales con aristas de 55°, normales precalculadas, paletas normal/shiny de V2.12. Proyección 320x240, profundidad inversa de 16 bits y sombreado Gouraud mediante intensidad por vértice, LUT RGB565, rasterización incremental, rotación automática. El modelo de E1 es la pose de reposo de V2.12, no incluye animaciones de articulaciones, ojos, audio ni visemas todavía.
Búfer completo RGB565 + Z16: 307200 bytes (300 KiB) en PSRAM si disponible. Respaldo por franjas SRAM de 40/20/10 líneas: 51200/25600/12800 bytes. El espacio de trabajo del renderer se informa por separado. No hay asignaciones por cuadro. El código no requiere Wi-Fi.
Reutiliza conexiones SPI del circuito de prueba: CS=10, DC=9, MOSI=11, SCK=12, 3V3 y GND; no representa el pinout de una placa física distinta. La configuración N16R8 virtual no garantiza que el compilador online habilite PSRAM: revisar PSRAM reportada. No se afirma FPS reales.
## Desarrollo
`node PokemonLink3D/V2.12-E1/generate.mjs` regenera el sketch desde el JSON V2.12. Archivo fuente: public/pokemon-link-3d/v2-12/totodile-default.json; blob daf2cdf7c58a4318b2f24baaeafcad08c7b360ae. `pnpm test` compila y ejecuta el mismo rasterizador en C++ host y comprueba malla, paletas, Z-buffer y equivalencia entre franjas.
Para compilar en Arduino CLI con core ESP32 3.x y bibliotecas Adafruit instaladas:
```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi PokemonLink3D/V2.12-E1/sketch
```
Créditos del modelo: titokun, autorización declarada en V2.8; Pokémon pertenece a sus titulares.

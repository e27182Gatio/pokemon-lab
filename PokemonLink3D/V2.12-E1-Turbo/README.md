# Pokémon Link 3D V2.12-E1 Turbo

Wokwi: https://wokwi.com/projects/482954671314629633
Baseline aportada por usuario: 45 muestras, render 427,92 ms, TFT 267,67 ms, 1,44 FPS, PSRAM 0 B, SRAM final 273424 B. Se conservan E1 y E1-SAFE intactas.

## Instalación
Detener Wokwi, copiar TODO `sketch/sketch.ino` a la pestaña sketch.ino. Circuito y bibliotecas idénticos. El archivo es autónomo. Arranca en Gouraud, Normal, parcial, rotación. Monitor 115200.
Comandos: g/l calidad, s shiny, a rotación, +/- giro, r reset, p parcial/completo, f un cuadro, i memoria, b benchmark 45 cuadros, h ayuda. Para comparar: iniciar, pulsar b y copiar BENCH 45; pulsar p y luego b para repetir con pantalla completa. La rotación durante b es 0,096 rad/cuadro. FPS y tiempos son de Wokwi, no físicos. Se registran píxeles enviados por cuadro.
## Cambios
- Exactos datos compactos de E1: 1143 vértices, 2282 triángulos, 1937 grupos de normales y ambas paletas.
- Coordenadas pantalla Q4, aristas incrementales enteras, Z16 inverso, interpolación de profundidad y luz Q8. Proyección y luz por normal todavía flotantes; sin división flotante por píxel. Acumulación 32 bits común, 64 bits para caras extremas. Cuantización puede cambiar píxeles de borde.
- Descarte de caras y rectángulos una vez por cuadro, LUT de color solo al cambiar paleta.
- Región sucia = unión de límites visibles anteriores y actuales, incluyendo borrado del fondo; SPI writePixels por bloque en cada franja, sin DMA asíncrona. Un cambio de modo o paleta invalida la región del personaje. Pantalla completa por comando p.
- Solo SRAM: 51200 B para franjas de 40 líneas, respaldo 25600 o 12800 B. Lista de caras preparada añade RAM estática, se informa workspace real. Sin asignación propia por cuadro.
- Comparación C++: 24 orientaciones por combinación Gouraud/LowPoly y normal/shiny, 96 comparaciones contra E1, 480 cuadros Turbo, equivalencia exacta franja/region con framebuffer Turbo, Z y gradiente sintéticos. Métricas IoU y diferencia RGB565; benchmark host de 45 cuadros sin transferencia real. CI también compila ESP32-S3 con PSRAM deshabilitada. No se afirma FPS de Wokwi hasta medirlo.
- `node PokemonLink3D/V2.12-E1-Turbo/generate.mjs` regenera el archivo desde los datos E1.
La animación de rig, voz y visemas continúa pendiente en firmware; esta fase optimiza el rasterizador de pose estática. Créditos modelo titokun y autorización declarada en V2.8.

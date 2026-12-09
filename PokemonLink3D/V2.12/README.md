# Pokémon Link 3D V2.12 — boca y voz

Demo: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-12/
Respaldo intacto: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-11/

Mismo archivo de malla, pesos de rig, pivotes, paletas y WAV que V2.11. Se agrega deformación local de comisuras (ancho/elevación) y lengua (elevación/avance), aplicada antes de la rotación mandibular. Protección de dientes, ojos, crestas y uniones de materiales; atenuación localizada de caras de riesgo en la inicialización, sin coste de comprobación por cuadro. Siete visemas manuales M/A/E/I/O/U/L, coarticulación por interpolación temporal, envolvente de mandíbula y balance espectral acústico. M es cierre/silencio aproximado en modo acústico; L se usa manualmente o con pista. No reconoce fonemas ni transcribe. Opcional: marcas manuales de tiempo del audio (una por línea, segundos y visema); la apertura se modula por energía y los datos permanecen locales.
Ejemplo:
```
0 M
0.25 A
0.60 L
0.90 M
```
Métricas de calidad: [{"corners":32,"tongue":6,"bytes":13716,"maxCorner":0.012338693253695965,"maxTongue":0.043592169880867004,"minDot":0.931070494407186,"minRatio":0.4757117135835799,"flips":0,"checked":255584},{"corners":32,"tongue":6,"bytes":7296,"maxCorner":0.012338693253695965,"maxTongue":0.043592169880867004,"minDot":0.931070494407186,"minRatio":0.4757117135835799,"flips":0,"checked":135744}]. Comparaciones de normales/área en siete poses, 21 mezclas intermedias y cuatro aperturas por malla, no certifican autointersecciones ni colisiones completas. 112 cuadros renderizados con DOM simulado. Pruebas de PCM sintético, WAV demo (${(samples.length/rate).toFixed(2)} s, ${voice.packed.length/2} marcas, ${codes.length} clases acústicas) y pista manual; Chromium verifica audio demo real en CI.
ESP32-S3 N16R8: cero triángulos adicionales, 3 float por vértice para coeficientes precalculados (13716 B cuerpo, 7296 B cabeza), 2 B por salto de 20 ms (~100 B/s, 30 kB para 5 min), un filtro simple por canal durante análisis, no FFT. El análisis web decodifica el PCM completo; para firmware se recomienda flujo PCM por bloques, tablas/punto fijo y coeficientes compactos. No es firmware nativo ni medición física.
Créditos: modelo de titokun, autorización declarada en V2.8. Conserva Smooth/Low Poly, ojos, tacto, expresiones, importación local y audio de V2.11.

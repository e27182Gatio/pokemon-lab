# Pokémon Link 3D V2.9 — Smooth 3D

Demo: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-9/
Respaldo intacto: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-8/

- Malla original V2.8, mismo rig, audio, paletas y selector de alternativa local.
- Low Poly conserva la iluminación plana original. Smooth 3D calcula normales de cara sobre los vértices ya deformados, acumula por grupos de esquina (ponderación por área), normaliza e interpola la intensidad por coordenadas baricéntricas. Conserva crestas, dientes e interior de boca por familia de material y ángulo de referencia de 55°. No modifica la silueta ni añade triángulos.
- Luz ambiental, principal, relleno y contraluz difusas. Sin sombras dinámicas ni texturas. Fondo precalculado; estructuras tipadas reutilizadas por pose; sin normalización por píxel. El perfil Low Poly omite el cálculo de normales suavizadas.
- Diagnóstico de FPS y milisegundos de render web, no benchmark del S3. Cuerpo: 1143 vértices, 2282 triángulos. Cabeza: 608 vértices, 1212 triángulos. Búferes adicionales de normales/luz: 72148 bytes cuerpo, 41192 bytes cabeza (sin contar objetos temporales JS).
- ESP32-S3 N16R8: objetivo futuro C++ RGB565 320x240, framebuffer 153600 B, z-buffer de 16 bits si se valida su precisión, normales/índices compactos, tablas de iluminación o punto fijo, DMA por bloques. No trasladar directamente los búferes RGBA/Float32 del navegador. No hay firmware V2.9 compilado ni medición física.
- Pruebas: `pnpm test` incluye rasterizador simulado, geometría invariante, cambio de modo, normales finitas, aristas, restauración; `pnpm test:browser` verifica interacción en Chromium.
- Créditos: [Low Poly Totodile Keychain #19](https://www.crealitycloud.com/es/model-detail/low-poly-totodile-keychain-19), titokun. Se reutiliza el mismo recurso autorizado según declaración del responsable del proyecto del 9 de diciembre de 2026; véase README V2.8. Pokémon pertenece a sus titulares.

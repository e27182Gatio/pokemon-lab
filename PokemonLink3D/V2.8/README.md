# Pokémon Link 3D V2.8 — Totodile integrado

Demo: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-8/

La página carga automáticamente `totodile-default.json` desde el mismo directorio de GitHub Pages. Incluye los datos originales V2.8 de cuerpo, cabeza, rig, tres paletas y voz WAV. No ejecuta el HTML de origen. Se conserva la importación local de archivos HTML o JSON compatibles con el formato y rig de Totodile V2.8 y un botón para restaurar el modelo predeterminado sin recargar. La importación local no transmite archivos al servidor. El audio empieza solo tras interacción del usuario.

Modelo de referencia: [Low Poly Totodile Keychain | #19](https://www.crealitycloud.com/es/model-detail/low-poly-totodile-keychain-19), listado como titokun. El responsable del proyecto confirmó el 9 de diciembre de 2026 que cuenta con autorización del autor para publicar el modelo. Esta nota registra su declaración; no equivale a una licencia abierta ni verifica un documento de autorización. Pokémon y sus personajes pertenecen a sus respectivos titulares.

La V2.3 continúa disponible sin cambios. C++: `totodile_voice.h` ofrece VoiceEnvelope para bloques PCM (~20 ms). El rig, renderizador, LCD, touch e I2S todavía requieren integración completa en Arduino y pruebas físicas en ESP32-S3. No incluye IA, STT ni importación PKHeX.

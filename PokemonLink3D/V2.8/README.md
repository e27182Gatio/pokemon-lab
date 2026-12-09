# Pokémon Link 3D V2.8 — integración experimental

Demo: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-8/

Selecciona el archivo local `Totodile_V2_8_interactivo.html` del paquete V2.8. La página extrae dos objetos JSON y el WAV integrado; nunca ejecuta código del archivo seleccionado ni lo sube. No se distribuyen la geometría, pesos por vértice ni audio de ese paquete en GitHub. La versión V2.3 sigue disponible sin carga local. El motor V2.8 conserva cuerpo, cabeza, gestos, elasticidad, paletas y voz RMS.

Modelo de referencia: [Low Poly Totodile Keychain | #19](https://www.crealitycloud.com/es/model-detail/low-poly-totodile-keychain-19), listado como titokun. Licencia de redistribución no verificada. Mantener el modelo local hasta confirmar condiciones. El código del motor no concede derechos sobre el personaje o los archivos externos.

C++: `totodile_voice.h` ofrece VoiceEnvelope para bloques PCM de reproducción (~20 ms). El rig, renderizador, LCD, touch e I2S todavía requieren integración completa en Arduino y pruebas en ESP32-S3. No incluye IA, STT ni importación PKHeX.

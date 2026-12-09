# Pokémon Link 3D V2.1 — prototipo

## Vista previa
Abre preview.html en un navegador. Funciona offline. Arrastra el rostro, cambia shiny o activa la animación de voz. El modelo geométrico es de elaboración propia, estilizado, inspirado en Totodile; 458 vértices y 816 triángulos. El render usa rotación, proyección perspectiva, descarte de caras y ordenamiento por profundidad (no z-buffer; puede presentar artefactos de oclusión). No hay texturas ni IA.

## Arduino
1. Instala Arduino IDE 2 y el paquete esp32 de Espressif Systems, y la biblioteca TFT_eSPI de Bodmer.
2. Identifica el MCU, controlador LCD, interfaz y pinout de la placa de pantalla. Configura TFT_eSPI (User_Setup o User_Setup_Select) de acuerdo a esa placa. No hay pinout supuesto en este proyecto. Si es una placa con ESP32 integrado, cargar el sketch allí es el primer ensayo; si la pantalla es accesible por el S3 independiente, adaptar el driver. No conectar las dos placas a ciegas.
3. Abre PokemonLink3D/PokemonLink3D.ino. Selecciona la placa real. Para el S3 N16R8 independiente, ESP32S3 Dev Module si corresponde, 16 MB Flash y OPI PSRAM si la variante lo permite. No aplicar esos ajustes al ESP32 de la pantalla sin verificarlo.
4. Comprueba antes el ejemplo de gráficos TFT_eSPI y la orientación 320x240. Carga el sketch. Monitor serial a 115200: L/R giro, T boca, S paleta shiny, A giro automático.
5. El framebuffer de 320x240 RGB565 requiere 153600 bytes. Si falla su reserva, verificar PSRAM o adaptar a framebuffer parcial. No sobreescribir el firmware GB-Link sin respaldo.

## Límites
Los menús del firmware son visuales, no botones activos todavía. La entrada táctil depende del controlador capacitivo real; la vista web sí permite girar con arrastre. No incluye importador PKHeX, voz, IA, sensores ni transferencia HOME. Las estadísticas son de demostración. El contador FPS del firmware mide intervalos reales de cuadro; no hay estimación garantizada. El sketch no ha sido compilado con el SDK real ni probado sobre hardware físico. Próxima etapa: validar LCD, touch y rendimiento, conectar perfil JSON exportado mediante PKHeX.Core en el Mac y luego agregar audio.

## GitHub Pages
La misma demo se publica desde `public/pokemon-link-3d/index.html`: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/

# Pokémon Link 3D V2.3 — Totodile facetas

## Vista previa
Abre preview.html en un navegador. Funciona offline. Arrastra el rostro, cambia shiny o activa la animación de voz. El modelo geométrico es de elaboración propia, estilizado, inspirado en Totodile; 1349 vértices y 2107 triángulos (1460 en la vista cabeza). El render usa rotación, proyección perspectiva, descarte de caras y ordenamiento por profundidad (no z-buffer; puede presentar artefactos de oclusión). No hay texturas ni IA.

## Arduino
1. Instala Arduino IDE 2 y el paquete esp32 de Espressif Systems, y la biblioteca TFT_eSPI de Bodmer.
2. Identifica el MCU, controlador LCD, interfaz y pinout de la placa de pantalla. Configura TFT_eSPI (User_Setup o User_Setup_Select) de acuerdo a esa placa. No hay pinout supuesto en este proyecto. Si es una placa con ESP32 integrado, cargar el sketch allí es el primer ensayo; si la pantalla es accesible por el S3 independiente, adaptar el driver. No conectar las dos placas a ciegas.
3. Abre PokemonLink3D/PokemonLink3D.ino. Selecciona la placa real. Para el S3 N16R8 independiente, ESP32S3 Dev Module si corresponde, 16 MB Flash y OPI PSRAM si la variante lo permite. No aplicar esos ajustes al ESP32 de la pantalla sin verificarlo.
4. Comprueba antes el ejemplo de gráficos TFT_eSPI y la orientación 320x240. Carga el sketch. Monitor serial a 115200: L/R giro, T boca, S paleta shiny, A giro automático, H alterna cabeza/cuerpo.
5. El framebuffer de 320x240 RGB565 requiere 153600 bytes. Si falla su reserva, verificar PSRAM o adaptar a framebuffer parcial. No sobreescribir el firmware GB-Link sin respaldo.

## Límites
Los menús del firmware son visuales, no botones activos todavía. La entrada táctil depende del controlador capacitivo real; la vista web sí permite girar con arrastre. No incluye importador PKHeX, voz, IA, sensores ni transferencia HOME. Las estadísticas son de demostración. El contador FPS del firmware mide intervalos reales de cuadro; no hay estimación garantizada. El sketch no ha sido compilado con el SDK real ni probado sobre hardware físico. Próxima etapa: validar LCD, touch y rendimiento, conectar perfil JSON exportado mediante PKHeX.Core en el Mac y luego agregar audio.

## GitHub Pages
La misma demo se publica desde `public/pokemon-link-3d/index.html`: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/

## V2.2 — revisión visual
Modelo geométrico propio inspirado en la referencia: cuerpo entero, hocico angular alargado, ojos rojos y blancos, mandíbula articulada, dientes, crestas rojas, pecho rojo, patas y cola. Sin aro ni geometría de llavero. El modo cabeza conserva la animación flotante. Paleta normal y shiny de la versión anterior. Geometría generada con `generate-mesh.mjs`; no incorpora el archivo de una figura externa. El modo web permite alternar vista con un botón; en Arduino se usa H por serial. No se ha medido rendimiento ni compilado el firmware en hardware real.

## V2.3 — Esculpido de referencia
Hocico ancho de sección angular, ojos pintados sobre las propias facetas (no esferas externas), párpado integrado por material, boca y dientes independientes, cuello y tronco continuo, parche rojo integrado, extremidades compactas y cola alargada. Sin aro. Conserva la paleta V2.2 y las dos vistas. El rostro se reconstruye manualmente; una sola vista de referencia no determina la geometría exacta. El firmware mantiene el pintor por profundidad y requiere pruebas físicas.

# E1-SAFE — diagnóstico Wokwi

No sustituye E1. Mismo motor y geometría de V2.12, pero no reserva PSRAM, inicia en Low Poly con un único cuadro y usa franjas de 20 líneas (25600 B combinados RGB565/Z16) o 10 (12800 B) si falla la reserva. Envía píxeles SPI por bloques y cede CPU entre franjas. No modifica la geometría.

Copiar todo sketch-safe.ino a sketch.ino del proyecto Wokwi existente; circuito y bibliotecas sin cambios. Monitor 115200. Esperar SAFE BOOT, TFT OK, SAFE READY, BAND OK y FRAME OK. Si se detiene, copiar última salida. Comandos f cuadro único, g/l calidad, s shiny, +/- giro, a automático (pausa de 500 ms después de cada cuadro), i memoria. FPS máximo estimado por duración del cuadro, no rendimiento físico.

La compilación E1 original pasó: 444554 B Flash, 41908 B variables globales; no demuestra memoria disponible en ejecución. SAFE no requiere PSRAM. No se ha ejecutado el proyecto Wokwi del usuario.

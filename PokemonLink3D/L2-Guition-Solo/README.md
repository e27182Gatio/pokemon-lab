# Pokémon Link Crystal 2.1.0

Guition JC2432W328 de 320 × 240 con ESP32 clásico. La rama contiene firmware y pruebas. El arte privado se entrega solo en el paquete personal. El artefacto de GitHub Actions contiene un binario de compilación, sin los recursos ni el instalador. Utiliza el ZIP completo para instalar.

## Novedades de la V2.1

Cierra el monitor serie y ejecuta primero `source .venv/bin/activate` desde el ZIP extraído después de actualizar. La placa continúa con Crystal y el puerto serie a 115200. La radio sigue en modo de exploración pasiva. Ninguna de estas pruebas requiere una consola ni un código de intercambio.

- `python enlace.py --prueba` exporta un PA9 y lo devuelve a la RAM de la Guition para compararlo byte por byte con la microSD. En la Guition elige INTERCAMBIO, selecciona el PA9 y toca DETALLES. Pulsa Enter en el Mac cuando veas COPIA USB LISTA. El resultado esperado es Ida y vuelta USB idéntica. El original permanece en su caja.
- `python enlace.py --recibir EXPORT/90ED6108.pa9` permite revisar un PA9 del Mac en la pantalla durante 90 segundos. Se puede deslizar para consultar sus cuatro páginas. GUARDAR lo incorpora al banco PA9 solo si es nuevo. CANCELAR o el vencimiento descartan el registro de la memoria temporal. Si se desconecta el cable después de confirmar, consulta el banco antes de repetir la operación. Este modo usa el banco PA9 común, sin asignación manual de casilla.
- `python enlace.py --diagnostico` muestra los puertos serie USB y busca marcadores de compatibilidad en el proyecto opcional ~/Documents/pokeldn. Usa --host para otra carpeta. No ejecuta ese proyecto ni prueba su radio. El número de puertos tampoco identifica por sí mismo una segunda placa. Si falta la carpeta, las pruebas USB de Crystal siguen funcionando.
- `python enlace.py` conserva la exportación de V2.0. La carga por lotes con cargar.py sigue siendo directa y no tiene revisión táctil individual.

## Desde V2.0 por USB

1. Deja la microSD montada. Conserva una copia de tus PA9. Cierra miniterm con Ctrl+] y los otros monitores serie.
2. Descomprime el ZIP completo. En la carpeta de VS Code ejecuta `bash actualizar_rapido.sh`. El puerto por defecto es /dev/cu.usbserial-110. Si cambió, añade la ruta del puerto al comando. Se necesita python3 con Internet para instalar las dependencias.
3. Revisa los nueve bancos PK3 y escribe INSTALAR. El modo rápido compara los registros antes y después y guarda la copia en ~/Documents/PokemonLink-Backups. No respalda la microSD completa. Para incluir también la memoria flash usa `bash actualizar.sh` en su lugar.
4. El instalador copia los recursos en /PL17 y /USB. La primera carga tarda varios minutos. Puede aparecer FALTAN RECURSOS SD durante este proceso. Espera a que finalice y se reinicie la placa. Evita tocar la pantalla durante las transferencias. Si falla después de verificar el firmware, ejecuta `source .venv/bin/activate` y luego `python sd.py cristal`. Los archivos idénticos se omiten. Si otro archivo ya ocupa la ruta, haz una copia de seguridad antes de resolver el conflicto.
5. Sin tarjeta, apaga la Guition, inserta la microSD y reinicia.

## Controles

Toca el inicio para abrir el menú. Tras seleccionar un ejemplar se recuerda su especie y variante shiny. Elige BANCOS PK3 y SD1 para recuperar la primera caja de la tarjeta. Los dos grupos GBA comparten el mismo banco activo. En JUEGOS desliza hacia la izquierda para encontrar LEYENDAS Z-A. Se muestran los ocho grupos incluso si están vacíos. Los formatos PB7, PK8, PB8, PA8 y PK9 figuran pendientes. No se convierten archivos.

Selecciona una casilla y toca DETALLES. Desliza horizontalmente para ver datos, movimientos, IV/EV y procedencia. Toca la imagen para repetir el salto. Mantén el dedo quieto 0,55 segundos y suelta para alternar frente y espalda. Las primeras 251 especies en forma base usan las cuatro láminas aportadas. No se reproducen las animaciones originales del cartucho. Las especies 252–386 usan la vista frontal anterior y el resto muestra texto. Los marcos se dibujan por código. La fuente básica de diagnóstico permanece en el firmware. Las cifras de nivel y experiencia se calculan desde tablas cuando no se informa el nivel. La ficha muestra los identificadores de juego y lugar y conserva los PP de tercera generación. No certifica legalidad.

## Pruebas de comunicación

Con miniterm cerrado, activa `source .venv/bin/activate`. Usa `python enlace.py --diagnostico` para consultar placa, recursos y radio. El barrido no identifica consolas. El indicador ldn=0 señala que no hay un enlace de intercambio activo con Switch.

Para recuperar un PA9 de la Guition, ejecuta `python enlace.py` primero. Abrir el puerto puede reiniciar la placa. En la pantalla toca INTERCAMBIO, selecciona el PA9 y toca DETALLES. También puedes abrir INTERCAMBIO desde una ficha. Cuando aparezca COPIA USB LISTA pulsa Enter en el Mac. La copia se guarda en EXPORT con nombre basado en su CRC. No retires la tarjeta ni cambies de página hasta finalizar. Para volver a importar usa `python cargar.py IMPORT` con tus PA9 en la carpeta IMPORT del Mac. Para PK3 y EK3 usa `python cargar.py IMPORT --caja 1`. Para consultar el banco remoto usa `python sd.py listar /PL15`.

No se integra PokéLDN en esta placa. El flujo heredado switch.py es experimental y requiere equipo externo. El historial de enviados y la elección de destino al recibir de una consola quedan pendientes de un intercambio real. Una copia por USB no se contabiliza como envío.

## Recursos

Láminas frontales y traseras normales y shiny aportadas por el usuario. Atlas PL17 heredado de la V1.9. Datos de referencia de PKHeX (https://github.com/kwsch/PKHeX) y PokéAPI (https://github.com/PokeAPI/pokeapi). Sin sonido. Proyecto personal sin relación oficial con Nintendo.

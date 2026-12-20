# Pokémon Link Crystal 2.3.0

Guition JC2432W328 de 320 × 240 con ESP32 clásico. La rama contiene firmware y pruebas. El arte privado se entrega solo en el paquete personal. El artefacto de GitHub Actions contiene un binario de compilación, sin los recursos ni el instalador. Utiliza el ZIP completo para instalar.

## V2.3 — Enlace local Mac y Guition

Cierra miniterm y ejecuta `bash actualizar_rapido.sh /dev/cu.usbserial-110` desde la carpeta extraída con internet. Escribe INSTALAR cuando se solicite. La actualización rápida conserva la partición de datos y comprueba los PK3. No crea una imagen completa de la flash ni respalda la microSD. Mantén la alimentación durante la instalación. Para una copia completa usa actualizar.sh.

1. Abre INTERCAMBIO, elige un PA9 y entra en DETALLES. En COPIA USB LISTA toca WI-FI. Si solo quieres recibir, toca WI-FI abajo a la izquierda del menú principal.
2. En el Mac conéctate a la red Crystal-XXXX de la pantalla con su clave de 16 caracteres. Acepta permanecer conectado sin internet y permite el acceso a la red local. Cada sesión cambia de red y clave. Admite un equipo. Mantén la clave privada.
3. Ejecuta `python3 wifi.py --prueba` en la carpeta. Vuelve a introducir la clave cuando se solicite. La Guition compara la copia devuelta byte por byte. El Mac conserva el archivo en EXPORT. El original permanece en la tarjeta.
4. Ejecuta `python3 wifi.py --banco 50` para repetir la ida y vuelta sin escribir en la tarjeta. El informe Crystal-WiFi-*.csv queda en el directorio actual. Mide tiempo combinado de descarga y eco, reintentos y RAM mínima muestreada durante la sesión.
5. Para enviar desde el Mac a la Guition usa `python3 wifi.py --recibir EXPORT/1234ABCD.pa9` sustituyendo el nombre por el real. Desliza para revisar y toca GUARDAR o CANCELAR en 90 segundos. Si ya existe se conserva una sola copia.
6. Toca CERRAR para volver a USB y reconecta el Mac a su Wi-Fi habitual. La sesión termina tras cinco minutos sin tráfico válido. Si se corta, vuelve a la red indicada y repite la operación tras revisar la caja. El cliente reintenta pérdidas breves. Un corte después de GUARDAR puede perder la respuesta.

La Guition usa WPA2, UDP local 192.168.4.1 en el puerto 42323, autenticación HMAC-SHA256 y CRC32. El modo local excluye el barrido pasivo y los comandos USB. Permite gestionar PA9 sin un router. No implementa LDN ni intercambio con Nintendo Switch. En Windows usa py -3 en lugar de python3.

## V2.2 — Windows y medición de USB con la radio activa

El inventario de Windows se puede ejecutar antes de actualizar, sin conectar la Guition. Descomprime todo y haz doble clic en diagnostico_windows.cmd. Guarda Crystal-Windows.txt en la misma carpeta. No requiere Python, no instala controladores ni enumera redes cercanas. La columna activo muestra el estado informado por Windows, no la compatibilidad. El puente USB 1A86:7523 de la Guition es serie. No cuenta como Wi-Fi. Los equipos PCI/PCIe no son adaptadores USB. El estado de ldnd.exe solo indica si el archivo se encuentra en la ubicación habitual.

Según https://github.com/Decryptu/pokeldn/blob/main/docs/hardware_adapters.md la alternativa de Windows con ldnd usa un adaptador Wi-Fi USB externo. El proyecto informa pruebas sin conexión y no confirma una consola comercial para ese backend. No cambies el controlador de tu conexión habitual.

Actualiza desde el Mac como se indica abajo. Para medir la convivencia de Crystal y el barrido Wi-Fi, cierra miniterm, activa el entorno y ejecuta `python enlace.py --banco 5`. La pantalla cuenta respuestas USB durante cada barrido. El CSV local incluye respuestas completas, tiempo de ida y vuelta en ms, RAM interna y distribución por canal. Solo se cuentan las respuestas recibidas mientras se está midiendo. Si se interrumpe la prueba se conservan las filas completas. Un campo USB alto no demuestra compatibilidad LDN. Mantén la placa conectada sin tocarla durante la prueba.

Para ejecutar la misma medición en Windows con Python 3.10 o posterior y la V2.3 instalada, abre PowerShell en la carpeta y ejecuta:

```powershell
py -3 -m venv .venv-win
.\.venv-win\Scripts\python.exe -m pip install pyserial==3.5
.\.venv-win\Scripts\python.exe enlace.py --banco 5
```

Si hay varios puentes serie, agrega --puerto COM3 sustituyendo COM3 por el puerto real. La detección busca un único puente 1A86:7523. El controlador de Crystal siempre se comprueba mediante VERSION antes de medir. Para usar la función de envío USB en otro computador, copia el PA9 allí por separado. Los informes de diagnóstico no contienen PA9.

## Funciones de la V2.1

Cierra el monitor serie y ejecuta primero `source .venv/bin/activate` desde el ZIP extraído después de actualizar. La placa continúa con Crystal y el puerto serie a 115200. La radio sigue en modo de exploración pasiva. Ninguna de estas pruebas requiere una consola ni un código de intercambio.

- `python enlace.py --prueba` exporta un PA9 y lo devuelve a la RAM de la Guition para compararlo byte por byte con la microSD. En la Guition elige INTERCAMBIO, selecciona el PA9 y toca DETALLES. Pulsa Enter en el Mac cuando veas COPIA USB LISTA. El resultado esperado es Ida y vuelta USB idéntica. El original permanece en su caja.
- `python enlace.py --recibir EXPORT/1234ABCD.pa9` permite revisar un PA9 del Mac en la pantalla durante 90 segundos. Se puede deslizar para consultar sus cuatro páginas. GUARDAR lo incorpora al banco PA9 solo si es nuevo. CANCELAR o el vencimiento descartan el registro de la memoria temporal. Si se desconecta el cable después de confirmar, consulta el banco antes de repetir la operación. Este modo usa el banco PA9 común, sin asignación manual de casilla.
- `python enlace.py --diagnostico` muestra los puertos serie USB y busca marcadores de compatibilidad en el proyecto opcional ~/Documents/pokeldn. Usa --host para otra carpeta. No ejecuta ese proyecto ni prueba su radio. El número de puertos tampoco identifica por sí mismo una segunda placa. Si falta la carpeta, las pruebas USB de Crystal siguen funcionando.
- `python enlace.py` conserva la exportación de V2.0. La carga por lotes con cargar.py sigue siendo directa y no tiene revisión táctil individual.

## Desde V2.1 por USB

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

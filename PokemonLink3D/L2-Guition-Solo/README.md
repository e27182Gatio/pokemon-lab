# Pokémon Link · Guition Solo 1.6.0

Firmware para JC2432W328 con ESP32 clásico y flash de 4 MiB. El diagnóstico se ejecuta en la radio de la Guition con alimentación USB o batería, sin Mac, PKHeX, otra placa ni conexión a Internet. Conserva las cajas PK3, la carpeta PL15, la calibración y las funciones anteriores. Esta versión mide la radio Wi-Fi. El intercambio autónomo con Nintendo Switch sigue pendiente. La función SWITCH LINK de la V1.5 permanece como opción externa independiente.

## Instalación en Mac desde 1.3.0, 1.4.0, 1.4.1 o 1.5.0

1. Guarda una copia de la microSD con la placa apagada si necesitas conservar también los archivos PA9, el historial y otros archivos de la tarjeta. Inserta la microSD, conecta la Guition y cierra el monitor serie con Ctrl+].
2. Descomprime el ZIP en una carpeta nueva. Abre la carpeta que contiene firmware.bin en VS Code. Ejecuta en la terminal:

```bash
bash actualizar.sh
```

3. Si cambió el puerto, usa `ls /dev/cu.*` y pasa el nombre completo como argumento de actualizar.sh. Se requiere python3 y conexión para instalar dependencias. El instalador crea .venv, comprueba hashes, exporta las nueve cajas, guarda los 4 MiB de flash y verifica el respaldo y la partición. La carpeta privada está en ~/Documents/PokemonLink-Backups/pre160-… El respaldo de flash no incluye la tarjeta.
4. Si los conteos coinciden con tu inventario, escribe INSTALAR. Se actualiza únicamente la aplicación en 0x10000. No toques la pantalla hasta que termine de comparar las cajas. Si aparece una diferencia conserva ambos respaldos y evita escribir en la tarjeta.

## Primera prueba autónoma

1. Alimenta la Guition y abre **RADIO WIFI** arriba a la derecha en la cuadrícula o en **AJUSTES → RADIO WI-FI**. La radio permanece apagada hasta que pulsas **INICIAR**. Cierra primero cualquier sesión USB de Switch Link.
2. Durante el barrido puedes pulsar DETENER o VOLVER. El firmware escucha pasivamente durante 180 ms por canal permitido por el controlador. A los 12 segundos cancela un barrido que no responde. Al completar o cancelar se detiene y libera el controlador Wi-Fi.
3. Revisa el total de puntos de acceso, señal máxima en dBm y duración. Una cifra menos negativa indica mayor intensidad. La gráfica muestra la cantidad por canal en una muestra de hasta 64 puntos. Las barras se ajustan al máximo de cada barrido. Un canal en cero puede quedar fuera de la región del controlador. No se muestran ni se escriben SSID o direcciones MAC. Un resultado vacío no basta para diagnosticar una falla.
4. Toca MEMORIA para revisar RAM interna libre antes del ensayo, mínimo observado, RAM final, mayor bloque disponible, frecuencia de CPU y pausa máxima del bucle. La pausa incluye inicialización y redibujado. La primera ejecución crea el bucle de eventos del sistema, que queda en memoria. Compara la segunda y la tercera en las mismas condiciones.
5. Toca GUARDAR INFORME CSV EN SD para crear y releer un archivo nuevo en /PL16/. No se sobrescriben archivos existentes. Repite dos veces y guarda cada medición. Al terminar toca VOLVER y abre SD1 para comprobar tu caja. Apaga la placa antes de retirar la microSD.

Si no hay táctil, en la cuadrícula mantén BOOT al menos cuatro segundos y suelta para abrir el diagnóstico. En esa vista un toque corto inicia, cancela o repite y uno largo vuelve. Mantener BOOT entre 2,2 y 4 segundos en la cuadrícula sigue cambiando de banco.

## Monitor opcional a 115200 baudios

- `VERSION` identifica la compilación.
- `RADIO TEST` inicia la misma prueba. `RADIO STOP` la cancela.
- `RADIO` muestra el último estado y las cifras en bytes y milisegundos. El estado DONE indica que terminó el barrido, incluso si detectó cero puntos. RSSI 0 significa sin muestra. Los errores muestran un código y la etapa en pantalla. Si aparece un fallo al apagar o liberar la radio, reinicia la placa.
- Durante la medición se permiten consultas de estado y se bloquean los cambios de inventario por USB. Sal de RADIO WIFI antes de abrir Switch Link.

Se hicieron pruebas de compilación y simulación del controlador, estadísticas, cancelación, tiempo de espera y almacenamiento. Hace falta verificar la recepción física, la memoria dinámica y la interacción táctil en la placa.

## Buscar en Guition

Toca CAJAS para ver la ocupación, las estrellas y el total de especies únicas. Pulsa una caja para abrirla. SHINY lista todos los variocolor. BUSCAR # abre un teclado para números nacionales de 1 a 386. El 0 incluye todas las especies. TODOS alterna con SOLO SHINY. Toca el resultado para abrir la ficha. Las cajas marcadas REVISAR o SIN SD se excluyen del índice. Los contadores cuentan ejemplares, incluso copias. DEX cuenta especies distintas. Si cambias de tarjeta, apaga primero la placa.

En la cuadrícula, BOXES, FIND 158 y FIND SHINY por USB consultan el índice sin cambiar de banco. Sal de la búsqueda táctil antes de consultar por serie. Los resultados indican banco y casilla. BANK 1 selecciona SD1. GET 1 lee su primera posición.

## Enlace experimental con Rojo Fuego y Verde Hoja de Switch

La Guition mantiene sus cajas. El Mac gestiona el USB y los archivos. Para un intercambio real se necesita además un host externo PokeLDN ya configurado con radio compatible independiente. La propuesta de L1-Switch-LDN usa una placa ESP32-S3 aparte. No instales el firmware de radio en la Guition. Esta entrega no incorpora software de Nintendo ni configura la radio. No se ha validado con una consola física.

Con el monitor cerrado, ejecuta en la carpeta extraída:

```bash
source .venv/bin/activate
python link.py probar 1/1
```

Esto lee dos veces SD1, casilla 1. El CRC debe coincidir. Si cambió el puerto, coloca --port /dev/cu.usbserial-110 antes de la acción. Para preparar la oferta selecciona dos Pokémon propios diferentes con registro de equipo de 100 bytes. Ejemplo con acompañante en 2/2 y oferta en 1/1, solo si esas posiciones están ocupadas y son aptas para el juego:

```bash
python link.py preparar sesion01 2/2 1/1
```

El segundo se ofrece. Los registros son copias en formato de almacenamiento .ek3, sin alterar los bytes ni liberar el origen. El CRC no valida la legalidad. Evita ejemplares de simulación o de valor en pruebas reales. Si tienes dos copias del mismo Totodile no sirven como pareja. Mantén la carpeta privada.

### Solo con host externo listo y probado

Se espera un proyecto PokeLDN con su propio .venv/bin/python, radio independiente seleccionada en el host y bin/frlg_trade_host.py con soporte para --out-format ek3 y --out-size 100. Documentación externa en https://decryptu.github.io/pokeldn/usage.html. Los requisitos de esa aplicación son independientes. Prueba primero la radio con el diagnóstico L1 del repositorio. No compartas el puerto de la Guition con la radio.

```bash
python link.py intercambiar sesion01 "$HOME/Documents/pokeldn"
```

Revisa la oferta, confirma en Terminal y comprueba el compañero en la consola antes de aceptar en el juego. Solo se solicita un intercambio en Direct Corner. El intercambio real afecta a la partida y puede ser irreversible. Si hay una interrupción, comprueba la partida y recibido.ek3 antes de hacer nada más. El programa bloquea reintentos en la misma sesión. El archivo por sí solo no demuestra que se completó el intercambio.

Una vez confirmado en el juego, importa el archivo recibido a la primera posición libre de una caja, por ejemplo SD3:

```bash
python link.py recibir sesion01 3
```

El firmware controla tamaño, checksum interno y duplicados en destino. El Mac relee y compara los 100 bytes. No hay importación automática a HOME.

## Prueba en la placa

En Serial USB Terminal, 115200 8N1, terminación LF, envía DEVICE, VERSION, BANK 1, STATUS y GET 1 por separado. VERSION informa del medio activo, estado de la SD y detección del touch. SDTEST vuelve a IN0. CALIBRATE inicia la calibración si el controlador I2C responde. Toca las dos cruces soltando entre ellas. La consola registra las coordenadas al tocar.

- Toca una casilla ocupada para ver la ficha, con naturaleza, movimientos, IV y EV. El nivel y los PS se muestran para registros de equipo de 100 bytes. La estrella marca los shiny.
- MOVER en la barra inferior reubica dentro de la misma caja. Para cambiar de caja, toca COPIAR / OTRA CAJA junto a SWITCH LINK. Selecciona destino y modo, toca REVISAR, comprueba la primera casilla libre y toca CONFIRMAR. VOLVER cancela.
- Prueba primero COPIAR a una caja vacía. Apaga y vuelve a verificar los dos registros por GET. MOVER guarda y relee el destino antes de quitar el original. Un corte entre escrituras puede dejar dos copias. Si hay un error comprueba ambas cajas antes de reintentar. Nunca extraigas la SD encendida.
- Sin touch, BOOT corto avanza y BOOT largo abre o vuelve. En la cuadrícula, mantener 2,2 segundos y soltar cambia de banco. Desde USB, COPY 1 2 XXXXXXXX copia la casilla 1 del banco activo a la primera libre del banco 2. Sustituye las ocho X por el CRC de GET 1. El origen queda seleccionado. No hay borrado por USB.
- Si el registro falta, revisa el banco y el diagnóstico antes de importar. Para reimportar un PK3 usa python solo.py "$port" archivo.pk3 --box 2 en una caja disponible. Se ocupa la primera casilla libre y se verifica la lectura. No se restaura automáticamente la posición ni el historial.

## Desarrollo

Desde PokemonLink3D/L2-Guition-Solo ejecuta sh tests/run.sh con g++, Python 3 y pyserial. La compilación requiere el directorio hermano L2-SIM-Dual. El flujo guition-solo.yml genera el atlas con build_assets.py y ejecuta pio run. El binario de aplicación corresponde a .pio/build/guition/firmware.bin. El proyecto gestiona archivos PK3 locales. No se conecta a una consola ni a HOME.

## Prueba opcional de ida y vuelta por USB

Se conserva roundtrip.py de la V1.4.0. Consulta python roundtrip.py -h. Guarda un archivo nuevo, escribe en una caja vacía distinta de la original y verifica ambos extremos. Esta prueba sí escribe en destino. Para solo lectura usa python link.py probar 1/1.

## Anexo opcional de Switch Link 1.5 · Leyendas Pokémon Z-A

### Primera prueba con la Guition y el Mac

El monitor serie debe estar cerrado. Ejecuta desde la carpeta extraída después de actualizar la placa.

```bash
source .venv/bin/activate
python switch.py preparar prueba01
```

Espera a ver OK VERSION 1.6.0 antes de usar el táctil. Abrir el USB puede reiniciar la Guition. Entra en CAJAS, elige SD1, abre la ficha de un Pokémon y toca SWITCH LINK → LEYENDAS Z-A → PREPARAR. El Mac comprueba dos lecturas y guarda una copia en ~/Documents/PokemonLink-Sesiones/prueba01/origen.pk3, con plan.json e historial.jsonl. La selección previa se conserva en su caja. Elige un nombre nuevo para cada intento. Para otro puerto usa por ejemplo python switch.py --port /dev/cu.usbserial-110 preparar prueba02.

Esta prueba termina al mostrar PREPARADO. No abre ninguna conexión con la consola. Puedes practicar con un ejemplar de simulación, pero para probar un intercambio real comienza una sesión nueva con un Pokémon propio compatible con el juego. La opción ROJO F. / VERDE H. guarda la selección FRLG. Sigue la sección de link.py para formar el equipo de dos.

### Conversión local opcional

Requiere el proyecto externo https://github.com/Decryptu/pokeldn con su entorno .venv y su servicio PKHeX operativo. switch.py usa las interfaces Python SERVICE.import_file y validate, y bin/za_host.py del proyecto fuente. Instalar únicamente la app gráfica no proporciona estas rutas. Se puede cambiar la ruta pasando --host antes de la acción. La compatibilidad se basa en la interfaz de main revisada para esta entrega. Una versión distinta puede requerir ajustes.

```bash
python switch.py --host "$HOME/Documents/pokeldn" validar prueba01
python switch.py historial prueba01
```

El servicio intenta convertir la copia a PA9. Revisa los cambios reportados en oferta.json. La conversión puede alterar datos. Si falla, conserva el original y revisa el motivo en el Mac. La validez de un archivo no garantiza que el juego o HOME lo acepte. El programa no genera identificadores de HOME ni transfiere a HOME.

### Intercambio real experimental

Requiere un host PokeLDN ya configurado y probado por separado, con sus requisitos locales y una segunda placa de radio compatible. Consulta https://decryptu.github.io/pokeldn/usage.html y https://decryptu.github.io/pokeldn/hardware_esp32.html. La Guition conserva el firmware del banco. La radio necesita su propio puerto y su propio firmware. No compartas archivos de claves ni los guardes en la sesión. La herramienta delega la conexión en el host externo. No se ha probado con una Switch física.

Ejecuta ls /dev/cu.* antes y después de conectar la radio. Sustituye PUERTO_RADIO por el dispositivo de la segunda placa. El programa rechaza el puerto de la Guition.

```bash
python switch.py za prueba01 --radio /dev/cu.PUERTO_RADIO
```

1. Revisa la oferta. El intercambio cambia la partida y puede ser irreversible. Escribe INTERCAMBIAR solo cuando quieras iniciar una sesión real. La salida del host aparece en Terminal.
2. Espera a RADIO_EN_ESPERA. En Z-A elige intercambio en conexión local. Usa el código de ocho cifras mostrado por el Mac. Comprueba el nombre de la otra parte y ambos Pokémon en pantalla antes de aceptar. No inicies un segundo intercambio en esa sesión.
3. La Guition muestra el estado que informa el proceso externo. USB ACTIVO indica comunicación con el Mac. CONSOLA_CONECTADA indica que una consola se unió, sin confirmar que se intercambiaron Pokémon. El host tiene un plazo de cinco minutos y solicita cerrar al volver a las cajas. No desconectes las placas durante la animación.
4. El Mac conserva recibido.pa9. Solo si el juego confirma el resultado escribe RECIBIDO. La Guition verifica el CRC y relee el archivo en la SD. Los PA9 se guardan en /PL15/<CRC>.PA9, fuera de las nueve cajas PK3. En esta versión se consultan como archivos y por historial desde el Mac. No retires la microSD con la placa encendida.
5. Si la SD falló después de recibir el archivo, usa python switch.py guardar prueba01 para repetir únicamente el archivado de una recepción registrada. Nunca repitas el intercambio para recuperar un archivo. Si la sesión terminó de forma inesperada comprueba primero el juego y el directorio de sesión. El archivo intento protege frente a repeticiones accidentales. Mantén privados los respaldos y las sesiones.

### Pruebas

El flujo de CI ejecuta pruebas de inventario, exportación, traslados y protocolo USB, más los tamaños PA9 de 328 y 344 bytes, CRC, sesión repetida, cancelación y archivos modificados. Las pruebas automatizadas usan un doble del servicio, una placa simulada y un host simulado. No prueban recepción de radio, compatibilidad del Pokémon ni aceptación real del juego.


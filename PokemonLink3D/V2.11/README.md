# Pokémon Link 3D V2.11 — ojos y expresiones

Demo: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-11/
Respaldo: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-10/

Relieve ocular por desplazamiento lateral de vértices interiores; bordes de materiales y resto del cuerpo se preservan. Mismo índice, número de triángulos (2282/1212), pesos y pivotes. Iris, pupila elíptica, brillo y párpados procedurales sobre superficie ocular, sin globos oculares separados. Mirada amortiguada en tiempo real, parpadeo de 90 ms cierre, 35 ms pausa, 175 ms apertura más filtro; patrón variable determinista con doble parpadeo. Se conserva audio, paletas, tacto y Smooth/Low Poly. Importación V2.8–V2.11 con formato compatible.
Escultura reproducible con `node PokemonLink3D/V2.11/generate.mjs`.
Métricas: `{"scale":1,"full":{"changed":11,"max":0.015824649999999996,"minDot":0.7703320259808297,"minRatio":0.6943796736544751,"flips":0,"checked":9128},"head":{"changed":11,"max":0.015824649999999996,"minDot":0.7703320259808297,"minRatio":0.6943796736544751,"flips":0,"checked":4848}}`.
Pruebas de orientación/área con cuatro aperturas de mandíbula; 48 cuadros en rasterizador simulado (dos vistas, dos modos, tres estados de párpado, cuatro cuadros por estado). No certifica autointersecciones, fidelidad oficial o rendimiento físico.
ESP32-S3: cero triángulos adicionales; shader ocular solo en triángulos de ojos, aritmética simple por píxel, interpolación temporal una vez por cuadro; en C++ futuro considerar LUT y punto fijo. No es firmware nativo ni benchmark S3.
Créditos: mismo recurso de titokun, autorización declarada en V2.8.

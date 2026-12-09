# Pokémon Link 3D V2.10 — geometría redondeada
Demo: https://e27182gatio.github.io/pokemon-lab/pokemon-link-3d/v2-10/
V2.9 y V2.8 permanecen intactas.
Referencia visual: https://legends.pokemon.com/es-es/story-world/pokemon/totodile (no se usa malla oficial).
Esculpido offline reproducible por `node PokemonLink3D/V2.10/generate.mjs`: relajación localizada y desplazamiento convexo con atenuación local por caras de riesgo en hocico, mejillas y abdomen; limita movimiento a 42% de arista mínima y protege vértices incidentes a dientes, boca, lengua, ojos y crestas. Comparte desplazamientos cabeza/cuerpo. Sin nuevos triángulos: cuerpo 1143/2282, cabeza 608/1212. Rig, pivotes, materiales, paletas y WAV idénticos. Smooth/Low Poly de V2.9.
Métricas de malla (unidades normalizadas, no cm):
```json
{
  "meanLocalFactor": 0.9942464074803149,
  "attenuationPasses": 4,
  "full": {
    "changed": 189,
    "max": 0.07154883210475561,
    "regionCounts": [
      47,
      41,
      81
    ],
    "minDot": 0.3973346681263829,
    "minRatio": 0.5758562569458123,
    "flips": 0,
    "checked": 9128
  },
  "head": {
    "changed": 96,
    "max": 0.04841341054113217,
    "regionCounts": [
      47,
      41,
      0
    ],
    "minDot": 0.5458803903315026,
    "minRatio": 0.5758562569458123,
    "flips": 0,
    "checked": 4848
  }
}
```
Puerta de calidad: comparación de normales de cada cara y área relativa en cuatro aperturas de mandíbula (0,10,23,33 grados), sin inversiones respecto a la referencia ni reducción de área por debajo de 30% para caras evaluadas. No certifica ausencia de autointersecciones ni fidelidad exacta. Pruebas de rasterizador con ambas vistas, ambos modos y tres aperturas. Las pruebas Playwright ejecutan el flujo web.
ESP32-S3: no se agregan vértices, polígonos ni cálculos de escultura en ejecución. No es firmware nativo y no se ha medido FPS físico.
Créditos y autorización: mismo modelo de titokun y declaración documentada en V2.8. Pokémon pertenece a sus titulares.

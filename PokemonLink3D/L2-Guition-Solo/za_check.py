"""Offline adapter, launched with the external PokeLDN project's interpreter."""
import base64
import json
import os
import sys
from pathlib import Path

def main():
    origin, destination = map(Path, sys.argv[1:])
    sys.path.insert(0, os.getcwd())
    from pokeldn import pokemon
    if pokemon.SERVICE.allow_illegal:
        raise SystemExit("Se requiere validación de legalidad.")
    reply = pokemon.SERVICE.import_file("za", str(origin))
    if not reply.get("legal"):
        raise SystemExit("PKHeX rechazó el registro.")
    data = base64.b64decode(reply["data"], validate=True)
    if len(data) not in (328, 344):
        raise SystemExit("Longitud PA9 inesperada")
    # Validate the proposed game record before handing the copy to the host.
    pokemon.validate("za", data)
    with destination.open("xb") as f:
        f.write(data)
    info = dict(description=pokemon.summary(reply), changes=reply.get("repaired", []),
                tracker=reply.get("home_tracker"), legal=reply["legal"])
    with destination.with_suffix(".json").open("x") as out:
        json.dump(info, out, ensure_ascii=False, indent=2)
    print(json.dumps(info, ensure_ascii=False, indent=2))

if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Build compact 32x32 indexed sprite atlas from pinned PokeAPI sources.
Game art copyright remains with its respective owners; personal fan project.
"""
import csv, io, json, pathlib, sys, unicodedata, urllib.request
from PIL import Image
ROOT=pathlib.Path(__file__).resolve().parents[1]
SRC="8ad646541e6b13fd4a51734ea7444bfd4da224be"
SPRITES="d7b009d97244ac1454f6ef44ed808ad5b9f8edab"
base=f"https://raw.githubusercontent.com/PokeAPI/pokeapi/{SRC}/data/v2/csv/"
def rows(name):
    with urllib.request.urlopen(base+name+".csv", timeout=90) as f:
        return list(csv.DictReader(io.StringIO(f.read().decode("utf-8"))))
def ascii_name(s):
    return unicodedata.normalize("NFKD",s.replace("♀"," F").replace("♂"," M")).encode("ascii","ignore").decode()
def string(s):return json.dumps(ascii_name(s),ensure_ascii=True)
def rgb565(rgb):
    r,g,b=rgb;return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def sprite(path):
    im=Image.open(path).convert("RGBA")
    bbox=im.getbbox()
    if bbox is None:raise ValueError(f"empty sprite {path}")
    im=im.crop(bbox)
    im.thumbnail((32,32),Image.Resampling.NEAREST)
    canvas=Image.new("RGBA",(32,32));canvas.paste(im,((32-im.width)//2,(32-im.height)//2))
    # reserve palette index zero for transparent pixels.
    rgb=canvas.convert("RGB").quantize(colors=15,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    pal=rgb.getpalette() or []
    pal=(pal+[0]*45)[:45]
    colors=[0]+[rgb565(pal[i*3:i*3+3]) for i in range(15)]
    indices=[(v+1 if a>=128 else 0) for v,a in zip(rgb.getdata(),canvas.getchannel("A").getdata())]
    packed=[indices[i]*16+indices[i+1] for i in range(0,1024,2)]
    assert len(packed)==512 and any(packed)
    return "{ {"+",".join(map(str,colors))+"}, {"+",".join(map(str,packed))+"} }"
def main():
    sprites=pathlib.Path(sys.argv[1])
    mapping={int(r["game_index"]):int(r["pokemon_id"]) for r in rows("pokemon_game_indices") if r["version_id"]=="10" and int(r["pokemon_id"])<=386}
    assert set(mapping.values())==set(range(1,387)),f"Gen III coverage: {len(mapping)}"
    assert set(mapping)==set(range(1,252))|set(range(277,412)),f"Unexpected internal indexes {len(mapping)}"
    names={int(r["pokemon_species_id"]):r["name"] for r in rows("pokemon_species_names") if r["local_language_id"]=="7" and int(r["pokemon_species_id"])<=386}
    moves={int(r["move_id"]):r["name"] for r in rows("move_names") if r["local_language_id"]=="7" and int(r["move_id"])<=354}
    assert len(names)==386 and len(moves)==354
    nature=["Fuerte","Hurana","Audaz","Firme","Picara","Osada","Docil","Placida","Agitada","Floja","Miedosa","Activa","Seria","Alegre","Ingenua","Modesta","Afable","Mansa","Timida","Alocada","Serena","Amable","Grosera","Cauta","Rara"]
    out=ROOT/"include/assets_generated.h"
    with out.open("w") as f:
        f.write("#pragma once\n#include <stdint.h>\n#include <pgmspace.h>\nstruct SpriteAsset {uint16_t pal[16]; uint8_t pix[512];};\n")
        f.write("static const uint16_t species_to_dex[412] PROGMEM={"+",".join(str(mapping.get(i,0)) for i in range(412))+"};\n")
        for name,data in [("species_names",["-"]+[names[i] for i in range(1,387)]),("move_names",["-"]+[moves[i] for i in range(1,355)]),("nature_names",nature)]:
            f.write("static const char* const "+name+"[]={"+",".join(map(string,data))+"};\n")
        f.write("static const SpriteAsset sprite_assets[772] PROGMEM={\n")
        for dex in range(1,387):
            for shiny in (False,True):
                path=sprites/("shiny" if shiny else "")/f"{dex}.png"
                f.write(sprite(path)+",\n")
        f.write("};\nstatic_assert(sizeof(sprite_assets)==772*544,\"sprite size\");\n")
    print("ASSET PASS: 386 species, 772 sprites, 354 moves, 25 natures, 419968 sprite bytes")
if __name__=="__main__":main()

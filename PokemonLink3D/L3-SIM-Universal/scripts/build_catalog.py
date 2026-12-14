"""Generate offline catalog and copy all 772 pinned Gen III sprites."""
import csv,io,json,pathlib,shutil,sys,urllib.request
ROOT=pathlib.Path(__file__).resolve().parents[1]
BASE="https://raw.githubusercontent.com/PokeAPI/pokeapi/8ad646541e6b13fd4a51734ea7444bfd4da224be/data/v2/csv/"
def rows(n):
    with urllib.request.urlopen(BASE+n+".csv",timeout=90) as r:return list(csv.DictReader(io.StringIO(r.read().decode())))
def main():
    src=pathlib.Path(sys.argv[1]);dst=ROOT/"web/sprites";(dst/"shiny").mkdir(parents=True,exist_ok=True)
    m={int(r["game_index"]):int(r["pokemon_id"]) for r in rows("pokemon_game_indices") if r["version_id"]=="10" and int(r["pokemon_id"])<=386}
    names={int(r["pokemon_species_id"]):r["name"] for r in rows("pokemon_species_names") if r["local_language_id"]=="7" and int(r["pokemon_species_id"])<=386}
    moves={int(r["move_id"]):r["name"] for r in rows("move_names") if r["local_language_id"]=="7" and int(r["move_id"])<=354}
    assert set(m.values())==set(names)==set(range(1,387))
    assert set(m)==set(range(1,252))|set(range(277,412))
    assert set(moves)==set(range(1,355))
    for dex in range(1,387):
        for sub in ("","shiny"):
            p=src/sub/f"{dex}.png";assert p.read_bytes().startswith(b"\x89PNG\r\n\x1a\n");shutil.copyfile(p,dst/sub/p.name)
    (ROOT/"catalog.json").write_text(json.dumps(dict(map=m,names=names,moves=moves),ensure_ascii=False),encoding="utf-8")
    print("L3 ASSETS PASS: 386 species, 772 PNGs, 354 Spanish moves")
if __name__=="__main__":main()

import pathlib,shutil,sys,json
root=pathlib.Path(sys.argv[1]);out=pathlib.Path("wwwroot/sprites")
(out/"shiny").mkdir(parents=True,exist_ok=True)
missing=[];n=0
for dex in range(1,1026):
    for sub in ("","shiny"):
        p=root/sub/f"{dex}.png"
        if not p.is_file() or not p.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"):
            missing.append((dex,sub or "normal"));continue
        shutil.copyfile(p,out/sub/p.name);n+=1
(out/"coverage.json").write_text(json.dumps({"copied":n,"missing":missing}))
assert n>=1500, f"Unexpected coverage: {n}"
print(f"L4 SPRITE PASS: {n}/2050, missing={len(missing)}")

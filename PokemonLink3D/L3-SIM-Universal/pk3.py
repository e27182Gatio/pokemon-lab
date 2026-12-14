"""Decode original encrypted Gen III records; no modern-format conversion."""
import struct, itertools, zlib
ORDER=tuple("".join(p) for p in itertools.permutations("GAEM"))
NATURES="Fuerte Huraña Audaz Firme Pícara Osada Dócil Plácida Agitada Floja Miedosa Activa Seria Alegre Ingenua Modesta Afable Mansa Tímida Alocada Serena Amable Grosera Cauta Rara".split()
def crc(p):return f"{zlib.crc32(p)&0xffffffff:08X}"
def u16(b,i):return struct.unpack_from("<H",b,i)[0]
def u32(b,i):return struct.unpack_from("<I",b,i)[0]
def name(b):
    return "".join(chr(x-0xbb+65) if 0xbb<=x<=0xd4 else chr(x-0xd5+97) if 0xd5<=x<=0xee else chr(x-0xa1+48) if 0xa1<=x<=0xaa else " " if x==0 else "?" for x in b.split(b"\xff")[0])
def decode(p,catalog):
    if len(p) not in (80,100):raise ValueError("Tamaño PK3 inválido")
    pid,ot=struct.unpack_from("<II",p)
    key=struct.pack("<I",pid^ot)
    raw=bytes(x^key[i%4] for i,x in enumerate(p[32:80]))
    if sum(struct.unpack("<24H",raw))&65535!=u16(p,28):raise ValueError("Checksum PK3 incorrecto")
    if p[19]&5 or not p[19]&2:raise ValueError("Registro inválido o huevo no admitido")
    blocks={k:raw[i*12:i*12+12] for i,k in enumerate(ORDER[pid%24])}
    g,a,e,m=(blocks[k] for k in "GAEM")
    species=u16(g,0);dex=catalog["map"].get(str(species))
    if not dex:raise ValueError("Especie PK3 no reconocida")
    iv=u32(m,4)
    if iv>>30&1:raise ValueError("Huevo no admitido")
    level=p[84] if len(p)==100 else None
    if level is not None and (not 1<=level<=100 or not u16(p,88) or u16(p,86)>u16(p,88)):raise ValueError("Datos de equipo inválidos")
    moves=[u16(a,i*2) for i in range(4)]
    return dict(species=species,dex=dex,name=catalog["names"][str(dex)],nickname=name(p[8:18]),trainer=name(p[20:27]),shiny=((pid&65535)^(pid>>16)^(ot&65535)^(ot>>16))<8,level=level,xp=u32(g,4),nature=NATURES[pid%25],moves=[catalog["moves"].get(str(x),f"ID {x}") if x else "—" for x in moves],iv=[(iv>>(5*i))&31 for i in range(6)],ev=list(e[:6]),size=len(p),crc=crc(p),checksum=f"{u16(p,28):04X}",format="PK3")

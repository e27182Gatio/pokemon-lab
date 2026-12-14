// SPDX-License-Identifier: GPL-3.0-or-later
using PKHeX.Core;
using System.Security.Cryptography;
using System.Text.Json;

public static class Engine
{
    public const string CoreRevision = "95a9d43196354e62679eab04b0ae37ea67dfb9be";
    public record Profile(string Id,string Label,string Format,IPersonalTable Table);
    public static readonly Profile[] Games = [
        new("frlg","Rojo Fuego / Verde Hoja","pk3",PersonalTable.FR),
        new("lgpe","Let's Go Pikachu / Eevee","pb7",PersonalTable.GG),
        new("swsh","Espada / Escudo","pk8",PersonalTable.SWSH),
        new("bdsp","Diamante Brillante / Perla Reluciente","pb8",PersonalTable.BDSP),
        new("pla","Leyendas Pokémon: Arceus","pa8",PersonalTable.LA),
        new("sv","Escarlata / Púrpura","pk9",PersonalTable.SV),
        new("za","Leyendas Pokémon: Z-A","pa9",PersonalTable.ZA)
    ];
    public static PKM Create(string fmt) => fmt switch {
        "pk3"=>new PK3(),"pb7"=>new PB7(),"pk8"=>new PK8(),"pb8"=>new PB8(),
        "pa8"=>new PA8(),"pk9"=>new PK9(),"pa9"=>new PA9(),_=>throw new ArgumentException("Formato no admitido")
    };
    public static int[] Sizes(string fmt) { var p=Create(fmt);return new[]{p.SIZE_STORED,p.SIZE_PARTY}.Distinct().ToArray(); }
    private static PKM Parse(string fmt,byte[] b)
    {
        if(!Sizes(fmt).Contains(b.Length))throw new ArgumentException($"Tamaño incorrecto para {fmt}: {b.Length} bytes");
        // Constructors may decrypt in-place. Never modify the caller's original buffer.
        byte[] copy=(byte[])b.Clone();
        return fmt switch {"pk3"=>new PK3(copy),"pb7"=>new PB7(copy),"pk8"=>new PK8(copy),"pb8"=>new PB8(copy),"pa8"=>new PA8(copy),"pk9"=>new PK9(copy),"pa9"=>new PA9(copy),_=>throw new ArgumentException("Formato no admitido")};
    }
    private static string Lookup(IReadOnlyList<string> list,int index)=>index>=0&&index<list.Count?list[index]:$"ID {index}";
    private static bool Matches(string fmt,string detection) => detection.Equals("Format"+fmt,StringComparison.OrdinalIgnoreCase)
        || (detection=="Format8or8b" && fmt is "pk8" or "pb8")
        || (detection=="Format9or9a" && fmt is "pk9" or "pa9");
    public static object Inspect(byte[] raw,string format,string game)
    {
        format=format.ToLowerInvariant().TrimStart('.');
        var target=Games.SingleOrDefault(g=>g.Id==game)??throw new ArgumentException("Juego no reconocido");
        var source=Games.SingleOrDefault(g=>g.Format==format)??throw new ArgumentException("Formato no reconocido");
        var p=Parse(format,raw);
        if(!p.Valid||!p.ChecksumValid||p.Species==0||p.Species>p.MaxSpeciesID)
            throw new ArgumentException("Registro vacío o integridad/checksum inválido");
        if(p is PK3 pk3 && (pk3.FlagIsBadEgg||!pk3.FlagHasSpecies))throw new ArgumentException("Cabecera PK3 inválida");
        var detection=EntityFormat.GetFormat((byte[])raw.Clone()).ToString();
        bool plausible=Matches(format,detection);
        // This detector is heuristic, especially for equal-length native layouts.
        bool ambiguous=detection is "Format8or8b" or "Format9or9a";
        bool sourcePresent=source.Table.IsPresentInGame(p.Species,p.Form);
        bool present=target.Table.IsPresentInGame(p.Species,p.Form);
        bool native=source.Format==target.Format;
        string legal="not_checked";
        if(sourcePresent && plausible) {
            try { var la=new LegalityAnalysis(p,source.Table);legal=!la.Parsed?"not_checked":la.Valid?"valid":"invalid"; }
            catch(Exception){legal="not_checked";}
        }
        string status=!plausible?"format_uncertain":!sourcePresent?"source_species_absent":!present?"species_absent":!native?"conversion_required":p.IsEgg?"egg_manual_review":legal=="valid"&&!ambiguous?"native_candidate":"manual_review";
        var strings=GameInfo.GetStrings("es");
        var pokemon=new {
            dex=p.Species,form=p.Form,name=Lookup(strings.Species,p.Species),nickname=p.Nickname,trainer=p.OriginalTrainerName,
            shiny=p.IsShiny,egg=p.IsEgg,level=sourcePresent?(int?)p.CurrentLevel:null,nature=Lookup(strings.Natures,(int)p.Nature),
            moves=new[]{p.Move1,p.Move2,p.Move3,p.Move4}.Select(m=>m==0?"—":Lookup(strings.Move,m)).ToArray(),
            xp=p.EXP,iv=new[]{p.IV_HP,p.IV_ATK,p.IV_DEF,p.IV_SPE,p.IV_SPA,p.IV_SPD},
            ev=new[]{p.EV_HP,p.EV_ATK,p.EV_DEF,p.EV_SPE,p.EV_SPA,p.EV_SPD},origin=p.Version.ToString()
        };
        return new {pokemon,format,bytes=raw.Length,sha256=Convert.ToHexString(SHA256.HashData(raw)).ToLowerInvariant(),
            integrity=true,detection,ambiguous,formatPlausible=plausible,sourcePresent,legal,target=new {target.Id,target.Label,target.Format,speciesPresent=present,native,status},
            profiles=Games.Select(g=>new {g.Id,g.Label,g.Format,speciesPresent=g.Table.IsPresentInGame(p.Species,p.Form),native=g.Format==format}).ToArray(),
            coreRevision=CoreRevision,realTrade=false};
    }
    public static void SelfTest()
    {
        var versions=new[]{GameVersion.FR,GameVersion.GP,GameVersion.SW,GameVersion.BD,GameVersion.PLA,GameVersion.SL,GameVersion.ZA};
        int total=0;
        for(int i=0;i<Games.Length;i++) {
            var g=Games[i];var p=Create(g.Format);
            p.Species=25;p.Version=versions[i];p.Language=2;p.TID16=12345;p.SID16=10;p.PID=0x12345678;p.Nickname="Pikachu";p.OriginalTrainerName="SIM";p.EXP=3375;
            if(p is PK3 p3)p3.FlagHasSpecies=true;
            p.RefreshChecksum();
            foreach(int size in Sizes(g.Format)) {
                byte[] raw=new byte[size];p.Data[..size].CopyTo(raw);
                Check(raw,g);
                byte[] enc=new byte[size];if(size==p.SIZE_PARTY)p.WriteEncryptedDataParty(enc);else p.WriteEncryptedDataStored(enc);
                Check(enc,g);total+=2;
                raw[40]^=1;
                try {Inspect(raw,g.Format,g.Id);throw new Exception("Corruption accepted: "+g.Format);}catch(ArgumentException){}
            }
            Console.WriteLine($"PASS {g.Format} {string.Join('/',Sizes(g.Format))} bytes: encrypted/decrypted, checksum, species, native profile");
        }
        if(PersonalTable.GG.IsPresentInGame(158,0))throw new Exception("Unexpected LGPE Totodile");
        if(!PersonalTable.FR.IsPresentInGame(158,0))throw new Exception("Expected FR Totodile");
        Console.WriteLine($"L4 CORE PASS: {total} format/size/encoding vectors + corruption and destination table");
        static void Check(byte[] raw,Profile g) {
            var hash=SHA256.HashData(raw);
            var j=JsonSerializer.SerializeToElement(Inspect(raw,g.Format,g.Id),new JsonSerializerOptions(JsonSerializerDefaults.Web));
            if(j.GetProperty("pokemon").GetProperty("dex").GetInt32()!=25||!j.GetProperty("integrity").GetBoolean()||!j.GetProperty("target").GetProperty("native").GetBoolean()||!j.GetProperty("target").GetProperty("speciesPresent").GetBoolean()||!hash.SequenceEqual(SHA256.HashData(raw)))throw new Exception("Inspection failed: "+g.Format);
        }
    }
}

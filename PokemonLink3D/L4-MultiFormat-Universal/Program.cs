// SPDX-License-Identifier: GPL-3.0-or-later
using System.Net;
using System.Security.Cryptography;
using System.Text.Json;
if(args.Contains("--self-test")) {Engine.SelfTest();return;}
if(args.Length==4 && args[0]=="--inspect") {
    var f=new FileInfo(args[1]);if(!f.Exists||f.Length>376)throw new ArgumentException("Archivo no válido");
    Console.WriteLine(JsonSerializer.Serialize(Engine.Inspect(File.ReadAllBytes(f.FullName),args[2],args[3]),new JsonSerializerOptions(JsonSerializerDefaults.Web){WriteIndented=true}));return;
}
var builder=WebApplication.CreateBuilder(new WebApplicationOptions{Args=Array.Empty<string>(),ContentRootPath=AppContext.BaseDirectory,WebRootPath=Path.Combine(AppContext.BaseDirectory,"wwwroot")});
builder.WebHost.ConfigureKestrel(o=>{o.Listen(IPAddress.Loopback,8766);o.Limits.MaxRequestBodySize=4096;});
var app=builder.Build();
string token=Convert.ToHexString(RandomNumberGenerator.GetBytes(32));
app.Use(async(ctx,next)=>{
    if(ctx.Request.Host.Value!="127.0.0.1:8766"&&ctx.Request.Host.Value!="localhost:8766"){ctx.Response.StatusCode=403;return;}
    ctx.Response.Headers["Cache-Control"]="no-store";ctx.Response.Headers["X-Content-Type-Options"]="nosniff";
    ctx.Response.Headers["Content-Security-Policy"]="default-src 'self'; img-src 'self'; style-src 'self'; script-src 'self'; frame-ancestors 'none'; base-uri 'none'";
    await next();
});
app.UseDefaultFiles();app.UseStaticFiles();
app.MapGet("/api/config",()=>Results.Json(new {token,profiles=Engine.Games.Select(g=>new{g.Id,g.Label,g.Format,sizes=Engine.Sizes(g.Format)}),coreRevision=Engine.CoreRevision}));
app.MapPost("/api/inspect",async(HttpContext c)=>{
    if((c.Request.Headers.Origin!="http://127.0.0.1:8766"&&c.Request.Headers.Origin!="http://localhost:8766")||c.Request.Headers["X-Link-Token"]!=token)return Results.StatusCode(403);
    try{
        var fmt=c.Request.Query["format"].ToString();var game=c.Request.Query["game"].ToString();
        using var ms=new MemoryStream();await c.Request.Body.CopyToAsync(ms);
        if(ms.Length is <80 or >376)return Results.BadRequest(new{error="Tamaño no admitido"});
        return Results.Json(Engine.Inspect(ms.ToArray(),fmt,game));
    }catch(ArgumentException e){return Results.BadRequest(new{error=e.Message});}
    catch(Exception){return Results.BadRequest(new{error="No se pudo interpretar el archivo con el formato indicado."});}
});
Console.WriteLine("L4 MultiFormat | http://127.0.0.1:8766 | Solo local | PKHeX.Core GPL-3.0-or-later");
app.Run();

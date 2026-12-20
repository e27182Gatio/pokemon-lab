@echo off
setlocal
cd /d "%~dp0"
echo Crystal 2.2 - inventario local de Windows
echo No cambia controladores. No abre puertos ni necesita Python.
powershell.exe -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $os=Get-CimInstance Win32_OperatingSystem; $out=@('Crystal 2.2 - hardware',($os.Caption+' / '+$os.OSArchitecture+' / build '+$os.BuildNumber)); $net=Get-CimInstance Win32_NetworkAdapter; foreach($n in $net){$id=$n.PNPDeviceID; if($id -match '^USB.VID_([A-F0-9]{4}).PID_([A-F0-9]{4})'){$bus='USB '+$Matches[1]+':'+$Matches[2]}elseif($id -match '^PCI.'){ $bus='PCI/PCIe' }else{continue}; $out+=($bus+'  '+$n.Name+'  activo='+$n.NetEnabled)}; $dev=Get-CimInstance Win32_PnPEntity | Where-Object { $_.PNPClass -eq 'Ports' }; foreach($d in $dev){if($d.PNPDeviceID -match '^USB.VID_([A-F0-9]{4}).PID_([A-F0-9]{4})' -and $d.Name -match 'COM[0-9]+'){ $com=$Matches[0];$null=$d.PNPDeviceID -match 'VID_([A-F0-9]{4}).PID_([A-F0-9]{4})';$out+=('Serie '+$com+'  '+$Matches[1]+':'+$Matches[2]) }}; $out+=('ldnd.exe en ruta estandar = '+(Test-Path -LiteralPath (Join-Path $env:APPDATA 'pokeldn/ldnd/ldnd.exe'))); $out+='Un dispositivo USB no garantiza compatibilidad con Pokeldn. 1A86:7523 es el puente serie.'; $out; $out | Set-Content -Encoding UTF8 -LiteralPath 'Crystal-Windows.txt'"
if errorlevel 1 (
 echo No se pudo terminar el inventario. Revisa el mensaje de Windows.
 if not "%~1"=="ci" pause
 exit /b 1
)
echo Informe guardado en Crystal-Windows.txt
if not "%~1"=="ci" pause
exit /b 0

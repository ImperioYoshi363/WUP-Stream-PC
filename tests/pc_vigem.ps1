# pc_vigem.ps1: WUP Stream PC when ViGEmBus is missing: the questions, the answers and every way the setup can end. With a
# test build (EXTRA=/define:PRUEBA), a pretend engine, a pretend setup and a server on this computer: the real driver is not touched.
param([string]$exe,[string]$setup,[string]$out)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,System.Drawing
Add-Type 'using System;using System.Runtime.InteropServices;public static class U{[DllImport("user32.dll")]public static extern bool PrintWindow(IntPtr h,IntPtr d,uint f);[DllImport("user32.dll")]public static extern bool GetWindowRect(IntPtr h,out R r);public struct R{public int l,t,r,b;}[DllImport("user32.dll")]public static extern bool SetProcessDPIAware();}'
[void][U]::SetProcessDPIAware()
$A=[System.Windows.Automation.AutomationElement]; $script:bad=0
$good=(Get-FileHash $setup -Algorithm SHA256).Hash
Set-Content "$(Split-Path $exe)\WUP Stream PC.ini" 'idioma=es' -Encoding ascii   # (these texts are the Spanish ones)
$env:WUPSTREAM_PC_SOLO='127.0.0.9'; $env:PRUEBA_ESTADO="$out\estado.txt"
function Open($state,$path,$hash,$leaves,$code){ Set-Content $env:PRUEBA_ESTADO $state -Encoding ascii; $env:PRUEBA_URL="http://127.0.0.1:8931/$path"; $env:PRUEBA_SHA=$hash; $env:PRUEBA_DEJA="$leaves"; $env:PRUEBA_CODIGO="$code"
  $script:p=Start-Process $exe -PassThru; for($i=0;$i -lt 60 -and [int64]$p.MainWindowHandle -eq 0;$i++){Start-Sleep -m 100;$p.Refresh()}; $script:root=$A::FromHandle($p.MainWindowHandle) }
function Find($id){ $root=$A::FromHandle($p.MainWindowHandle); $root.FindFirst('Descendants',(New-Object System.Windows.Automation.PropertyCondition($A::AutomationIdProperty,$id))) }
function Name($id){ $e=Find $id; if($e -and !$e.Current.IsOffscreen){$e.Current.Name}else{''} }
function Press($id){ (Find $id).GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke() }
function Shot($n){ Start-Sleep -m 200; $r=New-Object U+R; [void][U]::GetWindowRect($p.MainWindowHandle,[ref]$r); $b=New-Object Drawing.Bitmap ($r.r-$r.l),($r.b-$r.t); $g=[Drawing.Graphics]::FromImage($b); $d=$g.GetHdc(); [void][U]::PrintWindow($p.MainWindowHandle,$d,2); $g.ReleaseHdc($d); $b.Save("$out\$n.png") }
function Expect($what,$title,$s=6){ $c=[Diagnostics.Stopwatch]::StartNew(); while($c.Elapsed.TotalSeconds -lt $s){ if((Name 'CapaTitulo') -like $title){ "BIEN  $what"; return }; Start-Sleep -m 60 }; $script:bad++; Shot "mal_$bad"; "MAL   ${what}: '$(Name 'CapaTitulo')', esperaba '$title'" }
function Check($what,$ok){ if($ok){"BIEN  $what"}else{$script:bad++;"MAL   $what"} }
function Close-It { if(!$p.HasExited){ [void]$p.CloseMainWindow(); if(!$p.WaitForExit(4000)){$p.Kill()} } }
try {
Open 1 'bien' $good 0 0
Expect 'pregunta si falta' 'Falta ViGEmBus'; Shot 'v1_pregunta'
Check 'no se puede conectar por detras' (-not (Find 'Conectar') -or -not (Find 'Conectar').Current.IsEnabled)
Press 'CapaNo'; Expect 'decir que no: avisa' 'No se puede usar sin ViGEmBus'; Shot 'v2_sin_permiso'
Press 'CapaSi'; Expect 'cambiar de idea: descarga' 'Descargando*'; Shot 'v3_descarga'; Expect 'instala' 'Instalando*'; Expect 'termina y deja usar el programa' '' 8
Check 'opciones activas' (Find 'ModoMando').Current.IsEnabled; Close-It
Open 1 'bien' ('0'*64) 0 0; Expect 'pregunta' 'Falta*'; Press 'CapaSi'; Expect 'archivo no oficial: no se abre' 'ViGEmBus no se instal*'; Check 'no lo ejecuto' ((Get-Content $env:PRUEBA_ESTADO) -eq '1'); Check 'dice por que' ((Name 'CapaTexto') -like '*no coincide con el oficial*'); Close-It
Open 1 'nada' $good 0 0; Expect 'pregunta' 'Falta*'; Press 'CapaSi'; Expect 'sin descarga' 'ViGEmBus no se instal*'; Shot 'v4_fallo'; Close-It
Open 1 'lento' $good 0 0; Expect 'pregunta' 'Falta*'; Press 'CapaSi'; Expect 'descarga lenta' 'Descargando*'; Start-Sleep -m 1200; Press 'CapaNo'; Expect 'cancelar la descarga' 'No se puede usar*'; Press 'CapaNo'; Check 'cerrar el programa' $p.WaitForExit(4000)
Open 1 'bien' $good 1 3010; Expect 'pregunta' 'Falta*'; Press 'CapaSi'; Expect 'pide reiniciar' 'Reinicia la PC' 15; Close-It
Open 1 'bien' $good 1 1603; Expect 'pregunta' 'Falta*'; Press 'CapaSi'; Expect 'el instalador falla' 'ViGEmBus no se instal*'; Check 'codigo a la vista' ((Name 'CapaTexto') -like '*1603*'); Close-It
Open 2 'bien' $good 0 0; Expect 'instalado pero no responde' 'ViGEmBus no responde'; Close-It
Open 0 'bien' $good 0 0; Start-Sleep 1; Check 'si ya esta, no pregunta' ((Name 'CapaTitulo') -eq '' -and (Find 'ModoMando').Current.IsEnabled); Close-It
Check 'no quedan descargas' (@(Get-ChildItem $env:TEMP -Directory -Filter 'wup_????????????????????????????????').Count -eq 0)
} finally { Close-It }
"FALLOS: $bad"

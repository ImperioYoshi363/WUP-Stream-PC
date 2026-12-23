# pc_idioma.ps1: WUP Stream PC's language: asked the first time only, kept, and changed with the button at the top.
param([string]$exe,[string]$out)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,System.Drawing
Add-Type 'using System;using System.Runtime.InteropServices;public static class U{[DllImport("user32.dll")]public static extern bool PrintWindow(IntPtr h,IntPtr d,uint f);[DllImport("user32.dll")]public static extern bool GetWindowRect(IntPtr h,out R r);public struct R{public int l,t,r,b;}[DllImport("user32.dll")]public static extern bool SetProcessDPIAware();}'
[void][U]::SetProcessDPIAware()
$A=[System.Windows.Automation.AutomationElement]; $script:bad=0; $env:WUPSTREAM_PC_SOLO='127.0.0.8'
$ini="$(Split-Path $exe)\WUP Stream PC.ini"
function Open { $script:p=Start-Process $exe -PassThru; for($i=0;$i -lt 60 -and [int64]$p.MainWindowHandle -eq 0;$i++){Start-Sleep -m 100;$p.Refresh()}; Start-Sleep -m 1500 }
function Find($id){ $A::FromHandle($p.MainWindowHandle).FindFirst('Descendants',(New-Object System.Windows.Automation.PropertyCondition($A::AutomationIdProperty,$id))) }
function Name($id){ $e=Find $id; if($e -and !$e.Current.IsOffscreen){$e.Current.Name}else{''} }
function Press($id){ (Find $id).GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke(); Start-Sleep -m 500 }
function Pick($id){ (Find $id).GetCurrentPattern([System.Windows.Automation.SelectionItemPattern]::Pattern).Select(); Start-Sleep -m 200 }
function Shot($n){ $r=New-Object U+R; [void][U]::GetWindowRect($p.MainWindowHandle,[ref]$r); $b=New-Object Drawing.Bitmap ($r.r-$r.l),($r.b-$r.t); $g=[Drawing.Graphics]::FromImage($b); $d=$g.GetHdc(); [void][U]::PrintWindow($p.MainWindowHandle,$d,2); $g.ReleaseHdc($d); $b.Save("$out\$n.png") }
function Check($what,$ok){ if($ok){"BIEN  $what"}else{$script:bad++;"MAL   $what"} }
function Close-It { if($p -and !$p.HasExited){ [void]$p.CloseMainWindow(); if(!$p.WaitForExit(4000)){$p.Kill()} } }
$say=@('Conectar','Connect','Conectar','Connecter'); $solo=@('Solo mando','Controller only',('S'+[char]0xF3+' controle'),'Manette seule'); $code='es','en','pt','fr'
try {
Set-Content $ini "uso=mando`r`nmando=ps4`r`nbotones=xbox`r`nip=" -Encoding ascii          # (settings from before there were languages)
Open; Check 'la primera vez pregunta' ((Name 'Idioma0') -and (Name 'Idioma3')); Check 'nada se puede usar detras' (!(Find 'ModoMando') -or !(Find 'ModoMando').Current.IsEnabled); Shot 'i_pregunta'; Close-It
Open; Check 'cerrar sin elegir: vuelve a preguntar' ([bool](Name 'Idioma0'))
foreach($n in 0..3){ if($n){Press 'CambiarIdioma'}; Press "Idioma$n"; Start-Sleep -m 700
  Check "$($code[$n]): textos" ((Name 'Conectar') -ceq $say[$n] -and (Name 'ModoMando') -ceq $solo[$n] -and !(Name 'Idioma0')); Check "$($code[$n]): guardado" ((Get-Content $ini) -contains "idioma=$($code[$n])")
  if($n -eq 3){Pick 'MandoXbox'}; Shot "i_$($code[$n])" }
Check 'lo elegido antes sigue' ((Find 'ModoMando').GetCurrentPattern([System.Windows.Automation.SelectionItemPattern]::Pattern).Current.IsSelected); Close-It
Open; Check 'al reabrir no pregunta y sigue en frances' (!(Name 'Idioma0') -and (Name 'Conectar') -ceq 'Connecter')
Start-Sleep 5; Shot 'i_fr_no_detecta'
Press 'CambiarIdioma'; Press 'Idioma1'; Close-It
Open; Check 'cambiado a ingles, sigue en ingles' (!(Name 'Idioma0') -and (Name 'Conectar') -ceq 'Connect'); Start-Sleep 5; Shot 'i_en_no_detecta'
} finally { Close-It }
"FALLOS: $bad"

<#
.SYNOPSIS
  Send one shell command to a running Amni-Core (launched via qemu_chat.ps1)
  over the TCP serial line, paced char-by-char like real typing, then print the
  OS's reply.  This is how Claude types into the booted OS and reads it back.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\qsend.ps1 -Cmd "cat sc.txt"
#>
param([Parameter(Mandatory=$true)][string]$Cmd,[int]$Port=55590,[int]$WaitMs=2000)
$ErrorActionPreference='Continue'
try{ $c=New-Object System.Net.Sockets.TcpClient('127.0.0.1',$Port) }catch{ Write-Host "No Amni-Core serial on $Port -- run scripts\qemu_chat.ps1 first." -ForegroundColor Red; exit 1 }
$s=$c.GetStream(); $s.ReadTimeout=300
$buf=New-Object System.Text.StringBuilder
function Drain([int]$ms){ $end=(Get-Date).AddMilliseconds($ms); $t=New-Object byte[] 4096
  while((Get-Date) -lt $end){ try{ $n=$s.Read($t,0,$t.Length); if($n -gt 0){ [void]$buf.Append([System.Text.Encoding]::ASCII.GetString($t,0,$n)) } }catch{} } }
Drain 300; $pre=$buf.Length
foreach($ch in ($Cmd+"`r").ToCharArray()){ $b=[System.Text.Encoding]::ASCII.GetBytes([string]$ch); $s.Write($b,0,$b.Length); $s.Flush(); Start-Sleep -Milliseconds 45 }
Drain $WaitMs
$c.Close()
$resp=$buf.ToString().Substring([Math]::Min($pre,$buf.Length))
$resp=($resp -replace "`e\[[0-9;]*m","")
($resp -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Where-Object { $_.Trim() -ne '' }) | ForEach-Object { Write-Host $_ }
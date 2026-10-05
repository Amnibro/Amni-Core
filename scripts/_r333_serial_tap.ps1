$ErrorActionPreference = "Stop"
$out = "C:\Users\antho\Documents\ai\Amni-Core\build\vbox_serial_r333.txt"
$c = New-Object System.Net.Sockets.TcpClient
$c.ReceiveTimeout = 0
$c.Connect("127.0.0.1", 55660)
$s = $c.GetStream()
$fs = [IO.File]::Open($out, [IO.FileMode]::Create, [IO.FileAccess]::Write, [IO.FileShare]::Read)
$buf = New-Object byte[] 8192
try {
  while (($n = $s.Read($buf, 0, $buf.Length)) -gt 0) { $fs.Write($buf, 0, $n); $fs.Flush() }
} finally { $fs.Dispose(); $c.Close() }

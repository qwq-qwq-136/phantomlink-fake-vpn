. (Join-Path $PSScriptRoot "makeicon_lib.ps1")

# Build phantom.ico from the shared MakeLogo routine (see makeicon_lib.ps1).
# ASCII-only comments: Windows PowerShell 5.1 reads -File scripts using the
# system ANSI codepage, which mangles non-ASCII literals.

$sizes = @(16, 24, 32, 48, 64, 128, 256)
$pngs = @()
foreach ($sz in $sizes) {
  $b = MakeLogo $sz
  $ms = New-Object System.IO.MemoryStream
  $b.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
  $pngs += ,@($sz, $ms.ToArray())
  $ms.Dispose(); $b.Dispose()
}

# optional large preview png
$pv = MakeLogo 256
$pv.Save((Join-Path $PSScriptRoot "logo_preview.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$pv.Dispose()

$out = Join-Path $PSScriptRoot "phantom.ico"
$fs = [System.IO.File]::Create($out)
$bw = New-Object System.IO.BinaryWriter($fs)
$bw.Write([uint16]0)
$bw.Write([uint16]1)
$bw.Write([uint16]$pngs.Count)
$offset = 6 + 16 * $pngs.Count
foreach ($e in $pngs) {
  $sz = $e[0]; $data = $e[1]
  $b1 = if ($sz -ge 256) { 0 } else { [byte]$sz }
  $bw.Write([byte]$b1)
  $bw.Write([byte]$b1)
  $bw.Write([byte]0)
  $bw.Write([byte]0)
  $bw.Write([uint16]1)
  $bw.Write([uint16]32)
  $bw.Write([uint32]$data.Length)
  $bw.Write([uint32]$offset)
  $offset += $data.Length
}
foreach ($e in $pngs) { $bw.Write($e[1]) }
$bw.Flush(); $bw.Close(); $fs.Close()

Write-Output ("ICO=" + $out + " bytes=" + (Get-Item $out).Length + " entries=" + $pngs.Count)

Add-Type -AssemblyName System.Drawing

# Shared icon drawing routine. ASCII-only: Windows PowerShell 5.1 reads -File as
# the system ANSI codepage when there is no BOM, so non-ASCII comments can
# corrupt the script body and silently break the drawing calls.
#
# Each size is drawn natively instead of downscaling one master bitmap, so the
# white power glyph keeps a readable stroke width at 16/24 px.
# Glyph geometry matches the in-app topbar logo: arc start 40 deg, sweep 260 deg,
# vertical stem protruding above the arc.

function MakeLogo([int]$size) {
  $bmp = New-Object System.Drawing.Bitmap($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
  $g.Clear([System.Drawing.Color]::Transparent)

  [single]$s = [single]$size
  [single]$pad = [Math]::Max([single]1.0, $s * [single]0.055)
  [single]$d = $s - ([single]2 * $pad)

  # background circle: teal center -> blue edge
  $circle = New-Object System.Drawing.Drawing2D.GraphicsPath
  $circle.AddEllipse($pad, $pad, $d, $d)
  $pgb = New-Object System.Drawing.Drawing2D.PathGradientBrush($circle)
  $pgb.CenterColor = [System.Drawing.Color]::FromArgb(255, 0x19, 0xE3, 0xC6)
  $pgb.SurroundColors = @([System.Drawing.Color]::FromArgb(255, 0x2E, 0x9B, 0xFF))
  $pgb.CenterPoint = New-Object System.Drawing.PointF(($pad + $d * [single]0.38), ($pad + $d * [single]0.34))
  $g.FillPath($pgb, $circle)
  $pgb.Dispose(); $circle.Dispose()

  # soft outer ring, skipped at tiny sizes where it only adds grey haze
  if ($size -ge 48) {
    $ring = New-Object System.Drawing.Drawing2D.GraphicsPath
    [single]$rp = $pad + [single]0.5
    [single]$rd = $d - [single]1.0
    $ring.AddEllipse($rp, $rp, $rd, $rd)
    $ringPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(70, 255, 255, 255), [Math]::Max([single]1.0, $s * [single]0.012))
    $g.DrawPath($ringPen, $ring)
    $ringPen.Dispose(); $ring.Dispose()
  }

  # white power glyph
  [single]$lw = [Math]::Max([single]1.6, $s * [single]0.100)
  $pen2 = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(255, 255, 255, 255), $lw)
  $pen2.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
  $pen2.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
  [single]$ad = $d * [single]0.40
  [single]$ax = ($s - $ad) / [single]2
  [single]$ay = (($s - $ad) / [single]2) + ($s * [single]0.050)
  [single]$cx = $s / [single]2
  $g.DrawArc($pen2, $ax, $ay, $ad, $ad, [single]40.0, [single]260.0)
  $g.DrawLine($pen2, $cx, ($ay - $ad * [single]0.22), $cx, ($ay + $ad * [single]0.42))
  $pen2.Dispose()

  $g.Dispose()
  return $bmp
}

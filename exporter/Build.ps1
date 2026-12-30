param([string]$ExporterPath)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ($ExporterPath) {
    $inputExe = (Resolve-Path -LiteralPath $ExporterPath).Path
} else {
    $inputExe = Join-Path $root 'Balatro64_v0.4.2.exe'
    if (-not (Test-Path -LiteralPath $inputExe)) { $inputExe = Join-Path $root 'Balatro64_v0.4.1_Exporter_Rev2.exe' }
}
$payloadPath = Join-Path ([IO.Path]::GetTempPath()) ('balatro64-payload-' + [Guid]::NewGuid().ToString('N') + '.bin')
$compiler = Join-Path $env:SystemRoot 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $compiler)) { throw '.NET Framework 4.8 64-bit C# compiler not found.' }
if (-not (Test-Path -LiteralPath $inputExe)) { throw 'Keep the supplied exporter next to the Source directory.' }
$stream = [IO.File]::OpenRead($inputExe)
try {
    $offset = 4148
    $length = 62603296
    if ($stream.Length -lt ($offset + $length)) { throw 'Unexpected exporter length.' }
    [void]$stream.Seek($offset, [IO.SeekOrigin]::Begin)
    $payload = New-Object byte[] $length
    $read = 0
    while ($read -lt $length) {
        $n = $stream.Read($payload, $read, $length - $read)
        if ($n -eq 0) { throw 'Truncated payload.' }
        $read += $n
    }
} finally { $stream.Dispose() }
$sha = [Security.Cryptography.SHA256]::Create()
try { $digest = [BitConverter]::ToString($sha.ComputeHash($payload)).Replace('-', '') } finally { $sha.Dispose() }
if ($digest -ne 'BE75FC8F1F34B2C05F42C8EA9EC25967503A43E76DA52F23E68C5AD485AF0087') { throw 'Encrypted payload does not match this release.' }
try {
    [IO.File]::WriteAllBytes($payloadPath, $payload)
    $out = Join-Path $root 'Balatro64_rebuilt.exe'
    $app = Join-Path $PSScriptRoot 'App.cs'
    & $compiler /nologo /target:winexe /optimize+ /platform:x64 "/out:$out" "/resource:$payloadPath,Game" "/reference:System.Windows.Forms.dll,System.Drawing.dll,System.IO.Compression.dll" $app
    if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
    Write-Host "Rebuilt exporter: $out"
} finally {
    if (Test-Path -LiteralPath $payloadPath) { Remove-Item -LiteralPath $payloadPath -Force }
}

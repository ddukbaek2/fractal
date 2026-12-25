# installs fractal on Windows: irm https://raw.githubusercontent.com/ddukbaek2/fractal/dev/install.ps1 | iex
# into %USERPROFILE%\.fractal, or $env:FRACTAL_HOME. $env:FRACTAL_VERSION='0.0.44' takes that version instead of the newest. to remove it, delete the folder
& {
  $ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
  $home_ = if ($env:FRACTAL_HOME) { $env:FRACTAL_HOME } else { Join-Path $env:USERPROFILE '.fractal' }
  $machine = [Environment]::GetEnvironmentVariable('PROCESSOR_ARCHITECTURE', 'Machine')
  $file = if ($machine -eq 'ARM64') { 'fractal-windows-arm64.zip' } else { 'fractal-windows-x64.zip' }
  $base = 'https://github.com/ddukbaek2/fractal/releases'
  $from = if ($env:FRACTAL_FROM) { $env:FRACTAL_FROM } elseif ($env:FRACTAL_VERSION) { "$base/download/$env:FRACTAL_VERSION" } else { "$base/latest/download" }
  $work = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid())
  New-Item -ItemType Directory $work | Out-Null
  try {
    Write-Host "downloading $file"
    Invoke-WebRequest -UseBasicParsing "$from/$file" -OutFile "$work\$file"
    Invoke-WebRequest -UseBasicParsing "$from/$file.sha256" -OutFile "$work\$file.sha256"
    $want = ((Get-Content "$work\$file.sha256" -Raw) -split '\s+')[0]
    if ((Get-FileHash "$work\$file" -Algorithm SHA256).Hash -ne $want) { throw 'fractal: the download is damaged, nothing was changed' }
    Expand-Archive "$work\$file" $work
    if ((Test-Path $home_) -and -not (Test-Path "$home_\bin\fractal.exe")) { throw "fractal: $home_ is there and is not fractal. nothing was changed" }
    New-Item -ItemType Directory -Force $home_ | Out-Null
    Copy-Item "$work\fractal\*" $home_ -Recurse -Force
  } finally { Remove-Item $work -Recurse -Force }
  Write-Host "installed $home_\bin\fractal.exe"
  $path = [Environment]::GetEnvironmentVariable('Path', 'User')
  if (($path -split ';') -notcontains "$home_\bin") {
    [Environment]::SetEnvironmentVariable('Path', "$home_\bin;$path", 'User')
    Write-Host 'added to PATH: open a new terminal'
  }
  $env:Path = "$home_\bin;$env:Path"
}

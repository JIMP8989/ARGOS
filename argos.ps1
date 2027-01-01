#!/usr/bin/env pwsh
#Requires -Version 7.0
[CmdletBinding()]
param(
 [Parameter(Position=0)]
 [ValidateSet('setup','doctor','build','test','run','clean','dev','release','help')]
 [string]$Command='help',
 [Parameter(ValueFromRemainingArguments=$true)]
 [string[]]$ExtraArgs=@()
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$Root=(Resolve-Path $PSScriptRoot).Path
$Build=Join-Path $Root 'build'
$Dist=Join-Path $Root 'dist'
$Rust=Join-Path $Root 'rust/Cargo.toml'
$Dotnet=Join-Path $Root 'dotnet/Argos.Control/Argos.Control.csproj'
$Config='Release'

function Fail([string]$Message) { throw $Message }
function Step([string]$Message) { Write-Host "▶ $Message" -ForegroundColor Cyan }
function Ok([string]$Message) { Write-Host "[PASS] $Message" -ForegroundColor Green }
function Warn([string]$Message) { Write-Host "[WARN] $Message" -ForegroundColor Yellow }
function Invoke-Checked([string]$Exe,[string[]]$Arguments) {
 if (-not (Get-Command $Exe -ErrorAction SilentlyContinue)) { Fail "Required command not found: $Exe" }
 & $Exe @Arguments
 if ($LASTEXITCODE -ne 0) { Fail "$Exe failed with exit code $LASTEXITCODE" }
}
function Check([string]$Name,[string[]]$Arguments=@('--version')) {
 $command = Get-Command $Name -ErrorAction SilentlyContinue
 if (-not $command) { return [pscustomobject]@{Name=$Name;Found=$false;Version='NOT FOUND'} }
 try {
  $v = & $command.Source @Arguments 2>&1 | Select-Object -First 1
  if ([string]::IsNullOrWhiteSpace("$v")) { $v = $command.Source }
  return [pscustomobject]@{Name=$Name;Found=$true;Version="$v"}
 } catch {
  # Discovery is the prerequisite check; the actual build/test step validates
  # process exit codes. A version probe failure must not misreport an installed
  # executable as missing.
  return [pscustomobject]@{Name=$Name;Found=$true;Version=$command.Source}
 }
}
function Checks {
 $c=@((Check cmake),(Check ctest),(Check cargo),(Check rustc),(Check dotnet))
 if ($IsWindows) {
  $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
  $found=$false
  if (Test-Path $vswhere) { $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath; $found=[bool]$vs }
  $c += [pscustomobject]@{Name='MSVC';Found=$found;Version=$(if($found){$vs}else{'NOT FOUND'})}
 } else { $c += Check cc; $c += Check c++ }
 return $c
}
function Assert-Tools {
 $c=Checks
 $c | Format-Table -AutoSize | Out-Host
 $missing=@($c | Where-Object {-not $_.Found})
 if ($missing.Count) { Fail "Missing prerequisites: $($missing.Name -join ', ')" }
}
function Native-Library {
 if (-not (Test-Path $Build)) { return $null }
 $n=if($IsWindows){'argos_engine.dll'}elseif($IsMacOS){'libargos_engine.dylib'}else{'libargos_engine.so'}
 $f=Get-ChildItem $Build -Filter $n -File -Recurse | Select-Object -First 1
 if($f){return $f.FullName}
 return $null
}
function Set-NativePath([string]$Library) {
 $d=Split-Path $Library -Parent
 $env:PATH="$d$([IO.Path]::PathSeparator)$env:PATH"
 if($IsLinux){$env:LD_LIBRARY_PATH="$d$([IO.Path]::PathSeparator)$env:LD_LIBRARY_PATH"}
 if($IsMacOS){$env:DYLD_LIBRARY_PATH="$d$([IO.Path]::PathSeparator)$env:DYLD_LIBRARY_PATH"}
}
function Invoke-Setup {
 Step 'Checking required toolchains'; Assert-Tools
 foreach($p in @('build','dist','logs','tests/fixtures')){
  $d=Join-Path $Root $p
  if(-not(Test-Path $d)){New-Item -ItemType Directory -Path $d -Force | Out-Null}
 }
 Ok 'Local directories prepared. No drivers or system packages were installed.'
 if($IsLinux){Ok 'Linux AF_PACKET/TPACKET_V3 capture source is implemented; live capture requires CAP_NET_RAW.'}elseif($IsWindows){Warn 'Windows capture requires an opt-in NDISAPI build and a separately installed WinpkFilter driver.'}else{Warn 'macOS capture is not implemented.'}
}
function Invoke-Doctor {
 Step "OS: $([Runtime.InteropServices.RuntimeInformation]::OSDescription)"
 Step "Architecture: $([Runtime.InteropServices.RuntimeInformation]::OSArchitecture)"
 Step "PowerShell: $($PSVersionTable.PSVersion)"
 $c=Checks; $c | Format-Table -AutoSize | Out-Host
 foreach($p in @('CMakeLists.txt','include/argos/argos_abi.h','src/core/argos_engine.cpp','src/core/argos_capture_stub.c','src/capture/argos_capture_linux.c','src/capture/argos_capture_windows.c','tests/native/test_engine.cpp','rust/Cargo.toml','dotnet/Argos.Control/Argos.Control.csproj')){
  if(Test-Path (Join-Path $Root $p)){Ok $p}else{Warn "Missing: $p"}
 }
 $lib=Native-Library
 if($lib){Ok "Native library: $lib"}else{Warn 'Native library not built'}
 if($IsLinux){Ok 'Linux AF_PACKET/TPACKET_V3 backend is compiled when building on Linux.'}elseif($IsWindows){Warn 'Windows backend is opt-in: configure ARGOS_WITH_NDISAPI and provide the NDISAPI headers and .lib library.'}else{Warn 'macOS uses the unsupported capture adapter.'}
 if(@($c|Where-Object{-not $_.Found}).Count){Warn 'Environment is not ready for a complete build.'}
}
function Invoke-Build {
 Step 'Validating prerequisites and repository layout'; Assert-Tools
 if(-not(Test-Path $Rust)){Fail "Missing Rust manifest: $Rust"}
 if(-not(Test-Path $Dotnet)){Fail "Missing .NET project: $Dotnet"}
 Step 'Building native C/C++ shared library and tests'
 $cmakeArgs=@('-S',$Root,'-B',$Build,'-DARGOS_BUILD_TESTS=ON')
 if($IsWindows -and $env:ARGOS_WITH_NDISAPI -eq '1'){
  if(-not $env:ARGOS_NDISAPI_INCLUDE_DIR -or -not $env:ARGOS_NDISAPI_LIBRARY){Fail 'Set ARGOS_NDISAPI_INCLUDE_DIR and ARGOS_NDISAPI_LIBRARY when ARGOS_WITH_NDISAPI=1.'}
  $cmakeArgs += '-DARGOS_WITH_NDISAPI=ON'
  $cmakeArgs += "-DARGOS_NDISAPI_INCLUDE_DIR=$env:ARGOS_NDISAPI_INCLUDE_DIR"
  $cmakeArgs += "-DARGOS_NDISAPI_LIBRARY=$env:ARGOS_NDISAPI_LIBRARY"
 }
 Invoke-Checked cmake $cmakeArgs
 Invoke-Checked cmake @('--build',$Build,'--config',$Config,'--parallel')
 Step 'Building Rust protocol library'
 Invoke-Checked cargo @('build','--manifest-path',$Rust,'--release','--locked')
 Step 'Building .NET control plane'
 Invoke-Checked dotnet @('build',$Dotnet,'--configuration',$Config,'--nologo')
 $lib=Native-Library
 if(-not $lib){Fail 'Build did not produce the expected native shared library.'}
 Ok "Native library: $lib"
}
function Invoke-Test {
 Invoke-Build
 Step 'C/C++ native tests'
 Invoke-Checked ctest @('--test-dir',$Build,'-C',$Config,'--output-on-failure','--no-tests=error')
 Step 'Rust unit tests'
 Invoke-Checked cargo @('test','--manifest-path',$Rust,'--locked')
 Step '.NET to native ABI integration smoke test'
 $lib=Native-Library; Set-NativePath $lib
 Invoke-Checked dotnet @('run','--project',$Dotnet,'--configuration',$Config,'--no-build','--','self-test')
 Ok 'All implemented test suites passed.'
}
function Invoke-Run {
 if($ExtraArgs.Count -lt 1){Fail 'Specify a control-plane command: self-test, doctor, interfaces, or capture.'}
 $allowed=@('self-test','doctor','interfaces','capture','help','--help')
 if($ExtraArgs[0] -notin $allowed){Fail "Unsupported control-plane command: $($ExtraArgs[0])"}
 $lib=Native-Library
 if(-not $lib){Invoke-Build; $lib=Native-Library}
 Set-NativePath $lib
 Invoke-Checked dotnet (@('run','--project',$Dotnet,'--configuration',$Config,'--no-build','--') + $ExtraArgs)
}
function Invoke-Clean {
 foreach($p in @('build','dist','rust/target','dotnet/Argos.Control/bin','dotnet/Argos.Control/obj')){
  $d=Join-Path $Root $p
  if(Test-Path $d){Remove-Item -LiteralPath $d -Recurse -Force;Ok "Removed $p"}
 }
}
function Invoke-Dev {
 Invoke-Build
 if($ExtraArgs.Count -eq 0){$script:ExtraArgs=@('self-test')}
 Invoke-Run
}
function Invoke-Release {
 Invoke-Test
 $rid=if($IsWindows){'win-x64'}elseif($IsMacOS){'osx-x64'}else{'linux-x64'}
 $out=Join-Path $Dist $rid
 New-Item -ItemType Directory -Path $out -Force | Out-Null
 Invoke-Checked dotnet @('publish',$Dotnet,'--configuration',$Config,'--runtime',$rid,'--self-contained','true','-p:PublishSingleFile=true','-p:PublishTrimmed=false','-o',$out,'--nologo')
 $lib=Native-Library
 if(-not $lib){Fail 'Cannot stage release: native library is missing.'}
 Copy-Item -LiteralPath $lib -Destination $out -Force
 Ok "Release candidate staged: $out"
 Warn 'Unsigned candidate only; validate on target hardware and OS before distribution.'
}
function Help {
 @'
ARGOS v2 PowerShell orchestrator
  setup    Validate prerequisites and create local directories
  doctor   Diagnose toolchains, source layout and build artifacts
  build    Build C/C++, Rust and .NET using actual repository paths
  test     Build and run native, Rust and .NET/native integration tests
  run      Run control-plane command: self-test, doctor, interfaces, capture
  dev      Build and run (defaults to self-test)
  release  Test and stage .NET app plus native shared library
  clean    Remove generated build artifacts
  help     Show this help

Examples:
  .\argos.ps1 doctor
  .\argos.ps1 build
  .\argos.ps1 test
  .\argos.ps1 run -- self-test
  .\argos.ps1 run -- interfaces
  .\argos.ps1 run -- capture --interface eth0 --seconds 30

Live capture requires a supported platform backend and privileges. TCP reassembly and benchmarks are not implemented.
'@ | Write-Host
}
try {
 switch($Command){
  setup {Invoke-Setup}
  doctor {Invoke-Doctor}
  build {Invoke-Build}
  test {Invoke-Test}
  run {Invoke-Run}
  dev {Invoke-Dev}
  release {Invoke-Release}
  clean {Invoke-Clean}
  help {Help}
 }
} catch {
 Write-Host "[FAIL] $Command : $($_.Exception.Message)" -ForegroundColor Red
 exit 1
}

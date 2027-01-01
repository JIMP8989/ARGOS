# ARGOS local verification runner (Windows PowerShell 7+); logs every command.
param([string]$RepositoryRoot=(Split-Path -Parent $PSScriptRoot),[string]$LogDirectory="")
$ErrorActionPreference="Continue";$PSNativeCommandUseErrorActionPreference=$false
$RepositoryRoot=(Resolve-Path $RepositoryRoot).Path
if(-not $LogDirectory){$LogDirectory=Join-Path $RepositoryRoot ("artifacts/verification/"+(Get-Date -Format "yyyyMMdd-HHmmss"))}
New-Item -ItemType Directory -Force $LogDirectory|Out-Null
$script:Results=[System.Collections.Generic.List[object]]::new()
function Step([string]$Name,[scriptblock]$Action){
 $log=Join-Path $LogDirectory (($Name -replace '[^A-Za-z0-9_.-]','_')+".log");$start=[DateTimeOffset]::UtcNow;$lines=[System.Collections.Generic.List[string]]::new();$rc=0;$state="PASS"
 Write-Host "=== STEP START: $Name ==="
 try{& $Action 2>&1|ForEach-Object{$s="$_";$lines.Add($s);Write-Host $s};if($null -ne $LASTEXITCODE -and $LASTEXITCODE -ne 0){$rc=[int]$LASTEXITCODE;$state="FAIL"}}
 catch{$rc=1;$state="FAIL";$lines.Add($_.Exception.ToString());Write-Host $_.Exception.ToString()}
 $end=[DateTimeOffset]::UtcNow;$lines|Set-Content -LiteralPath $log -Encoding utf8
 $rec=[pscustomobject]@{step=$Name;status=$state;exit_code=$rc;started_utc=$start.ToString("o");finished_utc=$end.ToString("o");log=$log;last_line=$(if($lines.Count){$lines[$lines.Count-1]}else{""})}
 $script:Results.Add($rec);$rec|ConvertTo-Json -Compress|Write-Host;Write-Host "=== STEP END: $Name [$state; exit=$rc] ==="
}
function Blocked([string]$Name,[string]$Reason){
 $now=[DateTimeOffset]::UtcNow;$log=Join-Path $LogDirectory (($Name -replace '[^A-Za-z0-9_.-]','_')+".log");$Reason|Set-Content -LiteralPath $log -Encoding utf8
 $rec=[pscustomobject]@{step=$Name;status="BLOCKED";exit_code=125;started_utc=$now.ToString("o");finished_utc=$now.ToString("o");log=$log;last_line=$Reason};$script:Results.Add($rec);$rec|ConvertTo-Json -Compress|Write-Host
}
function ToolStep([string]$Name,[string]$Tool,[string[]]$Arguments,[string]$Dir=$RepositoryRoot){
 if(-not(Get-Command $Tool -ErrorAction SilentlyContinue)){Blocked $Name "BLOCKED: executable missing: $Tool";return}
 Step $Name {Push-Location $Dir;try{& $Tool @Arguments;if($LASTEXITCODE -ne 0){throw "$Tool exit=$LASTEXITCODE"}}finally{Pop-Location}}
}
Write-Host "ARGOS_LOCAL_VERIFY_BEGIN root=$RepositoryRoot log_dir=$LogDirectory";Write-Host "OS=$([System.Runtime.InteropServices.RuntimeInformation]::OSDescription)"
foreach($t in @("cmake","ctest","cargo","dotnet","node","npm","git")){if(Get-Command $t -ErrorAction SilentlyContinue){Write-Host "TOOL $t=$(& $t --version 2>&1|Select-Object -First 1)"}else{Write-Host "TOOL $t=NOT_FOUND"}}
if(Get-Command cmake -ErrorAction SilentlyContinue){Step "native_configure_and_build" {Push-Location $RepositoryRoot;try{& cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DARGOS_BUILD_TESTS=ON;if($LASTEXITCODE -ne 0){throw "configure exit=$LASTEXITCODE"};& cmake --build build --config Release --parallel;if($LASTEXITCODE -ne 0){throw "build exit=$LASTEXITCODE"}}finally{Pop-Location}}}else{Blocked "native_configure_and_build" "BLOCKED: executable missing: cmake"}
if($script:Results[$script:Results.Count-1].status -eq "PASS"){ToolStep "native_ctest" "ctest" @("--test-dir","build","--output-on-failure")}else{Blocked "native_ctest" "BLOCKED: native configure/build did not pass; refusing to test a stale build directory."}
ToolStep "rust_cargo_test" "cargo" @("test","--manifest-path","rust/Cargo.toml")
ToolStep "dotnet_build" "dotnet" @("build","dotnet/Argos.Control/Argos.Control.csproj","--configuration","Release")
$test=Join-Path $RepositoryRoot "dotnet/Argos.Control.Tests/Argos.Control.Tests.csproj";if(Test-Path $test){ToolStep "dotnet_contract_tests" "dotnet" @("run","--project",$test,"--configuration","Release")}
$studio=Join-Path $RepositoryRoot "argos-studio";if(Test-Path $studio){if(Test-Path (Join-Path $studio "package-lock.json")){ToolStep "studio_dependency_install" "npm" @("ci","--no-audit","--no-fund") $studio}else{ToolStep "studio_dependency_install" "npm" @("install","--no-audit","--no-fund") $studio};if($script:Results[$script:Results.Count-1].status -eq "PASS"){ToolStep "studio_production_build" "npm" @("run","build") $studio}else{Blocked "studio_production_build" "BLOCKED: dependency installation failed; refusing to build with stale node_modules."}}
$summary=Join-Path $LogDirectory "summary.json";$script:Results|ConvertTo-Json -Depth 5|Set-Content $summary -Encoding utf8
Write-Host "ARGOS_LOCAL_VERIFY_SUMMARY=$summary";$script:Results|ForEach-Object{Write-Host ("RESULT {0} {1} exit={2}" -f $_.step,$_.status,$_.exit_code)}
if(@($script:Results|Where-Object{$_.status -ne "PASS"}).Count){exit 1};exit 0

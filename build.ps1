param(
    [string]$Toolchain = 'F:/other_software/MounRiver/MounRiver_Studio3/resources/app/resources/win32/components/WCH/Toolchain/RISC-V Embedded GCC/bin',
    [int]$LogEnabled = 1,
    [int]$TimeScale = 1,
    [int]$FactoryTest = 0,
    [int]$DebugMode = 0
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$proj = Join-Path $root 'prj/CH32V003F4U'
Set-Location $proj

$gcc = Join-Path $Toolchain 'riscv-none-embed-gcc.exe'
$objcopy = Join-Path $Toolchain 'riscv-none-embed-objcopy.exe'
$size = Join-Path $Toolchain 'riscv-none-embed-size.exe'
foreach ($tool in @($gcc, $objcopy, $size)) {
    if (-not (Test-Path $tool)) {
        throw "Toolchain not found: $tool"
    }
}

$arch = @('-march=rv32ecxw', '-mabi=ilp32e', '-msmall-data-limit=0', '-msave-restore')
$cflags = $arch + @(
    '-Os', '-g', '-fmessage-length=0', '-fsigned-char',
    '-ffunction-sections', '-fdata-sections', '-fno-common',
    '-Wunused', '-Wuninitialized', '-std=gnu99',
    "-DLOG_EN=$LogEnabled",
    "-DTIME_SCALE=$TimeScale",
    "-DFACTORY_TEST=$FactoryTest",
    "-DDEBUG_MODE=$DebugMode",
    '-IUser', '-IPeripheral/inc', '-ICore', '-IDebug'
)
$ldflags = $arch + @(
    '-Os', '-T', 'Ld/Link.ld', '-nostartfiles',
    '-Xlinker', '--gc-sections',
    '--specs=nano.specs', '--specs=nosys.specs'
)

$buildDir = 'obj'
$target = Join-Path $buildDir 'CH32V003F4U'
$sources = @()
foreach ($dir in @('User', 'Core', 'Debug', 'Peripheral/src')) {
    $sources += Get-ChildItem $dir -Filter *.c -File
}
$sources += Get-Item 'Startup/startup_ch32v00x.S'

New-Item -ItemType Directory -Force $buildDir | Out-Null

$objects = @()
foreach ($src in $sources) {
    $rel = $src.FullName.Substring($proj.Length + 1)
    $obj = Join-Path $buildDir ($rel -replace '\\', '/' -replace '\.(c|S)$', '.o')
    $objDir = Split-Path -Parent $obj
    New-Item -ItemType Directory -Force $objDir | Out-Null

    Write-Host "CC  $rel"
    & $gcc @cflags '-MMD' '-MP' '-MF' ($obj -replace '\.o$', '.d') '-MT' $obj '-c' $src.FullName '-o' $obj
    if ($LASTEXITCODE -ne 0) { throw "Compile failed: $rel" }
    $objects += $obj
}

Write-Host "LD  $target.elf"
& $gcc @ldflags '-Wl,-Map,obj/CH32V003F4U.map' '-o' "$target.elf" @objects
if ($LASTEXITCODE -ne 0) { throw 'Link failed' }

& $objcopy '-O' 'ihex' "$target.elf" "$target.hex"
if ($LASTEXITCODE -ne 0) { throw 'objcopy failed' }

& $size '--format=berkeley' "$target.elf"
if ($LASTEXITCODE -ne 0) { throw 'size failed' }

Write-Host "OK  $target.hex"

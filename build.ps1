param(
    [ValidateSet('Host','Arm','All')][string]$Target = 'Host',
    [string]$CubeIDE = $env:STM32CUBEIDE_HOME,
    [string]$CubeF4 = $env:CUBE_F4,
    [string]$HostBin = $env:MINGW_BIN,
    [switch]$GenerateIDE
)
$ErrorActionPreference = 'Stop'
$oldPath = $env:Path
Push-Location $PSScriptRoot
function Invoke-BuildStep([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
try {
    if (!$CubeIDE) {
        $exe = Get-ChildItem "$env:SystemDrive\ST\*\STM32CubeIDE\stm32cubeidec.exe" -ErrorAction SilentlyContinue |
               Sort-Object LastWriteTime -Descending | Select-Object -First 1
        if ($exe) { $CubeIDE = $exe.DirectoryName }
    }
    $bins = @()
    if ($CubeIDE) {
        $bins += Get-ChildItem "$CubeIDE\plugins\*externaltools*\tools\bin" -Directory |
                 Where-Object FullName -Match 'externaltools\.(cmake|ninja|gnu-tools-for-stm32)' |
                 ForEach-Object FullName
    }
    if (!$HostBin -and (Test-Path "$env:SystemDrive\msys64\ucrt64\bin\gcc.exe")) {
        $HostBin = "$env:SystemDrive\msys64\ucrt64\bin"
    }
    if ($HostBin) { $bins += $HostBin }
    $env:Path = ($bins + $oldPath) -join ';'
    if ($Target -ne 'Arm') {
        Invoke-BuildStep cmake @('-S','.','-B','build/host','-G','Ninja','-DCMAKE_BUILD_TYPE=Debug')
        Invoke-BuildStep cmake @('--build','build/host','--config','Debug')
        Invoke-BuildStep ctest @('--test-dir','build/host','-C','Debug','--output-on-failure')
    }
    if ($Target -ne 'Host' -or $GenerateIDE) {
        foreach ($kind in @('Debug','Release')) {
            $dir = "build/arm-$kind"
            $params = @('-S','.','-B',$dir,'-G','Ninja',"-DCMAKE_BUILD_TYPE=$kind")
            if (!(Test-Path "$dir/CMakeCache.txt")) { $params += @('--toolchain','Firmware/arm-gcc.cmake') }
            if ($CubeF4) { $params += "-DCUBE_F4=$CubeF4" }
            Invoke-BuildStep cmake $params
            Invoke-BuildStep cmake @('--build',$dir,'--config',$kind)
            $symbols = & arm-none-eabi-nm "$dir/ThirtySix.elf"
            if ($LASTEXITCODE -or !($symbols -match ' T HAL_RNG_GenerateRandomNumber$') -or
                !($symbols -match ' T board_word$') -or ($symbols -match ' (host_word|mock_pwm|rand|srand|malloc)$')) {
                throw "Unexpected firmware symbols in $dir"
            }
            Invoke-BuildStep arm-none-eabi-objcopy @('-I','ihex','-O','binary',"$dir/ThirtySix.hex","$dir/verify.bin")
            if ((Get-FileHash "$dir/verify.bin").Hash -ne (Get-FileHash "$dir/ThirtySix.bin").Hash) {
                throw "HEX and BIN differ in $dir"
            }
            $image = [IO.File]::ReadAllBytes((Resolve-Path "$dir/ThirtySix.bin").Path)
            $sp = [BitConverter]::ToUInt32($image, 0)
            $pc = [BitConverter]::ToUInt32($image, 4)
            if ($sp -ne 0x20030000 -or !($pc -band 1) -or $pc -lt 0x08000001 -or $pc -ge 0x08000000 + $image.Length) {
                throw "Unexpected vector table in $dir"
            }
            Write-Host "$kind verified, $($image.Length) bytes"
        }
        if ($GenerateIDE) { Invoke-BuildStep python @('Firmware/cubeide.py') }
    }
} finally {
    $env:Path = $oldPath
    Pop-Location
}

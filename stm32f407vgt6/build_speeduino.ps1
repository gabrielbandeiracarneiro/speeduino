# build_speeduino.ps1 - Compilacao de verificacao do port Speeduino (Fase 1).
# Uso: .\build_speeduino.ps1 [arquivo1.cpp arquivo2.cpp ...]
#      (sem argumentos = lote padrao da fundacao)
param([string[]]$Files = @())

$ErrorActionPreference = 'Continue'
$TC = "C:\ST\STM32CubeIDE_2.0.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740\tools\bin"
$env:Path = "$TC;$env:Path"

$ROOT = $PSScriptRoot
# Saida FORA da pasta do projeto: o build gerenciado do CubeIDE nao deve
# pescar objetos/.cpp intermediarios (ex.: main_eval.cpp, que tem main()).
$BUILD = Join-Path (Split-Path $ROOT -Parent) "out_speeduino"
New-Item -ItemType Directory -Force -Path $BUILD | Out-Null

$DEFINES = @("-DSTM32F407xx","-DARDUINO_ARCH_STM32","-DUSE_HAL_DRIVER")
$ARCH    = @("-mcpu=cortex-m4","-mthumb","-mfpu=fpv4-sp-d16","-mfloat-abi=hard")
$STD     = @("-std=gnu++17")
$OPT     = @("-O2","-Wall","-Wextra","-ffunction-sections","-fdata-sections")
$INC     = @("-ISpeeduino","-ISpeeduino/compat","-IBoard","-ICore/Inc",
             "-IDrivers/STM32F4xx_HAL_Driver/Inc",
             "-IDrivers/CMSIS/Device/ST/STM32F4xx/Include","-IDrivers/CMSIS/Include",
             "-IUSB_DEVICE/App",
             "-IUSB_DEVICE/Target",
             "-IMiddlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc",
             "-IMiddlewares/ST/STM32_USB_Device_Library/Core/Inc")

if ($Files.Count -eq 0) {
  $Files = @(
    # Fundacao / logicra pura
    "Speeduino/compat/stm32_core.cpp",
    "Speeduino/compat/SerialUSBCDC.cpp",
    "Speeduino/board_f407_speeduino.cpp",
    "Speeduino/globals.cpp",
    "Speeduino/maths.cpp",
    "Speeduino/utilities.cpp",
    "Speeduino/crankMaths.cpp",
    "Speeduino/table2d.cpp",
    "Speeduino/table3d.cpp",
    "Speeduino/table3d_axis_io.cpp",
    "Speeduino/table3d_interpolate.cpp",
    "Speeduino/page_crc.cpp",
    "Speeduino/secondaryTables.cpp",
    "Speeduino/schedule_calcs.cpp",
    "Speeduino/scheduler.cpp",
    "Speeduino/scheduledIO.cpp",
    "Speeduino/timers.cpp",
    "Speeduino/acc_mc33810.cpp",
    "Speeduino/src/PID_v1/PID_v1.cpp",
    # Motor (Fase 1)
    "Speeduino/decoders.cpp",
    "Speeduino/idle.cpp",
    "Speeduino/auxiliaries.cpp",
    "Speeduino/corrections.cpp",
    "Speeduino/sensors.cpp",
    "Speeduino/engineProtection.cpp",
    "Speeduino/speeduino.cpp",
    "Speeduino/init.cpp",
    # Storage real: W25Q16 em SPI1 (lib SPIAsEEPROM) + storage.cpp
    "Speeduino/storage.cpp",
    "Speeduino/pages.cpp",
    "Speeduino/updates.cpp",
    "Speeduino/logger.cpp",
    # Fase 2a: comms TunerStudio (UART primaria)
    "Speeduino/comms.cpp",
    "Speeduino/comms_legacy.cpp",
    "Speeduino/comms_secondary.cpp",
    "Speeduino/TS_CommandButtonHandler.cpp",
    "Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.cpp",
    "Speeduino/src/SPIAsEEPROM/winbondflash.cpp",
    # CAN Haltech broadcast (TX-only)
    "Speeduino/compat/stm32_can.cpp",
    # Componentes de link (ja validados). FastCRCsw = implementacao por
    # software (FastCRChw e so para Teensy/KINETISK).
    "Speeduino/src/FastCRC/FastCRCsw.cpp",
    # Entry point C (speeduino_setup/loop) chamado pelo main.c do CubeIDE
    "Speeduino/port_entry.cpp",
    "Board/board_irq.cpp",
    "Board/board_watchdog.cpp",
    "Core/Src/system_stm32f4xx.c"
  )
}

$ok = 0; $fail = 0; $failed = @()
foreach ($f in $Files) {
  $path = Join-Path $ROOT $f
  if (-not (Test-Path $path)) { Write-Host "SKIP (nao achado): $f" -ForegroundColor DarkGray; continue }
  $obj = Join-Path $BUILD ([IO.Path]::GetFileNameWithoutExtension($f) + ".o")
  if ($path -match '\.c$') {
    $out = & arm-none-eabi-gcc -c -std=gnu11 @ARCH @OPT @DEFINES @INC $path -o $obj 2>&1
  } else {
    $out = & arm-none-eabi-g++ -c @STD @ARCH @OPT @DEFINES @INC $path -o $obj 2>&1
  }
  if ($LASTEXITCODE -eq 0) {
    $ok++; Write-Host "OK   $f" -ForegroundColor Green
  } else {
    $fail++; $failed += $f
    Write-Host "FAIL $f" -ForegroundColor Red
    $out | Select-Object -First 25 | ForEach-Object { Write-Host "     $_" }
  }
}
Write-Host ""
Write-Host "Resumo: $ok ok, $fail falha(s)."
if ($fail -gt 0) { Write-Host "Falharam: $($failed -join ', ')" -ForegroundColor Yellow }

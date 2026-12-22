# build_link_eval.ps1 - Link do firmware esqueleto + geracao de .bin/.hex.
# Saidas em ../out_speeduino (fora da pasta do projeto CubeIDE).
$ErrorActionPreference = 'Continue'
$TC = "C:\ST\STM32CubeIDE_2.0.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740\tools\bin"
$env:Path = "$TC;$env:Path"
$ROOT = $PSScriptRoot
$OUT  = Join-Path (Split-Path $ROOT -Parent) "out_speeduino"
Set-Location $ROOT
New-Item -ItemType Directory -Force -Path $OUT | Out-Null

# Pre-requisito: build_speeduino.ps1 ja compilou os .o em $OUT.
if (-not (Test-Path (Join-Path $OUT "globals.o"))) {
  Write-Output "Rode primeiro: .\build_speeduino.ps1"
  exit 1
}

# main minimo do esqueleto: chama setup()/loop() do Speeduino.
# (No projeto CubeIDE final, quem chama setup()/loop() e o Core/Src/main.c.)
@'
extern void setup(void);
extern void loop(void);
int main(void){ setup(); while(1){ loop(); } }
'@ | Set-Content -Encoding ascii (Join-Path $OUT "main_eval.cpp")

# Compila o main de avaliacao.
arm-none-eabi-g++ -c -std=gnu++17 -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 `
  -mfloat-abi=hard (Join-Path $OUT "main_eval.cpp") -o (Join-Path $OUT "main_eval.o") 2>&1 | Out-Null

# Monta o startup.
$startupLog = & arm-none-eabi-gcc -c -mcpu=cortex-m4 -mthumb `
  Core\Startup\startup_stm32f407vgtx.s -o (Join-Path $OUT "startup.o") 2>&1
if ($LASTEXITCODE -ne 0) {
  Write-Output "FALHA ao montar startup:"
  $startupLog | ForEach-Object { Write-Output $_ }
  exit 1
}

# Linka tudo.
$objs = Get-ChildItem (Join-Path $OUT "*.o") | ForEach-Object { $_.FullName }
$elf  = Join-Path $OUT "speeduino_f407.elf"
$log = & arm-none-eabi-g++ -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard `
  -T STM32F407VGTX_FLASH.ld $objs -o $elf `
  --specs=nano.specs --specs=nosys.specs `
  "-Wl,-Map=$(Join-Path $OUT 'speeduino_f407.map')" 2>&1

$undef = $log | Select-String -Pattern "undefined reference to" |
  ForEach-Object { if ($_ -match "undefined reference to `([^']+)'") { $matches[1] } } |
  Sort-Object -Unique

Write-Output "ExitCode link: $LASTEXITCODE"
Write-Output "Simbolos indefinidos (unicos): $($undef.Count)"
if ($undef.Count -gt 0) { $undef | Select-Object -First 40 }

if ($LASTEXITCODE -eq 0) {
  arm-none-eabi-size $elf
  arm-none-eabi-objcopy -O binary $elf (Join-Path $OUT "speeduino_f407.bin")
  arm-none-eabi-objcopy -O ihex   $elf (Join-Path $OUT "speeduino_f407.hex")
  Write-Output "Gerados: speeduino_f407.elf / .bin / .hex em $OUT"
} else {
  $log | Select-Object -First 25 | ForEach-Object { Write-Output $_ }
}

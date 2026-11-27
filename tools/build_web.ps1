# build_web.ps1 - Consola de TamaPoke: compilar, subir, instalador web y utilidades.
#
# Sin argumentos abre un MENU interactivo (o haz doble clic en TamaPoke.bat, en
# la raiz del repo). Con argumentos se comporta como script no interactivo,
# equivalente a tools/build_web.sh pero sin necesidad de esptool: en vez de
# fusionar los binarios copia las cuatro partes a web\firmware\ y deja que ESP
# Web Tools las flashee en sus offsets (ver web\manifest.json).
#
# Uso no interactivo:
#   powershell -ExecutionPolicy Bypass -File tools\build_web.ps1 -NoMenu
#     -SkipCompile   reutiliza el build\ existente en vez de recompilar
#     -Serve         al terminar, arranca el servidor en http://localhost:8000/web/
#     -Verbose       muestra la salida completa del compilador

[CmdletBinding()]
param(
    [switch]$SkipCompile,
    [switch]$Serve,
    [switch]$NoMenu
)

$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

$Fqbn = "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
# _local\ = lo que NO va a git (arduino-cli.exe, build\, copias...). Esta en .gitignore
$Local = Join-Path $Root "_local"
$Cli = Join-Path $Local "arduino-cli.exe"
if (-not (Test-Path $Cli)) { $Cli = Join-Path $Root "arduino-cli.exe" }   # sitio antiguo
$BuildDir = Join-Path $Local "build\esp32.esp32.esp32s3"
$FwDir = Join-Path $Root "web\firmware"
$CalibFile = Join-Path $Local "build\.build_web_lines"   # calibracion de la barra
$PortFile = Join-Path $Local "build\.port"               # ultimo puerto usado
$EspUrl = "https://espressif.github.io/arduino-esp32/package_esp32_index.json"
# Versiones FIJAS con las que compila el firmware (comprobado nov 2026). El core
# 4.0.0 rompe "GFX Library for Arduino" (PERIPH_SPI2_MODULE, gpio_num_t...):
# no subir sin probar antes. La opcion 11 instala exactamente estas.
$CoreVersion = "esp32:esp32@3.3.11"
$LibVersions = @("GFX Library for Arduino@1.6.9", "SensorLib@0.5.2", "XPowersLib@0.3.4")

if (-not (Test-Path $Cli)) { throw "No encuentro arduino-cli.exe en $Local ni en $Root" }

# =========================================================================
#  Barras de progreso
# =========================================================================
# Id 0 = progreso global. Id 1 = etapa actual, anidada.
function Set-Overall {
    param([int]$Stage, [int]$Total, [string]$Name)
    $pct = [int](($Stage - 1) / $Total * 100)
    Write-Progress -Id 0 -Activity "TamaPoke" `
        -Status ("Etapa {0}/{1}: {2}  ({3}%)" -f $Stage, $Total, $Name, $pct) `
        -PercentComplete $pct
}
function Set-Stage {
    param([string]$Activity, [string]$Status, [int]$Percent)
    if ($Percent -lt 0) { $Percent = 0 } elseif ($Percent -gt 100) { $Percent = 100 }
    Write-Progress -Id 1 -ParentId 0 -Activity $Activity `
        -Status ("{0}  ({1}%)" -f $Status, $Percent) -PercentComplete $Percent
}
function Close-Stage { Write-Progress -Id 1 -Activity "x" -Completed }
function Close-Overall { Write-Progress -Id 0 -Activity "TamaPoke" -Completed }

# =========================================================================
#  Utilidades
# =========================================================================
function Get-TestMode {
    $petH = Get-Content (Join-Path $Root "pet.h") -Raw
    if ($petH -match '#define\s+MINUTES_PER_LEVEL\s+(\d+)') { return $Matches[1] }
    return "?"
}

# Por debajo de este valor se considera modo test (niveles acelerados para
# probar). 30 min/nivel es el ritmo elegido para jugar de verdad.
$MplNormal = 30

function Show-TestWarning {
    $mpl = Get-TestMode
    if ($mpl -match '^\d+$' -and [int]$mpl -lt $MplNormal) {
        Write-Host "AVISO: pet.h esta en modo test (MINUTES_PER_LEVEL = $mpl, normal $MplNormal)." -ForegroundColor Yellow
    }
}

# Un puerto valido es COM seguido de numero. Se valida SIEMPRE antes de usarlo o
# guardarlo: si se cuela otra cosa, esptool intenta abrirla y falla de forma
# confusa ("the port is busy or doesn't exist").
function Test-PortName {
    param([string]$Name)
    return ($Name -match '^COM\d+$')
}

# Devuelve un objeto por puerto: Port (COMn), Desc (que hay conectado) e IsEsp
# (pinta de ser la placa). Se prefiere la salida JSON de arduino-cli, que trae
# nombre de placa y VID/PID; si no hay, se recurre al listado en texto.
function Get-PortList {
    $list = @()

    try {
        $raw = & $Cli board list --format json 2>$null | Out-String
        if ($raw.Trim()) {
            $json = $raw | ConvertFrom-Json
            $detected = if ($json.detected_ports) { $json.detected_ports } else { $json }

            foreach ($d in $detected) {
                $addr = [string]$d.port.address
                if (-not (Test-PortName $addr)) { continue }

                # 1) nombre de placa reconocida; 2) etiqueta del protocolo; 3) VID/PID
                $desc = ""
                if ($d.matching_boards -and $d.matching_boards[0].name) {
                    $desc = [string]$d.matching_boards[0].name
                } elseif ($d.port.protocol_label) {
                    $desc = [string]$d.port.protocol_label
                }

                $vid = [string]$d.port.properties.vid
                $pid = [string]$d.port.properties.pid
                if ($vid -and $pid) { $desc = ("{0} [VID:{1} PID:{2}]" -f $desc, $vid, $pid).Trim() }
                if (-not $desc) { $desc = "dispositivo serie" }

                # 0x303a = Espressif. Tambien valen los puentes USB-serie tipicos
                # de estas placas: CH34x (0x1a86) y CP210x (0x10c4).
                $isEsp = ($vid -match '(?i)0x?(303a|1a86|10c4)') -or ($desc -match '(?i)esp32|espressif|ch34|cp210')

                $list += [pscustomobject]@{ Port = $addr; Desc = $desc; IsEsp = $isEsp }
            }
        }
    } catch { }

    if ($list.Count -eq 0) {
        # Plan B: listado en texto. Se usa $Matches (fiable en PS 5.1) y se toma
        # el resto de la linea como descripcion.
        $list = @(& $Cli board list 2>$null | ForEach-Object {
            if ($_ -match '^\s*(COM\d+)\s*(.*)$') {
                $d = $Matches[2].Trim()
                if (-not $d) { $d = "dispositivo serie" }
                [pscustomobject]@{
                    Port  = $Matches[1]
                    Desc  = $d
                    IsEsp = ($d -match '(?i)esp32|espressif|ch34|cp210')
                }
            }
        })
    }

    return @($list | Sort-Object Port -Unique)
}

function Get-Port {
    param([switch]$Force)

    if (-not $Force -and (Test-PortName $script:Port)) { return $script:Port }
    if (-not $Force -and (Test-Path $PortFile)) {
        $saved = (Get-Content $PortFile -Raw).Trim()
        if (Test-PortName $saved) { $script:Port = $saved; return $saved }
        Remove-Item $PortFile -Force -ErrorAction SilentlyContinue  # estaba corrupto
    }

    Write-Host "Buscando dispositivos..." -ForegroundColor DarkGray
    $ports = @(Get-PortList)

    if ($ports.Count -eq 0) {
        Write-Host "No se ha detectado ningun puerto." -ForegroundColor Red
        Write-Host "Revisa que el cable USB sea de datos y que el driver CH343/CP210x este instalado." -ForegroundColor DarkGray
        $manual = Read-Host "Escribe el puerto a mano (p.ej. COM3) o Enter para cancelar"
        if (-not $manual) { return $null }
        $script:Port = $manual.Trim().ToUpper()
    }
    else {
        Write-Host "`nDispositivos detectados:" -ForegroundColor Cyan
        for ($i = 0; $i -lt $ports.Count; $i++) {
            $p = $ports[$i]
            $color = if ($p.IsEsp) { "Green" } else { "Gray" }
            $marca = if ($p.IsEsp) { " <- parece la placa ESP32" } else { "" }
            Write-Host ("  [{0}] {1,-6} {2}{3}" -f ($i + 1), $p.Port, $p.Desc, $marca) -ForegroundColor $color
        }

        # Con un unico candidato claro no se pregunta nada.
        $esp = @($ports | Where-Object { $_.IsEsp })
        if ($ports.Count -eq 1) {
            $script:Port = $ports[0].Port
            Write-Host "`nUsando $($script:Port)" -ForegroundColor Green
        }
        elseif ($esp.Count -eq 1) {
            $script:Port = $esp[0].Port
            Write-Host "`nUsando $($script:Port) (unico ESP32 de la lista)" -ForegroundColor Green
        }
        else {
            $sel = Read-Host "`nElige uno (1-$($ports.Count))"
            $idx = 0
            if ([int]::TryParse($sel, [ref]$idx) -and $idx -ge 1 -and $idx -le $ports.Count) {
                $script:Port = $ports[$idx - 1].Port
            } else { return $null }
        }
    }

    if (-not (Test-PortName $script:Port)) {
        Write-Host "'$($script:Port)' no parece un puerto valido (se espera COMn)." -ForegroundColor Red
        $script:Port = $null
        return $null
    }

    New-Item -ItemType Directory -Force -Path (Split-Path $PortFile) | Out-Null
    Set-Content -Path $PortFile -Value $script:Port
    return $script:Port
}

# =========================================================================
#  Acciones
# =========================================================================
function Invoke-Compile {
    Write-Host "`nCompilando (la primera vez tarda varios minutos)..." -ForegroundColor Cyan
    Show-TestWarning

    # La barra se calibra con el numero de lineas del ultimo compile correcto.
    # Sin calibracion usamos una estimacion y limitamos al 99%.
    $expected = 1200
    $calibrated = $false
    if (Test-Path $CalibFile) {
        $saved = [int](Get-Content $CalibFile -Raw).Trim()
        if ($saved -gt 50) { $expected = $saved; $calibrated = $true }
    }

    $lines = 0
    $tail = New-Object System.Collections.Generic.Queue[string]
    $sw = [System.Diagnostics.Stopwatch]::StartNew()

    # PS 5.1 convierte el stderr de un .exe en ErrorRecord: con
    # ErrorActionPreference='Stop' cualquier aviso de arduino-cli abortaria el
    # script. Se relaja durante el pipeline y se juzga por el codigo de salida.
    $prevEAP = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'

    & $Cli compile --fqbn $Fqbn --output-dir $BuildDir --verbose $Root 2>&1 | ForEach-Object {
        $line = [string]$_
        $lines++

        $tail.Enqueue($line)
        while ($tail.Count -gt 40) { [void]$tail.Dequeue() }

        if ($VerbosePreference -ne 'SilentlyContinue') { Write-Host $line }

        if ($lines % 10 -eq 0) {
            $pct = [int]($lines / $expected * 100)
            if (-not $calibrated -and $pct -gt 99) { $pct = 99 }
            $what = ""
            if ($line -match '([\w\.\-]+\.(cpp|c|S|ino))["\s]') { $what = $Matches[1] }
            elseif ($line -match 'Linking|Generating|esptool') { $what = "enlazando" }
            $status = if ($what) { "$what" } else { "$lines lineas" }
            Set-Stage "Compilando" "$status - $([int]$sw.Elapsed.TotalSeconds)s" $pct
        }
    }
    $exit = $LASTEXITCODE
    $ErrorActionPreference = $prevEAP
    Close-Stage

    if ($exit -ne 0) {
        Write-Host "`nLa compilacion ha fallado. Ultimas lineas:`n" -ForegroundColor Red
        $tail | ForEach-Object { Write-Host "  $_" -ForegroundColor DarkRed }
        return $false
    }

    New-Item -ItemType Directory -Force -Path (Split-Path $CalibFile) | Out-Null
    Set-Content -Path $CalibFile -Value $lines
    Write-Host ("  OK en {0:N0}s ({1:N0} lineas)" -f $sw.Elapsed.TotalSeconds, $lines) -ForegroundColor Green
    return $true
}

function Copy-Parts {
    Write-Host "`nCopiando binarios a web\firmware..." -ForegroundColor Cyan
    if (-not (Test-Path $BuildDir)) { throw "No existe $BuildDir. Compila primero." }
    New-Item -ItemType Directory -Force -Path $FwDir | Out-Null

    # El nombre base lo marca el .ino principal (debe coincidir con la carpeta).
    $app = Get-ChildItem $BuildDir -Filter "*.ino.bin" | Select-Object -First 1
    if (-not $app) { throw "No encuentro el binario de la app en $BuildDir" }
    $base = $app.Name -replace '\.bin$', ''   # p.ej. TamaPoke.ino

    $parts = @(
        @{ Src = "$base.bootloader.bin"; Dst = "bootloader.bin" }   # 0x0
        @{ Src = "$base.partitions.bin"; Dst = "partitions.bin" }   # 0x8000
        @{ Src = "boot_app0.bin";        Dst = "boot_app0.bin"  }   # 0xe000
        @{ Src = "$base.bin";            Dst = "app.bin"        }   # 0x10000
    )

    $i = 0
    foreach ($p in $parts) {
        $i++
        Set-Stage "Copiando binarios" $p.Dst ([int]($i / $parts.Count * 100))
        $from = Join-Path $BuildDir $p.Src

        # boot_app0.bin no siempre lo copia arduino-cli al build: se busca en el core
        if ($p.Src -eq "boot_app0.bin" -and -not (Test-Path $from)) {
            $pkg = Join-Path $env:LOCALAPPDATA "Arduino15\packages\esp32\hardware\esp32"
            $found = Get-ChildItem $pkg -Recurse -Filter "boot_app0.bin" -ErrorAction SilentlyContinue |
                     Sort-Object FullName -Descending | Select-Object -First 1
            if (-not $found) { throw "No encuentro boot_app0.bin ni en build\ ni en el core ESP32." }
            $from = $found.FullName
            Write-Host "  boot_app0.bin tomado del core ESP32" -ForegroundColor DarkGray
        }

        if (-not (Test-Path $from)) { throw "Falta $($p.Src) en $BuildDir" }
        Copy-Item $from (Join-Path $FwDir $p.Dst) -Force
        Write-Host ("  {0,-28} -> {1}" -f $p.Src, $p.Dst)
    }
    Close-Stage
}

function Test-Parts {
    Write-Host "`nContenido de web\firmware:" -ForegroundColor Cyan
    $expectedFiles = @("bootloader.bin", "partitions.bin", "boot_app0.bin", "app.bin")
    $j = 0
    foreach ($f in $expectedFiles) {
        $j++
        Set-Stage "Comprobando" $f ([int]($j / $expectedFiles.Count * 100))
        $fi = Get-Item (Join-Path $FwDir $f) -ErrorAction SilentlyContinue
        if (-not $fi -or $fi.Length -eq 0) { throw "web\firmware\$f no existe o esta vacio." }
        Write-Host ("  {0,-18} {1,10:N0} bytes" -f $fi.Name, $fi.Length)
    }
    Close-Stage

    if (Test-Path (Join-Path $FwDir "tamapoke.bin")) {
        Write-Host "`nNota: firmware\tamapoke.bin es el binario fusionado antiguo y ya no" -ForegroundColor DarkGray
        Write-Host "se usa (manifest.json apunta a las cuatro partes). Puedes borrarlo." -ForegroundColor DarkGray
    }
}

function Invoke-Upload {
    $port = Get-Port
    if (-not $port) { Write-Host "Cancelado: sin puerto." -ForegroundColor Yellow; return $false }

    Write-Host "`nSubiendo a $port..." -ForegroundColor Cyan
    Write-Host "  (cierra el monitor serie o la pestana del instalador: el puerto solo admite un programa)" -ForegroundColor DarkGray
    Set-Stage "Subiendo" $port 50

    $prevEAP = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    & $Cli upload -p $port --fqbn $Fqbn $Root 2>&1 | ForEach-Object { Write-Host "  $_" -ForegroundColor DarkGray }
    $exit = $LASTEXITCODE
    $ErrorActionPreference = $prevEAP

    Close-Stage
    if ($exit -ne 0) {
        Write-Host "La subida ha fallado (codigo $exit)." -ForegroundColor Red
        Write-Host "Si dice 'Failed to open serial port', cierra lo que este usando $port." -ForegroundColor DarkGray
        return $false
    }
    Write-Host "Subido correctamente. Reinicia con el boton PWR si no arranca solo." -ForegroundColor Green
    return $true
}

function Start-LocalServer {
    # Se sirve la carpeta del PROYECTO (no solo web\): la web descarga los
    # sprites uno a uno de tools\sdcard\mons. Igual que GitHub Pages desde la raiz.
    if (-not (Install-PythonDeps)) { return }
    # indice de sprites al dia (web\mons.json) por si se han regenerado
    $prevEAP = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    python (Join-Path $Root "tools\pack_bundle.py")
    $ErrorActionPreference = $prevEAP

    # El servidor va en SU PROPIA ventana: si corriera aqui dentro, el Ctrl+C
    # para pararlo se llevaria por delante el menu entero.
    Start-Process -FilePath "powershell" -ArgumentList @(
        "-NoProfile", "-NoExit", "-Command",
        "Set-Location '$Root'; Write-Host 'Servidor TamaPoke en http://localhost:8000/web/ - Ctrl+C para pararlo' -ForegroundColor Green; python -m http.server 8000 --bind 127.0.0.1"
    ) -WindowStyle Normal

    Start-Sleep -Seconds 1
    Start-Process "http://localhost:8000/web/"

    Write-Host "`nServidor arrancado en su propia ventana: http://localhost:8000/web/" -ForegroundColor Green
    Write-Host "Visor de sprites: http://localhost:8000/web/visor.html" -ForegroundColor DarkGray
    Write-Host "Para pararlo, Ctrl+C en esa ventana (o cierrala)." -ForegroundColor DarkGray
    Write-Host "En el navegador, Ctrl+F5 para saltarte la cache de los .bin." -ForegroundColor DarkGray
}

function Send-Sprites {
    $script = Join-Path $Root "tools\send_sd.py"
    if (-not (Test-Path $script)) { throw "No encuentro tools\send_sd.py" }
    $port = Get-Port
    Write-Host "`nEnviando a la microSD los sprites que falten (pokedex completa: ~140 MB)..." -ForegroundColor Cyan
    Write-Host "Solo se mandan los que no esten ya o hayan cambiado. Puede tardar mucho:" -ForegroundColor DarkGray
    Write-Host "con un lector de tarjetas, copiar tools\sdcard\mons a \mons de la SD es mas rapido." -ForegroundColor DarkGray
    Write-Host "No quites la tarjeta durante el proceso." -ForegroundColor DarkGray

    # send_sd.py necesita Python y pyserial: si faltan, se instalan una vez
    if (-not (Install-PythonDeps)) { return }
    # (stderr de python en PS 5.1 = ErrorRecord: se relaja Stop mientras tanto)
    $prevEAP = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    python $script --port $port --missing
    $ErrorActionPreference = $prevEAP
}

function Open-Monitor {
    $port = Get-Port
    if (-not $port) { return }
    Write-Host "`nConsola libre en $port a 115200. Ctrl+C para salir." -ForegroundColor Cyan
    Write-Host "Escribe HELP para la lista de comandos del firmware." -ForegroundColor DarkGray
    & $Cli monitor -p $port -c baudrate=115200
}

# Abre el puerto, manda un comando y vuelca lo que conteste la placa durante
# WaitMs. Se usa .NET directamente (System.IO.Ports) porque "arduino-cli monitor"
# es interactivo y no se le puede pasar un comando desde fuera.
function Send-SerialCommand {
    param([string]$Cmd, [int]$WaitMs = 1500)

    $port = Get-Port
    if (-not $port) { return }

    $sp = New-Object System.IO.Ports.SerialPort($port, 115200, 'None', 8, 'One')
    $sp.NewLine = "`n"
    $sp.ReadTimeout = 300
    # DTR/RTS van al circuito de auto-reset de la placa (EN y BOOT): activarlos
    # la reinicia, se apaga la pantalla y el comando recien enviado se pierde.
    # Dejandolos en falso el puerto se abre sin tocar la placa.
    $sp.DtrEnable = $false
    $sp.RtsEnable = $false

    try {
        $sp.Open()
        Start-Sleep -Milliseconds 250   # margen para que el CDC enumere
        $sp.DiscardInBuffer()
        Write-Host "`n> $Cmd" -ForegroundColor Cyan
        $sp.WriteLine($Cmd)

        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        $algo = $false
        while ($sw.ElapsedMilliseconds -lt $WaitMs) {
            try {
                $l = $sp.ReadLine()
                if ($l) { Write-Host "  $($l.TrimEnd())"; $algo = $true }
            } catch {
                # timeout de lectura: normal, se sigue esperando hasta WaitMs
            }
        }
        if (-not $algo) {
            Write-Host "  (sin respuesta)" -ForegroundColor Yellow
            Write-Host "  Comprueba que la placa lleva el firmware actual y que nada mas usa $port." -ForegroundColor DarkGray
        }
    } catch {
        Write-Host "`nNo se ha podido abrir $port : $($_.Exception.Message)" -ForegroundColor Red
        Write-Host "Cierra la consola libre, el instalador web o cualquier monitor serie abierto." -ForegroundColor DarkGray
    } finally {
        if ($sp.IsOpen) { $sp.Close() }
        $sp.Dispose()
    }
}

function Show-SerialMenu {
    while ($true) {
        Clear-Host
        Write-Host ""
        Write-Host "  --- Consola serie (placa conectada) ---" -ForegroundColor Cyan
        Write-Host ""
        Write-Host "  -- Estado --"
        Write-Host "   1) STATS       estado completo del bicho"
        Write-Host "   2) HELP        menu de comandos del firmware"
        Write-Host "   3) REG         pokedex de criados"
        Write-Host "   4) HEALTH      uptime y memoria libre"
        Write-Host "   5) BAT         bateria: tension, medidor, si esta cargando"
        Write-Host ""
        Write-Host "  -- Cambiar al bicho --"
        Write-Host "   6) LVL <n>     fijar nivel"
        Write-Host "   7) SPEC <dex>  cambiar de especie (1-493)"
        Write-Host "   8) NICK <txt>  poner apodo"
        Write-Host "   9) SHINY       alternar shiny"
        Write-Host "  10) HATCH       eclosionar el huevo ya"
        Write-Host ""
        Write-Host "  -- Fin de ciclo --"
        Write-Host "  11) BYE         guardar en la pokedex (bendice el huevo)"
        Write-Host "  12) RUN         escapada por abandono"
        Write-Host "  13) EGGS        simular 20 tiradas de huevo"
        Write-Host "  14) WIPE        RESET DE FABRICA (pide confirmacion)" -ForegroundColor Yellow
        Write-Host ""
        Write-Host "  -- Pokedex --"
        Write-Host "  15) Rellenar la pokedex     (entera, con o sin shiny)"
        Write-Host "  16) Vaciar la pokedex"
        Write-Host ""
        Write-Host "  -- Ajustes --"
        Write-Host "  17) Cambiar idioma          (ES EN FR DE IT PT)"
        Write-Host "  18) Poner en hora desde el PC"
        Write-Host ""
        Write-Host "  19) Consola libre (escribir comandos a mano)"
        Write-Host "   0) Volver"
        Write-Host ""
        $s = Read-Host "  Opcion"

        switch ($s) {
            '1' { Send-SerialCommand "STATS" }
            '2' { Send-SerialCommand "HELP" 2500 }
            '3' { Send-SerialCommand "REG" 2500 }
            '4' { Send-SerialCommand "HEALTH" }
            '5' { Send-SerialCommand "BAT" }
            '6' {
                $n = Read-Host "  Nivel"
                if ($n -match '^\d+$') { Send-SerialCommand "LVL $n" } else { Write-Host "  Numero no valido." -ForegroundColor Yellow }
            }
            '7' {
                $n = Read-Host "  Numero de Pokedex (1-493)"
                if ($n -match '^\d+$' -and [int]$n -ge 1 -and [int]$n -le 493) { Send-SerialCommand "SPEC $n" }
                else { Write-Host "  Fuera de rango." -ForegroundColor Yellow }
            }
            '8' {
                $t = Read-Host "  Apodo (max 11 caracteres)"
                if ($t) { Send-SerialCommand "NICK $t" }
            }
            '9' { Send-SerialCommand "SHINY" }
            '10' { Send-SerialCommand "HATCH" }
            '11' { Send-SerialCommand "BYE" }
            '12' { Send-SerialCommand "RUN" }
            '13' { Send-SerialCommand "EGGS" 3000 }
            '14' {
                Write-Host "`n  WIPE borra la partida entera: bicho, pokedex, racha, medallas y records." -ForegroundColor Yellow
                $c = Read-Host "  Escribe BORRAR para confirmar"
                if ($c -ceq 'BORRAR') { Send-SerialCommand "WIPE" 3000; Write-Host "  La placa se reinicia con partida nueva." -ForegroundColor Green }
                else { Write-Host "  Cancelado." -ForegroundColor DarkGray }
            }
            '15' {
                Write-Host "`n  Como quieres registrarlos?" -ForegroundColor Cyan
                Write-Host "    1) Solo normales"
                Write-Host "    2) Normales y shiny"
                $k = Read-Host "  Opcion"
                if ($k -eq '1') { Send-SerialCommand "FILLDEX" 2500 }
                elseif ($k -eq '2') { Send-SerialCommand "FILLDEX SHINY" 2500 }
                else { Write-Host "  Cancelado." -ForegroundColor DarkGray }
            }
            '16' {
                $c = Read-Host "  Esto vacia la pokedex. Escribe SI para confirmar"
                if ($c -ceq 'SI') { Send-SerialCommand "FILLDEX CLEAR" 2500 }
                else { Write-Host "  Cancelado." -ForegroundColor DarkGray }
            }
            '17' {
                Write-Host "`n  Idiomas: 1) ES  2) EN  3) FR  4) DE  5) IT  6) PT" -ForegroundColor Cyan
                $k = Read-Host "  Opcion (Enter para solo consultar)"
                $codes = @('ES','EN','FR','DE','IT','PT')
                if (-not $k) { Send-SerialCommand "LANG" }
                elseif ($k -match '^[1-6]$') { Send-SerialCommand "LANG $($codes[[int]$k - 1])" }
                else { Write-Host "  Opcion no valida." -ForegroundColor Yellow }
            }
            '18' {
                # El firmware interpreta el epoch como UTC y lo pinta tal cual, asi
                # que se le manda la hora LOCAL disfrazada de epoch: hora del PC
                # mas su desfase horario. Si no, el reloj iria con 1-2 h de error.
                $now = Get-Date
                $off = [int]([TimeZoneInfo]::Local.GetUtcOffset($now)).TotalSeconds
                $epoch = [int][double]::Parse((Get-Date $now -UFormat %s)) + $off
                Write-Host ("`n  Hora del PC: {0:yyyy-MM-dd HH:mm:ss}" -f $now) -ForegroundColor Cyan
                Send-SerialCommand "TIME $epoch" 2500
            }
            '19' { Open-Monitor }
            '0' { return }
            default { Write-Host "  Opcion no valida." -ForegroundColor Yellow }
        }

        Write-Host ""
        Read-Host "  Pulsa Enter para seguir" | Out-Null
    }
}

# Python hace falta para enviar sprites (pyserial), el servidor web local y los
# scripts de tools\ (Pillow). En un Windows recien instalado "python" es solo un
# acceso directo a la Microsoft Store que devuelve error 9009: se detecta asi.
function Test-Python {
    $prevEAP = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    $ok = $false
    try {
        python --version 2>$null | Out-Null
        $ok = ($LASTEXITCODE -eq 0)
    } catch { $ok = $false }
    $ErrorActionPreference = $prevEAP
    return $ok
}

# Deja Python y sus librerias (pyserial, pillow) listos. Devuelve $true si quedan.
function Install-PythonDeps {
    $prevEAP = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    if (-not (Test-Python)) {
        Write-Host "`nNo hay Python: instalandolo con winget..." -ForegroundColor Yellow
        winget install -e --id Python.Python.3.12 --accept-source-agreements --accept-package-agreements
        # winget no refresca el PATH de esta ventana: se recarga a mano
        $env:Path = [Environment]::GetEnvironmentVariable("Path", "Machine") + ";" +
                    [Environment]::GetEnvironmentVariable("Path", "User")
        if (-not (Test-Python)) {
            $ErrorActionPreference = $prevEAP
            Write-Host "No se pudo instalar Python. Instalalo desde python.org marcando" -ForegroundColor Red
            Write-Host "'Add python.exe to PATH', cierra esta ventana y vuelve a abrir el menu." -ForegroundColor Red
            Write-Host "Si sigue saliendo la Microsoft Store: Configuracion > Aplicaciones >" -ForegroundColor Red
            Write-Host "Configuracion avanzada > Alias de ejecucion: apaga python.exe y python3.exe." -ForegroundColor Red
            return $false
        }
    }
    python -c "import serial, PIL" 2>$null
    if ($LASTEXITCODE -ne 0) {
        Write-Host "`nInstalando las librerias de Python (pyserial, pillow)..." -ForegroundColor Yellow
        python -m pip install --user pyserial pillow
        if ($LASTEXITCODE -ne 0) {
            $ErrorActionPreference = $prevEAP
            Write-Host "No se pudieron instalar. Prueba a mano: python -m pip install pyserial pillow" -ForegroundColor Red
            return $false
        }
    }
    $ErrorActionPreference = $prevEAP
    return $true
}

function Install-Toolchain {
    Write-Host "`nInstalando el core ESP32, las librerias y Python (varios cientos de MB)..." -ForegroundColor Cyan
    Write-Host "Versiones fijas: $CoreVersion, $($LibVersions -join ', ')" -ForegroundColor DarkGray
    Set-Overall 1 4 "Indice de placas"
    & $Cli core update-index --additional-urls $EspUrl
    Set-Overall 2 4 "Core esp32"
    # si ya hay otra version (p. ej. la 4.0.0), esta la sustituye
    & $Cli core install $CoreVersion --additional-urls $EspUrl
    Set-Overall 3 4 "Librerias"
    & $Cli lib install @LibVersions
    Set-Overall 4 4 "Python"
    $pyOk = Install-PythonDeps
    Close-Overall
    if ($pyOk) { Write-Host "Listo." -ForegroundColor Green }
    else { Write-Host "Core y librerias listos; Python no (ver arriba)." -ForegroundColor Yellow }
}

function Switch-TestMode {
    $petPath = Join-Path $Root "pet.h"
    $cur = Get-TestMode
    if ($cur -match '^\d+$' -and [int]$cur -ge $MplNormal) {
        $new = '#define MINUTES_PER_LEVEL 1  // modo test'
        $msg = "modo TEST: 1 nivel por minuto real"
    } else {
        $new = "#define MINUTES_PER_LEVEL $MplNormal  // original: 60"
        $msg = "modo NORMAL: 1 nivel cada $MplNormal min"
    }
    $content = Get-Content $petPath -Raw
    $content = $content -replace '#define\s+MINUTES_PER_LEVEL\s+\d+.*', $new
    Set-Content -Path $petPath -Value $content -NoNewline
    Write-Host "`npet.h -> $msg" -ForegroundColor Green
    Write-Host "Recompila y sube para que el cambio llegue a la placa." -ForegroundColor DarkGray
}

function Clear-Build {
    $b = Join-Path $Local "build"
    if (Test-Path $b) {
        Remove-Item $b -Recurse -Force
        Write-Host "`nCarpeta build\ borrada. La siguiente compilacion sera completa." -ForegroundColor Green
    } else {
        Write-Host "`nNo hay carpeta build\ que borrar." -ForegroundColor DarkGray
    }
}

# Flujo completo del instalador web: compilar + copiar + comprobar
function Invoke-BuildWeb {
    param([switch]$NoCompile)
    if (-not $NoCompile) {
        Set-Overall 1 3 "Compilando"
        if (-not (Invoke-Compile)) { Close-Overall; return $false }
    }
    Set-Overall 2 3 "Copiando binarios"
    Copy-Parts
    Set-Overall 3 3 "Comprobando"
    Test-Parts
    Close-Overall
    Write-Host "`nBinarios listos para el instalador web." -ForegroundColor Green
    return $true
}

# =========================================================================
#  Menu
# =========================================================================
function Show-Menu {
    while ($true) {
        $mpl = Get-TestMode
        $modo = if ($mpl -match '^\d+$' -and [int]$mpl -ge $MplNormal) { "normal (1 nivel/$mpl min)" }
                else { "TEST (1 nivel/$mpl min)" }
        $portTxt = "sin detectar"
        if (Test-Path $PortFile) {
            $p = (Get-Content $PortFile -Raw).Trim()
            if (Test-PortName $p) { $portTxt = $p }
        }

        Clear-Host
        Write-Host ""
        Write-Host "  ####  TamaPoke  ####" -ForegroundColor Red
        Write-Host "  $Root" -ForegroundColor DarkGray
        Write-Host "  Puerto: $portTxt    pet.h: $modo" -ForegroundColor DarkGray
        Write-Host ""
        Write-Host "  --- Dia a dia ---" -ForegroundColor Cyan
        Write-Host "   1) Compilar y subir a la placa       (lo habitual tras editar)"
        Write-Host "   2) Solo compilar                     (comprobar que no hay errores)"
        Write-Host "   3) Solo subir                        (reusa lo ya compilado)"
        Write-Host "   4) Consola serie                     (submenu: STATS, LVL, WIPE...)"
        Write-Host ""
        Write-Host "  --- Instalador web ---" -ForegroundColor Cyan
        Write-Host "   5) Preparar binarios                 (compila y copia a web\firmware)"
        Write-Host "   6) Arrancar localhost:8000           (abre el navegador)"
        Write-Host "   7) Preparar y arrancar               (5 + 6 del tiron)"
        Write-Host ""
        Write-Host "  --- Utilidades ---" -ForegroundColor Cyan
        Write-Host "   8) Cargar sprites en la microSD      (solo los que falten)"
        Write-Host "   9) Detectar puerto COM"
        Write-Host "  10) Alternar modo test en pet.h"
        Write-Host "  11) Instalar core ESP32 y librerias   (PC nuevo)"
        Write-Host "  12) Borrar build\"
        Write-Host ""
        Write-Host "   0) Salir"
        Write-Host ""
        $sel = Read-Host "  Opcion"

        Write-Host ""
        try {
            switch ($sel) {
                '1' { if (Invoke-Compile) { Invoke-Upload | Out-Null } }
                '2' { Invoke-Compile | Out-Null }
                '3' { Invoke-Upload | Out-Null }
                '4' { Show-SerialMenu }
                '5' { Invoke-BuildWeb | Out-Null }
                '6' { Start-LocalServer }
                '7' { if (Invoke-BuildWeb) { Start-LocalServer } }
                '8' { Send-Sprites }
                '9' { Get-Port -Force | Out-Null }
                '10' { Switch-TestMode }
                '11' { Install-Toolchain }
                '12' { Clear-Build }
                '0' { return }
                default { Write-Host "  Opcion no valida." -ForegroundColor Yellow }
            }
        } catch {
            Close-Stage; Close-Overall
            Write-Host "`nERROR: $($_.Exception.Message)" -ForegroundColor Red
        }

        Write-Host ""
        Read-Host "  Pulsa Enter para volver al menu" | Out-Null
    }
}

# =========================================================================
#  Arranque
# =========================================================================
if ($NoMenu -or $SkipCompile -or $Serve) {
    Invoke-BuildWeb -NoCompile:$SkipCompile | Out-Null
    Write-Host "`nAbre el instalador con:" -ForegroundColor Green
    Write-Host "  cd $Root; python -m http.server 8000 --bind 127.0.0.1   (y abre http://localhost:8000/web/)"
    if ($Serve) { Start-LocalServer }
} else {
    Show-Menu
}

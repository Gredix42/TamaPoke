# TamaPoke — guía paso a paso (Windows)

Cubre dos escenarios:

- **[Parte A](#parte-a--primera-vez-en-un-pc-nuevo)** — montar todo desde cero en un PC nuevo.
- **[Parte B](#parte-b--ciclo-de-trabajo-editar--compilar--subir)** — el día a día: editas un archivo, compilas y lo subes a la placa.

Al final, una [tabla de problemas frecuentes](#problemas-frecuentes).

---

# Parte A — Primera vez en un PC nuevo

## A1. Lo que necesitas

**Hardware**

- Placa **Waveshare ESP32-S3-Touch-AMOLED-1.75** (versión *Standard* o *-G*; la *-B* trae una carcasa que no encaja, y la *1.75C* es otra placa distinta).
- Cable USB-C **de datos**. Muchos cables de cargador solo llevan corriente: con uno de esos la placa no aparecerá como puerto COM y parecerá averiada.
- **microSD** (los sprites de los 493 ocupan ~140 MB y no caben en el firmware).

**Software**

| Qué | Para qué | Comprobar |
|---|---|---|
| **Chrome o Edge** de escritorio | Instalador web (Web Serial no existe en Firefox/Safari) | — |
| **Python 3** | Servidor local del instalador y scripts de `tools/` | `python --version` |
| **PowerShell** | Ejecutar `tools\build_web.ps1` | Viene con Windows |
| Driver USB **CH343** o **CP210x** | Que aparezca el puerto COM | Administrador de dispositivos |

`arduino-cli.exe` ya viene dentro del repo: no hay que instalar el Arduino IDE.

## A2. Traer el repo con el nombre correcto

```powershell
cd C:\Users\Gredix\Desktop
git clone https://github.com/socquique/TamaPoke.git
```

> **La carpeta tiene que llamarse exactamente `TamaPoke`.** Arduino exige que el
> `.ino` principal se llame igual que la carpeta que lo contiene. Si descargas el
> ZIP de GitHub en vez de clonar, se descomprime como `TamaPoke-main` y la
> compilación falla con *"main file missing from sketch: ...\TamaPoke-main.ino"*.
> Renombra la carpeta y listo.

## A3. Qué hay dentro (mapa del repo)

**Código del firmware** (raíz del repo, todo se compila junto):

| Archivo | Qué contiene |
|---|---|
| `TamaPoke.ino` | El grueso: `setup()`, `loop()`, el dibujado de todas las pantallas (`render*()`), los gestos táctiles, la consola serie y los minijuegos |
| `pet.h` / `pet.cpp` | El juego en sí: stats, tick, evolución, ciclo de vida, racha, vínculo, medallas y guardado en NVS |
| `sdmon.h` / `sdmon.cpp` | Carga los sprites de la microSD a la PSRAM y recibe archivos por USB |
| `rtcbat.h` / `rtcbat.cpp` | Reloj PCF85063 y gestor de energía AXP2101 (batería, brillo, botón PWR) |
| `audio.h` / `audio.cpp` | Códec ES8311 y el sintetizador de tonos estilo Game Boy |
| `i18n.h` / `i18n.cpp` | Los textos de la interfaz en 6 idiomas |
| `pin_config.h` | Los pines de la placa. No tocar salvo cambio de hardware |
| `dex.h` | **Generado.** Tabla de los 493 (gens 1-4). Lo emite `tools/gen_dex.py` |
| `species.h` | **Generado.** Sprites de reserva e iconos. Lo emite `tools/sprites.py` |

> Los dos archivos marcados como *generados* no se editan a mano: se regeneran
> desde `tools/` y cualquier cambio manual se pierde.

**Carpetas**

| Carpeta | Qué es |
|---|---|
| `tools/` | Pipeline en Python: datos del Pokédex, empaquetado de sprites, envío a la SD, y `build_web.ps1` |
| `tools/sdcard/mons/` | Los sprites ya empaquetados que van a la microSD |
| `web/` | El instalador de navegador (esta guía vive aquí) |
| `build/` | Lo que genera el compilador. Se puede borrar entero sin miedo |

**Dentro de `web/`**

| Archivo | Qué es |
|---|---|
| `index.html` | La página del instalador |
| `manifest.json` | Le dice a ESP Web Tools qué binarios flashear y en qué offset |
| `firmware/*.bin` | Las cuatro partes del firmware compilado |
| `mons.json` | Índice de los sprites (nombre y tamaño de cada archivo de `tools/sdcard/mons`). Lo genera `tools/pack_bundle.py`; la web descarga los sprites **uno a uno** desde `tools/sdcard/mons` y solo los que falten en la tarjeta |

## A4. Preparar la compilación

Instala el core de ESP32 y las tres librerías. Solo hace falta una vez por PC:

```powershell
cd C:\Users\Gredix\Desktop\TamaPoke

.\arduino-cli.exe core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
.\arduino-cli.exe core install esp32:esp32 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
.\arduino-cli.exe lib install "GFX Library for Arduino" "SensorLib" "XPowersLib"
```

Son varios cientos de MB, tarda un rato.

**Hace falta el core 3.x**: el firmware usa `ESP_I2S`, que no existe en el 1.x. Si
vienes de un Arduino IDE antiguo con el core 1.0.6, el `core install` lo reemplaza.

## A5. La primera compilación

```powershell
cd C:\Users\Gredix\Desktop\TamaPoke
.\arduino-cli.exe compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" .
```

Ese `--fqbn` describe la placa y **sus cuatro opciones no son negociables**:

- `PSRAM=opi` — el framebuffer de 466×466 a 16 bits (~434 KB) vive en PSRAM.
- `PartitionScheme=app3M_fat9M_16MB` — hace falta una partición FAT.
- `CDCOnBoot=cdc` — sin esto no hay consola serie por USB.
- `FlashSize=16M` — la flash de la placa.

Es largo de teclear: en el día a día lo lanza `build_web.ps1` por ti.

## A6. Conectar la placa y subir

```powershell
.\arduino-cli.exe board list
```

Apunta el puerto (`COM3`, `COM7`…). Si no aparece ninguno, revisa el cable y el
driver antes de seguir. Luego:

```powershell
.\arduino-cli.exe upload -p COM3 --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" .
```

El `--fqbn` también hace falta aquí, no solo al compilar.

## A7. Cargar los sprites en la microSD (una sola vez)

Los sprites no viajan dentro del firmware. Son ~1000 archivos (~140 MB) para los
493 Pokémon, así que lo más rápido es **sacar la microSD y copiarla con un lector
de tarjetas**: el contenido de `tools\sdcard\mons\` va a la carpeta `\mons\` de
la tarjeta (créala si no existe). No borres la carpeta `\tamapoke\` de la tarjeta
si ya la hay: ahí están tus Pokémon guardados en la Pokédex.

Sin lector, con la microSD puesta en la placa (cambia `COM5` por tu puerto):

```powershell
python tools\send_sd.py --port COM5 --missing
```

`--missing` manda solo lo que falte o haya cambiado. Por USB tarda bastante. La
placa formatea la tarjeta a FAT sola si hace falta. También puedes hacerlo desde el
navegador (ver [B4](#b4-alternativa-flashear-desde-el-navegador)): igual que
`--missing`, solo envía lo que falte en la tarjeta.

Sobreviven a cualquier reflasheo posterior: esto solo se hace una vez.

## A8. Arrancar

Reinicia con el botón **PWR**. En el primer arranque eliges inicial
(Bulbasaur / Charmander / Squirtle).

---

# Parte B — Ciclo de trabajo: editar → compilar → subir

## B1. Editar

Dónde tocar según lo que quieras cambiar:

| Quiero cambiar… | Archivo |
|---|---|
| Equilibrio del juego (velocidad de nivel, desgaste de stats, rarezas, vínculo) | Constantes al principio de `pet.h`, lógica en `pet.cpp` |
| Pantallas, colores, posiciones | Funciones `render*()` en `TamaPoke.ino` |
| Batería (capacidad, consumo, ritmo de carga) | Constantes al principio de `rtcbat.h` |
| Textos de la interfaz | `i18n.cpp` (hay que poner la cadena en los 6 idiomas) |
| Datos de especies (nombres, tipos, evoluciones) | Los 151: `tools/dex_gen1.py`. Luego `python tools\dex_import.py` y `python tools\gen_dex.py` |

**Ejemplo — subir de nivel cada minuto en vez de cada media hora**, en `pet.h`:

```c
#define MINUTES_PER_LEVEL 1
```

O directamente la opción 10 del menú, que lo alterna por ti.

## B2. Compilar y subir por USB (la vía rápida)

Para probar tus propios cambios, dos comandos:

```powershell
cd C:\Users\Gredix\Desktop\TamaPoke
.\arduino-cli.exe compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" .
.\arduino-cli.exe upload -p COM3 --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" .
```

Cierra antes cualquier monitor serie o pestaña del instalador: **solo un programa
puede usar el puerto a la vez**.

## B3. El menú: `TamaPoke.bat` (sin teclear comandos)

**Doble clic en `TamaPoke.bat`**, en la raíz del repo. Abre un menú con todo lo
anterior, y arriba te recuerda el puerto detectado y si `pet.h` está en modo test.

| | Opción | Qué hace |
|---|---|---|
| **1** | Compilar y subir | Lo habitual después de editar |
| **2** | Solo compilar | Comprobar que no hay errores |
| **3** | Solo subir | Reutiliza lo ya compilado |
| **4** | Consola serie | `STATS`, `LVL`, `WIPE`… |
| **5** | Preparar binarios | Compila y copia a `web\firmware\` |
| **6** | Arrancar localhost:8000 | En su propia ventana, y abre el navegador |
| **7** | Preparar y arrancar | 5 + 6 del tirón |
| **8** | Cargar sprites en la microSD | Solo manda los que falten (con lector de tarjetas es más rápido) |
| **9** | Detectar puerto COM | Muestra qué hay en cada COM y lo recuerda |
| **10** | Alternar modo test en `pet.h` | Cambia `MINUTES_PER_LEVEL` entre 1 y 30 |
| **11** | Instalar core ESP32 y librerías | Para un PC nuevo (paso A4) |
| **12** | Borrar `build\` | Fuerza una compilación limpia |

Existe el `.bat` porque Windows abre los `.ps1` en el Bloc de notas al hacer doble
clic; el lanzador llama a PowerShell saltándose la política de ejecución solo para
este script.

El servidor de la opción 6 arranca en una ventana aparte a propósito: si corriera
dentro del menú, el Ctrl+C para pararlo se llevaría el menú por delante.

**Uso no interactivo** (el comportamiento antiguo, para automatizar):

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_web.ps1 -NoMenu
```

| Opción | Efecto |
|---|---|
| `-NoMenu` | Compila y copia sin menú |
| `-SkipCompile` | Reaprovecha el `build\` existente, solo recopia |
| `-Serve` | Al terminar arranca el servidor |
| `-Verbose` | Muestra la salida completa del compilador |

La barra de compilar estima el avance contando líneas de salida, porque
`arduino-cli` no publica un porcentaje real. **La primera vez irá desacompasada**
y se quedará esperando en el 99 %; al acabar guarda el recuento en
`build\.build_web_lines` y a partir de la segunda es fiel.

Si el compilador falla, el script te imprime las últimas 40 líneas en rojo.

## B4. Alternativa: flashear desde el navegador

> **En segundo plano.** El flujo de trabajo real es compilar y subir con
> `TamaPoke.bat`. Esta vía sirve para instalar en un equipo sin toolchain o para
> que lo haga otra persona, pero no está probada de punta a punta.

**Paso 1 — regenerar los binarios.** `web\firmware\*.bin` está precompilado:
editar el código no lo actualiza. Si flasheas sin pasar por `build_web.ps1`,
instalas la versión anterior y parecerá que tu cambio "no funciona".

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_web.ps1
```

**Paso 2 — levantar el servidor local.** Abrir `index.html` con doble clic **no
funciona**: Web Serial solo existe en contexto seguro (`https://` o
`http://localhost`), y por `file://` el botón de instalar ni aparece.

```powershell
cd C:\Users\gredi\Desktop\TamaPoke
python -m http.server 8000 --bind 127.0.0.1
```

Se sirve la carpeta del **proyecto**, no solo `web\`: la web descarga los sprites
de `tools\sdcard\mons`. La opción 6 del menú hace esto mismo.

Dos detalles que importan:

- El `cd` no es opcional. Si lanzas el servidor desde otra carpeta (PowerShell suele abrir en `C:\Windows\System32`) verás un listado de archivos de Windows en vez de TamaPoke.
- `--bind 127.0.0.1` limita el servidor a tu equipo. Sin él, Python escucha en toda la red local y expone la carpeta a cualquiera conectado a tu wifi.

Deja esa ventana abierta mientras uses el instalador; se para con **Ctrl+C**.

**Paso 3 — abrir y flashear.** En Chrome o Edge: `http://localhost:8000/web/`, y
**Ctrl+F5** para saltarte la caché (el navegador guarda los `.bin` y si no
flashearías el anterior). Pulsa **⚡ Install TamaPoke** y elige el puerto.

- Placa nueva → marca *Erase device*.
- Actualizando y quieres conservar tu Pokémon → instala **sin** borrar. La partida vive en la flash y los sprites en la SD; una instalación normal respeta ambos.

**Paso 4 — sprites (solo si hace falta).** Cierra antes la pestaña del paso 3 para
liberar el puerto. **🔌 Connect board** → **⬇️ Load sprites** y espera unos
minutos sin quitar la tarjeta.

## B5. Probar sin esperar

La **opción 4** del menú abre un submenú con los comandos ya listos: eliges un
número y él se encarga de abrir el puerto y mandarlo.

| | Comando | Efecto |
|---|---|---|
| 1 | `STATS` | Estado completo |
| 2 | `HELP` | Menú de comandos del propio firmware |
| 3 | `REG` | Pokédex de criados |
| 4 | `HEALTH` | Uptime y memoria libre |
| 5 | `BAT` | Batería: tensión, medidor, fase de carga |
| 6 | `LVL <n>` | Fijar el nivel sin recompilar |
| 7 | `SPEC <dex>` | Cambiar de especie |
| 8 | `NICK <txt>` | Poner apodo |
| 9 | `SHINY` | Alternar shiny |
| 10 | `HATCH` | Eclosionar el huevo ya |
| 11 | `BYE` | Guardar en la Pokédex |
| 12 | `RUN` | Escapada por abandono |
| 13 | `EGGS` | Simular 20 tiradas de huevo |
| 14 | `WIPE` | Reset de fábrica (pide confirmación) |
| 15 | `FILLDEX` | Registrar la Pokédex entera, con o sin shiny |
| 16 | `FILLDEX CLEAR` | Vaciar la Pokédex |
| 17 | — | Consola libre, para escribir a mano |

Si solo quieres ver un nivel alto, la opción 6 te ahorra el ciclo entero de
compilar y subir. Los comandos no distinguen mayúsculas, y `HELP` los lista todos
con su descripción.

**Importante para `WIPE`**: la placa tiene que estar encendida y funcionando
normal. El modo boot no sirve, porque ahí el firmware no se ejecuta y no hay
quien atienda la consola.

---

# Cómo se juega (cambios respecto al original)

**Gestos desde la pantalla de cuidados:**

| Gesto | Va a |
|---|---|
| Deslizar a la **izquierda** | Pokédex / galería |
| Deslizar a la **derecha** | Pantalla de batería |
| Deslizar **arriba** | Ficha (perfil, combate, medallas, progreso) |
| Deslizar **abajo** | Hora, idioma y sonido |
| Tocar la criatura | Acariciar |
| Mantener 3 s sobre ella | Soltarla (definitivo, sin bendición) |

**Los Pokémon ya no desaparecen.** Cuando tu compañero está listo, aparece un
botón dorado y un diálogo con tres opciones:

- **Guardar** — se retira a su hueco de la Pokédex conservando nivel, genes,
  entrenamiento, vínculo, medallas y apodo. Bendice el siguiente huevo (más
  probabilidad de raro, legendario y shiny). Podrás recuperarlo.
- **Quedaros juntos** — sigue contigo y no vuelve a preguntar. La despedida
  queda disponible en el botón de la ficha.
- **Dejarlo marchar** — se va para siempre, pero también bendice el huevo.

**Para recuperar uno guardado**, abre la Pokédex: los guardados llevan un punto
de color en su miniatura. Entra en su ficha —verás su nivel, vínculo y stats de
combate— y pulsa **INVOCAR**. Vuelve descansado y con toda su historia. Si tenías
compañero, se guarda solo antes del relevo.

Hay un hueco **por especie**: si guardas un segundo Pikachu teniendo uno ya
guardado, avisa antes de sustituirlo.

---

# Problemas frecuentes

| Síntoma | Causa | Solución |
|---|---|---|
| `main file missing from sketch` | La carpeta no se llama `TamaPoke` | Renombrarla |
| `upload : El término 'upload' no se reconoce` | Falta el ejecutable delante | `.\arduino-cli.exe upload ...` |
| No sale ningún puerto COM | Cable solo de carga, o falta driver | Otro cable; instalar CH343/CP210x |
| `Failed to open serial port` | El puerto está ocupado | Cerrar monitor serie, pestaña del instalador u otro `arduino-cli` |
| Compila pero el cambio no se ve | Se flasheó el `.bin` viejo | Pasar por `build_web.ps1` y **Ctrl+F5** |
| Listado de archivos de Windows en `localhost:8000` | Servidor lanzado fuera de la carpeta del proyecto | Ctrl+C y relanzar tras el `cd` |
| La web dice `HTTP 404` al cargar sprites | El servidor sirve solo `web\` y no llega a `tools\sdcard\mons` | Lanzarlo desde la carpeta del proyecto (opción 6) y abrir `/web/` |
| No aparece el botón de instalar, o "Needs HTTPS" | Abierto por `file://`, o navegador sin Web Serial | Servir por localhost, usar Chrome/Edge |
| `Failed to download manifest` | El servidor no encuentra `manifest.json` | Abrir `http://localhost:8000/web/manifest.json` a pelo; si da 404, el servidor sirve otra carpeta |
| Errores raros de API al compilar | Core ESP32 1.x en vez de 3.x | Reinstalar el core (paso [A4](#a4-preparar-la-compilación)) |
| Arranca pero sin gráficos | Sprites no cargados en la SD | Repetir [A7](#a7-cargar-los-sprites-en-la-microsd-una-sola-vez) |
| El Pokémon aparece con nivel altísimo | `level()` se calcula sobre los minutos acumulados | Es lo esperado tras bajar `MINUTES_PER_LEVEL`; `WIPE` para empezar limpio |

---

## Antes de publicar una build "de verdad"

Revisa que `pet.h` no siga en modo test:

```c
#define MINUTES_PER_LEVEL 60
```

Con `1` se sube un nivel por minuto real. `build_web.ps1` te avisa en amarillo si
lo detecta.

## En Linux / macOS

El equivalente es `tools/build_web.sh`, que además fusiona los binarios en un
único `tamapoke.bin` con esptool y reconstruye el índice `web/mons.json` (llama a `pack_bundle.py`). Requiere
`esptool` instalado (`pip install esptool`).

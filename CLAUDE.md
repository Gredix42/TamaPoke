# CLAUDE.md — TamaPoke

Firmware Arduino/C++ para **Waveshare ESP32-S3-Touch-AMOLED-1.75** (AMOLED redonda
466×466 CO5300 vía QSPI, táctil CST9217 I2C, microSD, AXP2101 PMU, PCF85063 RTC,
códec de audio ES8311). Tamagotchi de los **493 Pokémon de las generaciones 1 a 4**
(Kanto, Johto, Hoenn y Sinnoh). Upstream solo trae los 151 de gen 1.

Repo original: https://github.com/socquique/TamaPoke — código MIT, sprites PMD
SpriteCollab (CC BY-NC).

Guía de usuario paso a paso (primera vez en un PC nuevo + ciclo de trabajo):
**`web/PASO-A-PASO.md`**.

## Build y flasheo

La vía habitual en este repo es el menú: **doble clic en `TamaPoke.bat`** (raíz).
A mano:

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
./arduino-cli compile --fqbn "$FQBN" .
./arduino-cli upload -p <PUERTO> --fqbn "$FQBN" .
```

`arduino-cli.exe` (Windows) y `arduino-cli` (Linux) están en la raíz del repo.

**La carpeta del repo debe llamarse `TamaPoke`**, igual que `TamaPoke.ino`: Arduino
exige que el sketch principal coincida con el nombre del directorio. El ZIP de
GitHub se descomprime como `TamaPoke-main` y falla con *"main file missing from
sketch"*.

Requisitos no negociables del FQBN:
- **PSRAM OPI** — el framebuffer 466×466×16bpp (~434 KB) vive en PSRAM.
- **Partición con FAT** (`app3M_fat9M_16MB`).
- **USB CDC On Boot** — si no, no hay consola serie.

Toolchain: core **esp32:esp32 3.3.11** + librerías `GFX Library for Arduino` 1.6.9
(moononournation), `SensorLib` 0.5.2 y `XPowersLib` 0.3.4 (Lewis He). Versiones
**fijas** en `build_web.ps1` (`$CoreVersion`, `$LibVersions`), que la opción 11 instala
tal cual. **No usar el core 4.0.0**: rompe la GFX 1.6.9 (`PERIPH_SPI2_MODULE was not
declared`, `invalid conversion ... gpio_num_t`). Se comprobó en nov 2026 al reinstalar
en un PC formateado: la opción 11 sin versión fija bajó la 4.0.0 y dejó de compilar.
Para volver atrás a mano: `.\arduino-cli.exe core install esp32:esp32@3.3.11`.
El firmware usa `ESP_I2S`, que no existe en el core 1.x.

La opción 11 instala también **Python** (winget, `Python.Python.3.12`) y
`pyserial` + `pillow` si faltan (`Install-PythonDeps`). En un Windows recién
instalado `python` es solo el alias de la Microsoft Store (sale con 9009);
`Test-Python` lo detecta. La opción 8 llama a lo mismo antes de enviar.

## Herramientas de este repo (no upstream)

Añadidas sobre el repo original; conviene mantenerlas al día si se toca el flujo.

| Archivo | Qué es |
|---|---|
| `TamaPoke.bat` | Lanzador de doble clic: llama al `.ps1` con `-ExecutionPolicy Bypass`. Existe porque Windows abre los `.ps1` en el Bloc de notas |
| `tools/build_web.ps1` | Consola con menú (12 opciones, más un submenú serie de 17) + modo no interactivo con `-NoMenu` / `-SkipCompile` / `-Serve` / `-Verbose` |
| `web/PASO-A-PASO.md` | Guía de usuario en español: parte A (PC nuevo) y parte B (editar → compilar → subir) |
| `web/visor.html` | **Visor de sprites** en el navegador (`http://localhost:8000/web/visor.html`, opción 6 del menú): todas las líneas evolutivas con sus sprites animados, normal/shiny, las 12 acciones (clic en una ficha), filtro por región y "solo con fallos". Lee los sprites uno a uno de `tools/sdcard/mons` (índice `web/mons.json`) o de una carpeta elegida, y valida cada TPK2 como `PmdMon::load()`. Los datos vienen de `web/dex.json` |
| `web/bundle.js` | Acceso a los sprites común a `index.html` y `visor.html`: `loadMonsIndex()`, `fetchMon()`, `fetchMons()` |

`build_web.ps1` cubre: compilar (con barra de progreso calibrada por el recuento
de líneas del último build, guardado en `build\.build_web_lines`), subir, consola
serie, preparar los binarios del instalador web, arrancar el servidor local en su
propia ventana, enviar sprites, detectar y recordar el puerto COM
(`build\.port`), alternar el modo test de `pet.h`, instalar el toolchain y borrar
`build\`.

## Instalador web

`web/manifest.json` está en **modo multiparte**: en lugar de un binario fusionado
con esptool, ESP Web Tools flashea las cuatro partes en sus offsets.

| Archivo | Offset |
|---|---|
| `web/firmware/bootloader.bin` | `0x0` |
| `web/firmware/partitions.bin` | `0x8000` |
| `web/firmware/boot_app0.bin` | `0xe000` |
| `web/firmware/app.bin` | `0x10000` |

Los genera `build_web.ps1` (opción 5 del menú) copiándolos de
`build/esp32.esp32.esp32s3/`. `boot_app0.bin` no siempre lo deja ahí arduino-cli;
si falta, el script lo busca en el core ESP32 instalado.

El nombre `app.bin` es deliberado y **no** debe volver a ser `tamapoke.bin`: ese
nombre lo usaba el binario *fusionado* del flujo antiguo, y flashearlo por error
en `0x10000` deja la placa sin arrancar. `web/firmware/tamapoke.bin` sigue en el
repo pero ya no se usa.

En Linux/macOS, `tools/build_web.sh` mantiene el flujo antiguo (fusiona con
esptool en un único `tamapoke.bin` a `0x0` y reconstruye el índice `web/mons.json`), así
que **es incompatible con el manifest actual**: si se usa, hay que revertir
`manifest.json` a una sola parte.

El servidor local necesita contexto seguro (Web Serial no existe en `file://`) y
tiene que servir la carpeta **del proyecto**, no solo `web/`: la web descarga los
sprites de `tools/sdcard/mons/` (opción 6 del menú; abre `http://localhost:8000/web/`):

```bash
python3 -m http.server 8000 --bind 127.0.0.1   # desde la raiz del repo
```

**Sprites en la web (nov 2026):** ya no hay paquete único `web/sprites.pak` (137 MB:
GitHub rechaza archivos de más de 100 MB). `web/mons.json` (lo genera
`tools/pack_bundle.py`; la opción 6 lo regenera) lista nombre y tamaño de cada archivo
de `tools/sdcard/mons/`, que **sí van en el repositorio** (987 archivos, el mayor
~0,8 MB). La web pide `LS` a la placa y descarga y envía **uno a uno solo los que
falten**. En GitHub Pages hay que publicar desde la **raíz** del repo (no desde `/web`)
y el instalador queda en `https://<usuario>.github.io/<repo>/web/`.

## Mapa del código

| Archivo | Contenido |
|---|---|
| `TamaPoke.ino` (~2350 l.) | `setup()`/`loop()`, render de todas las pantallas (`render*()`), gestos, consola serie, minijuego de la pokéball, saco de entrenamiento |
| `pet.h` / `pet.cpp` | Clase `Pet`: stats, tick de juego, evolución, ciclo de vida, racha/vínculo/medallas, persistencia NVS |
| `sdmon.h` / `sdmon.cpp` | Carga sprites TPK2 (PMD) de la SD a PSRAM, miniaturas TPTH, recepción de archivos por USB (protocolo PUT con ACK por bloque) |
| `rtcbat.h` / `rtcbat.cpp` | RTC PCF85063 + PMU AXP2101 (batería, brillo, botón PWR) — ver sección propia |
| `audio.h` / `audio.cpp` | ES8311 + I2S, sintetizador de tonos tipo Game Boy en tarea aparte |
| `i18n.h` / `i18n.cpp` | Tablas de strings: ES (por defecto en instalación nueva y tras `WIPE`, `LANG_DEFAULT`), EN, FR, DE, IT, PT |
| `pin_config.h` | Pines oficiales de la placa |
| `dex.h` | **GENERADO** por `tools/gen_dex.py` — `DEX_TBL[DEX_COUNT+1]`, `DEX_EVO[]`, tablas por generación |
| `species.h` | **GENERADO** por `tools/sprites.py` — sprites fallback e iconos UI |
| `web/` | Instalador de navegador (ESP Web Tools + Web Serial) |
| `tools/` | Pipeline Python (ver abajo) |

Los sprites **no** están en el firmware: viven en la microSD como `/mons/pNNN.bin`
y `/mons/psNNN.bin` (shiny), ~140 MB en formato TPK2 para los 493, más
`/mons/thumbs.bin` (miniaturas, ~530 KB). Los guardados de la Pokédex van en
`/tamapoke/box.bin` (ver abajo).

## Batería (`rtcbat.cpp`) — leer antes de tocarla

Celda real de la placa: **LiPo 1S de 3000 mAh** con conector JST 1.25. Constantes
en `rtcbat.h`:

```c
#define BAT_CAPACITY_MAH 3000   // capacidad de la celda
#define BAT_DRAIN_MA 92         // consumo medio -> autonomia estimada
#define BAT_CHARGE_MA_EFF 760   // corriente util de carga -> ritmo del % al cargar
```

Los tres están **medidos**, no supuestos (sept 2026): ciclo de descarga de 23 h
del 100 % al 28 % → 92 mA de media (~60 mA en reposo con la pantalla atenuada,
~115 mA en uso); carga del 28 % al 100 % en 2 h 51 min → 760 mA. Da ~32 h de
autonomía y ~3 h de carga completa. Apagado con pulsación larga del PWR no
consume nada apreciable (solo RTC + PMU).

Tres cosas que costaron encontrar y conviene no deshacer:

1. **Los ADC del AXP2101 arrancan apagados.** Sin `enableBattDetection()` +
   `enableBattVoltageMeasure()` en `batBegin()`, `getBatteryPercent()` devuelve
   `-1` o valores congelados de forma intermitente.
2. **La corriente de carga por defecto (~200 mA) es ridícula para 3000 mAh** —
   más de 15 h por recarga, daba la sensación de "no carga". Se fija a 1000 mA
   con `setChargerConstantCurr()`. Ojo: en el AXP2101 el método para habilitar la
   carga es `enableCellbatteryCharge()`; `enableCharge()` **no existe** y no
   compila.
3. **Mientras carga, la tensión no sirve para estimar capacidad.** La corriente
   sube la tensión en bornes (`V_medida = V_celda + I × R_int`) y ese
   sobrevoltaje varía de forma continua al decaer la corriente en fase CV, así
   que ningún offset fijo acierta: se probó restar 120 mV, y luego escalarlo por
   tensión y por fase de carga, y en ambos casos el porcentaje pegaba un salto al
   enchufar o desenchufar. La solución que **sí** funciona: al enchufar se
   congela el último porcentaje medido en reposo y se suma carga **por tiempo**
   (`BAT_CHARGE_MA_EFF` sobre `BAT_CAPACITY_MAH`); al desenchufar se vuelve a
   medir por tensión. El 100 % solo se declara cuando el chip reporta fase
   `DONE`. `BAT_CHARGE_IR_MV` sigue definido pero ya no se usa.

Sin lectura en reposo previa (reinicio con el cable puesto) cae en la estimación
por tensión, que quedará inflada hasta el primer desenchufe.

Diagnóstico: comando serie **`BAT`** → `mv`, batería conectada, medidor interno,
porcentaje en uso, si carga y **fase** (`CC` / `CV` / `llena` / `parada`). La
fase es el dato clave. La curva tensión→% está en `pctFromMillivolts()`
(4150 mV = 100 %, 3300 mV = 0 %).

La UI lo muestra en dos sitios: icono + porcentaje en la cabecera
(`drawBattery()`) y una **pantalla propia a la izquierda de la principal**
(`renderCardBattery()`, bandera `batteryOpen`), con porcentaje grande, voltios y
tiempo restante de carga o de autonomía. Se llega deslizando a la derecha; se
sale deslizando a la izquierda, tocando o con un gesto vertical.

## Pokédex de varias generaciones (no upstream)

`DEX_COUNT` (493) y `DEX_MAX_GEN` (4) salen de `dex.h`; nada en el firmware lleva
"151" escrito a mano. Los bitmaps de la Pokédex miden `DEX_BITMAP_BYTES`; los blobs
antiguos de NVS (19 bytes) se leen tal cual, así que **una partida de la versión
de 151 se conserva** al actualizar.

- **Región de los huevos** (`Pet::eggGen`, NVS `egen`): 0 = todas, 1..4 = solo esa.
  **Se elige con cada huevo nuevo**: `newEgg()` activa `eggGenPick` (NVS `egpk`,
  salvo en la primera partida, que usa la elección de inicial) y `render()` muestra
  `renderEggGenSelect()`: "Región del huevo" con 5 filas (TODAS + regiones), cada
  una con sus registrados; la última elegida sale resaltada. `chooseEggGen()` fija
  la región, sortea la especie y pone el huevo a cero. Mientras se elige, el huevo
  no eclosiona (ni `tick()` ni `syncClock()`) y los deslizamientos están bloqueados.
  Ya no está en ajustes ni existe el diálogo de cambio de región con compañero.
  Consola: `GEN [n]` (si hay huevo, lo re-sortea).
- **Qué sale del huevo** (`isEggCandidate`): especies de las regiones activas que
  sean la primera de su línea. Única excepción: si su preevolución es un **bebé**
  (`DEXF_BABY`) de una región no activa, cuentan como primeras (en "solo Kanto" salen
  Pikachu, Clefairy, Electabuzz, Snorlax… como en la versión de 151). Las
  evoluciones de Pokémon de otra región (Slowking, Crobat, Steelix en Johto;
  Magnezone, Togekiss, Gallade en Sinnoh…) **nunca salen de huevo**: solo se
  consiguen evolucionando. Su rareza `raro` en `dex_data.py` queda sin efecto.
- **Evoluciones** (`evoOptions`): `DEX_TBL[d].evoFirst/evoCount` apuntan a
  `DEX_EVO[]`. Con varias ramas **elige el jugador**: el diálogo de evolucionar
  (`choiceKind == 1` con `evoN > 1`) se dibuja con `drawEvoPicker()`: selector
  `< SLOWKING >` con miniatura, posición y "NUEVO" si falta en la Pokédex (tocar a
  cada lado cambia; arranca en una no registrada), más EVOLUCIONAR y Mantener.
  `Pet::evoChoices()` da las ramas disponibles ya y `evolve(target)` usa la elegida;
  `evolve()` sin argumento sortea prefiriendo las no registradas
  (Eevee ×7, Tyrogue, Wurmple, Gloom, Poliwhirl, Slowpoke, Kirlia, Snorunt,
  Clamperl, Burmy, Nincada). **No dependen de la región de los huevos**: en "solo
  Kanto" Golbat evoluciona a Crobat y Eevee a cualquiera de sus 7, porque
  evolucionar es la forma de conseguir esas especies. La región solo decide qué sale
  del huevo. (`DEXF_BABY` queda en la tabla, sin uso.)
- **Inicial de la primera partida** (o tras `WIPE`): la pantalla de elección
  muestra los 3 iniciales de una región y, debajo, un selector `< KANTO >` (tocar a
  cada lado cambia de región, variable `starterGen` en RAM): se puede empezar con
  cualquiera de los 12. Mientras se elige (`starterPick`), **el huevo no eclosiona**
  ni en vivo (`tick()`) ni offline (`syncClock()`); al elegir, `chooseStarter()`
  pone `ageMinutes` y los toques a cero. Antes eclosionaba a los 3 min con el
  sorteo provisional (que incluía Pikachu y Eevee) y la pantalla de elección seguía
  saliendo sin efecto. `hatch()` también limpia `starterPick` (comando `HATCH`).
- **Galería con filtro** (`galleryGen`, en RAM): `TODAS` (la Pokédex entera seguida,
  31 páginas) o una región sola. El pie `< JOHTO 3/7 >` cambia de filtro tocando a
  la izquierda o a la derecha (TODAS → KANTO → … → SINNOH → TODAS). Las páginas se
  pasan con las **flechas ◀ ▶** a los lados de la rejilla (`drawGalArrow`, atenuadas
  en los extremos) y se **cierra tocando arriba** (cabecera, `y < GAL_TOP_Y`, con
  un `^` de pista). En la rejilla ya no se desliza; en la ficha de detalle, tocar
  o deslizar vuelve a la rejilla. La cabecera cuenta los registrados del filtro
  (`registeredInGen`). La primera vez abre en la región de los huevos; después
  recuerda el último filtro hasta reiniciar la placa.

### Niveles de evolución de las gens 2-4

TamaPoke solo evoluciona por nivel, así que `tools/dex_import.py` convierte:
nivel real si lo hay; bebés por amistad/objeto → 15; piedra → 30; intercambio → 40;
amistad, movimiento, lugar... → 35; las ramas comparten nivel (el ajustado a mano de
gen 1 si una rama es la original: Gloom a 36 también para Bellossom); y cada paso de
una línea va al menos 5 niveles después del anterior. Los 151 conservan sus datos
ajustados a mano de `tools/dex_gen1.py` (comprobado: salen idénticos en `dex.h`).
Retoques puntuales: `LEVEL_OVERRIDE` y `RARITY_OVERRIDE` en `dex_import.py`.

## Guardar Pokémon en la Pokédex (no upstream)

Cambio de diseño sobre el original: **despedirse ya no hace desaparecer al
Pokémon**, lo retira a la Pokédex y se puede recuperar.

- **Un hueco por especie**: el número de dex ES el hueco, así que la Pokédex hace
  de caja de 493 sitios. La ficha (`struct StoredPet` en `pet.h`, 32 bytes) va en
  la **SD**, en `/tamapoke/box.bin`: hueco fijo de 64 bytes por especie
  (`'B','X'`, dex, ficha), escrito con `sdBoxWrite()`/`sdBoxRead()` en `sdmon.cpp`.
  Se movió de NVS porque la partición NVS mide 20 KB y con 493 fichas no cabía. Sin
  SD (o si falla la escritura) cae a NVS con la clave `p<dex>` como antes, y
  `Pet::migrateBox()` la pasa a la SD en el siguiente arranque con tarjeta (también
  migra las de la versión anterior; lo anuncia por serie). Si existe en NVS, esa
  manda sobre la SD. El bitmap `dexStored` marca cuáles hay (`dexst` en NVS).
  `box.bin` está fuera de `/mons` para que recopiar los sprites no la toque:
  **no borrarla al rehacer la SD**.
- Se conserva lo que hace único al individuo: edad, genes, entrenamiento,
  vínculo, medallas, apodo, peso, descuidos y shiny. Las necesidades no: al
  invocarlo **vuelve descansado**.
- **Diálogo de fin de ciclo con tres opciones**: *Guardar* (dorado,
  `startFarewell()` → guarda y bendice el huevo), *Quedaros juntos* (verde) y
  *Dejarlo marchar* (rojo, `letGo()` → no guarda pero **también bendice**). La
  pulsación larga sobre la criatura sigue siendo `release()`, neutro y sin
  bendición. `drawChoiceDialog()` crece a 250 px de alto solo en esta variante
  (constantes `DLG3_*`).
- **Aviso antes de sobrescribir**: si ya hay uno de esa especie guardado, sale un
  segundo diálogo (`choiceKind == 3`). Vale tanto al guardar como al invocar
  teniendo compañero. Por consola no hay diálogo posible, así que `BYE` avisa y
  exige **`BYE FORCE`**.
- **Invocar** desde la galería: los guardados llevan un punto de color en la
  rejilla, y su ficha muestra apodo, nivel, vínculo, ATK/DEF/VEL y descuidos
  (`Pet::storedAtk()` y compañía) más un botón INVOCAR. Si tenías compañero, se
  guarda solo antes del relevo.
- `ceremonyStored` (transitorio, no se persiste) distingue el mensaje de la
  ceremonia: *"Hasta pronto"* si ESTE ejemplar queda guardado, *"Hasta siempre"*
  si se marcha. No se usa `isStored()` porque podrías tener otro de su especie
  guardado de antes.

## Pipeline de assets (`tools/`)

- `dex_gen1.py` / `dex_stats_gen1.py` — los 151 **ajustados a mano** (niveles,
  nombres, colores, rarezas, stats). Antes eran `dex_data.py` / `dex_stats.py`.
- `dex_import.py` — mezcla lo anterior con PokéAPI hasta `MAX_GEN` (4) y escribe
  `dex_data.py` y `dex_stats.py` (**GENERADOS**: especies con gen, preevolución,
  bebé, rareza y lista de evoluciones). Cachea los CSV en `tools/pokeapi_cache/`.
- `gen_dex.py` — emite `dex.h` desde `dex_data.py`, y `web/dex.json` para el visor.
  **Nunca editar `dex.h` a mano.**
- `sprites.py` — taller de sprites primitivos; emite `species.h`.
- `pack_pmd.py` — descarga y empaqueta sprites PMD → `tools/sdcard/mons/`. Acepta
  rangos (`152-493`) y `--skip` para no rehacer los que ya estén. En el PC baja
  despacio (~15 s por archivo).
- `make_thumbs.py` — miniaturas del Pokédex → `thumbs.bin` (offset 0 = sin
  miniatura: la galería pinta el número).
- `send_sd.py` — envía la SD por USB a la placa. `--missing` manda solo lo que falte
  o haya cambiado (usa `LS`); la opción 8 del menú ya lo usa. `--info` muestra el
  estado de la tarjeta (`SDINFO`). Con ~1000 archivos es más rápido copiar
  `tools/sdcard/mons` a `/mons` de la tarjeta con un lector.

### Carga por USB (protocolo PUT) — lo que costó que funcionara

`PUT mons/<nombre> <bytes>` → `OK` → bloques de 2 KB, cada uno confirmado con `#`
→ `DONE`. Si falla, la placa manda `SD: <motivo>` y luego `ERR` (los clientes
viejos ignoran la primera línea). Motivos: `no hay microSD montada`, `tarjeta
llena`, `no se pudo crear el archivo`, `fallo al escribir en la tarjeta`, `el PC
dejo de mandar datos`, `tamano invalido`.

1. **Desincronización en cascada.** Si el PC abandona un archivo a medias, la placa
   sigue esperando el resto y lee el siguiente `PUT` como datos (responde `#`), y
   desde ahí falla todo. `send_sd.py` y la web esperan 15 s por bloque, y tras
   cualquier fallo **resincronizan** (dejan que la placa se rinda: 5 s sin datos →
   `ERR`; vacían la entrada) y reintentan ese archivo 2 veces.
2. **Recargar el sprite tras cada archivo** frenaba la carga (121 KB leídos de la SD
   entre archivo y archivo). Ahora `ensureMon()` y las miniaturas esperan a que
   lleven `SD_QUIET_MS` (3 s) sin llegar archivos (`sdTransferActive()`); un
   `thumbs.bin` nuevo se recarga solo (`sdThumbsDirty`), sin reiniciar.
3. **Si falla la escritura** la placa sigue leyendo y confirmando hasta el final del
   archivo (para no desincronizar), borra el archivo a medias y responde `ERR`.
   Antes ignoraba el resultado de `f.write()` y daba por bueno un archivo truncado.
4. **Tarjeta metida con la placa encendida**: `PUT`, `LS` y `SDINFO` reintentan
   montarla (`sdEnsureMounted()`).
5. Los clientes **paran** (en vez de fallar 987 archivos durante horas) si no hay
   tarjeta, si está llena o tras 3 archivos seguidos rechazados.
6. `LS` y `SDINFO` suben temporalmente `setTxTimeoutMs` a 500 ms: con el 0 de
   siempre se perdía casi todo el listado.

**Añadir más generaciones** cuando SpriteCollab las complete (sept 2026: faltaban 45
de la gen 5 en adelante, p. ej. Tranquill, Blitzle, Rolycoly, las Paradoja):
`python tools/dex_import.py --gen N` (o sube `MAX_GEN`) → `python tools/gen_dex.py`
→ `python tools/pack_pmd.py --skip` (avisa de los que fallen) →
`python tools/make_thumbs.py` → cargar la SD → compilar. Nombres de región e
iniciales hasta la gen 9 ya están en `dex_import.py`. Revisar que los nombres
ASCII quepan (la galería usa 13 caracteres a tamaño 3). Si quedan huecos sin
sprite habría que excluirlos de los huevos: hoy no hay mecanismo para eso.
- `pack_bundle.py` — índice de sprites para la web → `web/mons.json` (ya no genera
  el paquete único `sprites.pak`). Ejecutarlo tras cambiar sprites.

## Balance ajustado respecto al original

Todo en `pet.h`, con el valor de upstream anotado al lado:

| Constante | Original | Aquí | Efecto |
|---|---|---|---|
| `MINUTES_PER_LEVEL` | 60 | **30** | Un nivel cada media hora |
| `FAREWELL_AGE_MIN` | 3 días | **0** | Se puede guardar en cuanto es forma final |
| `FAR_DECLINE_MIN` | 1440 | **0** | "Quedaros juntos" no vuelve a preguntar en la pantalla principal |
| `EGG_LEG_PCT` | 3 % | **6 %** | Legendarios en huevo normal |
| `EGG_LEG_PCT_BLESSED` | 10 % | **20 %** | Legendarios tras guardar/despedir |
| `EGG_LEG_MIN_REG` | 25 | 25 | Sin cambios |
| `HATCH_BOND` | 0 | 0 | Sin cambios |
| `BOND_GOOD_MIN` | — | **15** | Nuevo: +1 de vínculo por cada 15 min con las 4 barras > 40 |

`BOND_GOOD_MIN` es una vía de vínculo nueva: un día entero de buen cuidado da 96
puntos, así que se llena en ~1 día. No pasa por `addBond()` a propósito, porque
el tope diario de 8 existe para que no se farmee a base de caricias, y esto se
gana manteniéndolo bien. Un descuido reinicia el contador.

Los porcentajes de rareza y shiny del huevo también se sacaron de `pet.cpp` a
constantes en `pet.h` (`EGG_RARE_PCT`, `EGG_SHINY_ODDS` y compañía).

Otros arreglos sobre upstream: `farDeclinedAge` y `evoDeclinedLv` **se persisten**
ahora en NVS (`fardn` / `evodn`) y se limpian al eclosionar — antes cualquier
reinicio olvidaba el aplazamiento y el botón dorado reaparecía.

## Dónde tocar qué

- **Balance del juego** → constantes al inicio de `pet.h` y lógica en `pet.cpp`.
- **UI / pantallas** → funciones `render*()` en `TamaPoke.ino`.
- **Textos** → `i18n.cpp` (hay que añadir la cadena en los 6 idiomas).
- **Datos de especies** → `tools/dex_data.py` + regenerar `dex.h`.

## Depuración

Consola serie a **115200** (opción 4 del menú, o
`arduino-cli monitor -p <PUERTO> -c baudrate=115200`): `STATS`, `SPEC <dex>`,
`LVL <n>`, `HATCH`, `SHINY`, `NICK <x>`, `BYE`, `RUN`, `ABANDON`, `WIPE` (reset de
fábrica), `BEEP`, `REG`, `EGGS` (simula 20 huevos), `GAL`, `CAREDAY`,
`TIME <epoch>`, `RTCSET <epoch>`, `HEALTH`, `BAT`, `LS`, `SDINFO`, `PUT`, `GEN [n]`.

Añadidos en este repo: **`BAT`** (diagnóstico de batería), **`FILLDEX`** /
`FILLDEX SHINY` / `FILLDEX CLEAR` (registrar la Pokédex entera de golpe, para
pruebas), **`GEN [n]`** (región de los huevos: 0 todas, 1-4) y
**`BYE FORCE`** (guardar sustituyendo al que ya hubiera de esa especie).

**`HELP`** (o `?` / `MENU`) imprime el menú completo con descripciones; también se
anuncia al arrancar. Los comandos **no distinguen mayúsculas** (los argumentos de
`NICK` sí conservan las suyas), y uno desconocido responde en vez de callar.
`SPEC`, `LVL` y `SHINY` llaman a `pet.forceSave()`: sin eso, un reinicio —abrir el
puerto con DTR/RTS reinicia la placa— revertía el cambio.

El menú de `TamaPoke.bat` (opción 4) ofrece estos comandos como submenú de 17
entradas; abre el puerto con `System.IO.Ports` y **DTR/RTS a false** para no
reiniciar la placa.

`LVL <n>` evita recompilar solo para ver un nivel alto.

Para probar rápido, bajar `PET_TICK_MS` (60000 = 1 min de juego) o
`MINUTES_PER_LEVEL` en `pet.h` — la opción 10 del menú alterna entre 1 (test) y
30 (normal).

## Estado local del repo — ojo

1. `MINUTES_PER_LEVEL` está en **30**, que aquí es el valor "normal". La opción 10
   del menú lo alterna entre 1 (test) y 30, y `build_web.ps1` avisa en amarillo
   por debajo de 30.
2. **Sobra basura**: `pet - copia.h` (respaldo del original, no lo incluye nadie),
   la subcarpeta `TamaPoke/` con un `.ino` duplicado (fue un intento de arreglar
   el nombre del sketch, innecesario desde que la carpeta raíz se llama
   `TamaPoke`) y `web/firmware/tamapoke.bin` (binario fusionado del flujo
   antiguo). Se pueden borrar los tres.
3. `BAT_CHARGE_IR_MV` en `rtcbat.cpp` quedó definido pero **sin usar** tras pasar
   al método por tiempo. Se deja por si hubiera que volver atrás.
4. `arduino-cli` y `arduino-cli.exe` (~76 MB juntos) están versionados en la raíz.
5. `web/sprites.pak` (antiguo paquete único) ya no se usa y está en `.gitignore`.
6. `backup_antes_gen1-4/` guarda los archivos tal como estaban antes de ampliar a
   las gens 1-4 (código, `tools/`, `thumbs.bin`, `manifest.json`) y
   `mons_gen2-4.tgz` (los sprites 155-493 ya empaquetados). Se puede borrar
   cuando la versión nueva esté probada en la placa.
7. El de los 151 quedó en `backup_antes_gen1-4/sprites_151.pak` (ignorado por git).
   `web/index.html` pide `LS` a la placa antes de enviar y solo descarga y manda lo
   que falte o haya cambiado de tamaño.
8. El **instalador web quedó en segundo plano**: el flujo de trabajo real es
   compilar y subir con `TamaPoke.bat`. El manifest multiparte funciona pero no
   está probado de punta a punta (quedó pendiente un `Failed to download
   manifest` que probablemente fuera el servidor sirviendo otra carpeta).

#include "sdmon.h"
#include "pin_config.h"
#include <FS.h>
#include <SD_MMC.h>

bool sdReady = false;
bool sdDirty = false;
uint32_t sdLastPut = 0;
bool sdThumbsDirty = false;
SdThumbs thumbs;

bool PmdMon::load(uint16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[28];
  snprintf(path, sizeof(path), "/mons/p%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f && shiny) {  // sin shiny PMD: usa el normal
    snprintf(path, sizeof(path), "/mons/p%03u.bin", dexNum);
    f = SD_MMC.open(path, FILE_READ);
  }
  if (!f) return false;

  uint32_t size = f.size();
  if (size < 7 || size > 3UL * 1024 * 1024) { f.close(); return false; }
  blob = (uint8_t *)ps_malloc(size);
  if (!blob || f.read(blob, size) != size || memcmp(blob, "TPK2", 4) != 0) {
    if (blob) { free(blob); blob = nullptr; }
    f.close();
    return false;
  }
  f.close();

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) { unload(); return false; }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *p = blob + 7 + palCount * 2;
  const uint8_t *end = blob + size;
  for (uint8_t i = 0; i < nActs && p + 4 <= end; i++) {
    uint8_t id = p[0], w = p[1], h = p[2], nf = p[3];
    p += 4;
    if (id >= PMD_NACTS || nf > 24) { unload(); return false; }
    // valida que ms[] y los datos del frame caben en el blob (archivo truncado)
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (w == 0 || h == 0 || nf == 0 || p + bytes > end) { unload(); return false; }
    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) {
      a.ms[k] = p[0] | (p[1] << 8);
      p += 2;
    }
    a.data = p;
    p += (uint32_t)w * h * nf;
    // fila mas baja con contenido en cualquier frame: anclar por los pies
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++)
          if (fr[r * w + c] != 0xFF) any = true;
        if (any) { if (r + 1 > base) base = r + 1; break; }
      }
    }
    a.base = base;
  }
  loaded = true;
  Serial.printf("cargado %s (%u KB)\n", path, size / 1024);
  return true;
}

void PmdMon::unload() {
  if (blob) {
    free(blob);
    blob = nullptr;
  }
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
  loaded = false;
}

bool SdThumbs::load() {
  // recarga (llego un thumbs.bin nuevo por USB): libera el anterior
  loaded = false;
  count = 0;
  if (data) { free(data); data = nullptr; }
  if (!sdReady) return false;
  File f = SD_MMC.open("/mons/thumbs.bin", FILE_READ);
  if (!f) {
    Serial.println("sin thumbs.bin (galeria sin miniaturas)");
    return false;
  }
  uint32_t size = f.size();
  data = (uint8_t *)ps_malloc(size);
  if (!data || f.read(data, size) != size || memcmp(data, "TPTH", 4) != 0) {
    Serial.println("thumbs.bin invalido");
    if (data) { free(data); data = nullptr; }
    f.close();
    return false;
  }
  f.close();
  memcpy(&count, data + 4, 2);
  loaded = true;
  Serial.printf("miniaturas cargadas: %u (%u KB)\n", count, size / 1024);
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  if (off == 0) return nullptr;  // sin miniatura (especie sin sprite en la SD)
  return data + off;
}

bool sdBegin() {
  SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
  sdReady = SD_MMC.begin("/sdcard", true /* modo 1-bit */, true /* formatea si no monta */);
  if (sdReady) {
    Serial.printf("SD montada: %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL));
    SD_MMC.mkdir("/mons");
    SD_MMC.mkdir("/tamapoke");
  } else {
    Serial.println("SD no detectada (el juego usa los sprites de flash)");
  }
  return sdReady;
}

// ---------------------------------------------------------------------------
// Caja de guardados en la SD (ver sdmon.h)
// ---------------------------------------------------------------------------

bool sdBoxWrite(uint16_t dex, const void *data, size_t len) {
  if (!sdReady || dex == 0 || len + 4 > BOX_SLOT) return false;
  if (!SD_MMC.exists(BOX_PATH)) {        // "r+" no crea: se crea vacio antes
    File c = SD_MMC.open(BOX_PATH, FILE_WRITE);
    if (!c) return false;
    c.close();
  }
  File f = SD_MMC.open(BOX_PATH, "r+");
  if (!f) return false;
  uint8_t slot[BOX_SLOT] = { 0 };
  slot[0] = 'B';
  slot[1] = 'X';
  slot[2] = dex & 0xFF;
  slot[3] = dex >> 8;
  memcpy(slot + 4, data, len);
  uint32_t pos = (uint32_t)(dex - 1) * BOX_SLOT;
  // si el archivo es mas corto, se rellena con huecos vacios hasta la posicion
  // (no se confia en que seek() mas alla del final deje ceros)
  bool ok = true;
  uint32_t sz = f.size();
  if (sz < pos) {
    uint8_t zero[BOX_SLOT] = { 0 };
    uint32_t need = pos - sz;
    ok = f.seek(sz);
    while (ok && need) {
      size_t n = need > BOX_SLOT ? BOX_SLOT : need;
      ok = f.write(zero, n) == n;
      need -= n;
    }
  }
  ok = ok && f.seek(pos) && f.write(slot, BOX_SLOT) == BOX_SLOT;
  f.close();
  if (!ok) Serial.printf("caja: no pude escribir #%u en la SD\n", dex);
  return ok;
}

bool sdBoxRead(uint16_t dex, void *data, size_t len) {
  if (!sdReady || dex == 0 || len + 4 > BOX_SLOT) return false;
  File f = SD_MMC.open(BOX_PATH, FILE_READ);
  if (!f) return false;
  uint8_t slot[BOX_SLOT];
  uint32_t pos = (uint32_t)(dex - 1) * BOX_SLOT;
  bool ok = f.size() >= pos + BOX_SLOT && f.seek(pos) && f.read(slot, BOX_SLOT) == BOX_SLOT;
  f.close();
  if (!ok || slot[0] != 'B' || slot[1] != 'X' || (slot[2] | (slot[3] << 8)) != dex) return false;
  memcpy(data, slot + 4, len);
  return true;
}

bool SdMon::load(uint16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[24];
  snprintf(path, sizeof(path), "/mons/%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f && shiny) {  // sin variante shiny: usa la normal
    snprintf(path, sizeof(path), "/mons/%03u.bin", dexNum);
    f = SD_MMC.open(path, FILE_READ);
  }
  if (!f) {
    Serial.printf("no existe %s\n", path);
    return false;
  }

  char magic[4];
  uint16_t header[4];
  if (f.read((uint8_t *)magic, 4) != 4 || memcmp(magic, "TPK1", 4) != 0 ||
      f.read((uint8_t *)header, 8) != 8) {
    f.close();
    return false;
  }
  w = header[0];
  h = header[1];
  frames = header[2];
  frameMs = header[3];
  // acota dimensiones: evita size desbordado o absurdo con archivo corrupto
  if (f.read((uint8_t *)&palCount, 2) != 2 || palCount > 256 ||
      w == 0 || w > 256 || h == 0 || h > 256 || frames == 0 || frames > 64) {
    f.close();
    return false;
  }
  if (f.read((uint8_t *)pal, palCount * 2) != palCount * 2) {
    f.close();
    return false;
  }

  uint32_t size = (uint32_t)w * h * frames;
  data = (uint8_t *)ps_malloc(size);
  if (!data) {
    Serial.println("sin PSRAM para el sprite");
    f.close();
    return false;
  }
  uint32_t got = f.read(data, size);
  f.close();
  if (got != size) {
    Serial.printf("%s truncado (%u de %u)\n", path, got, size);
    unload();
    return false;
  }

  // zoom entero para que el bicho mida ~200 px de alto en pantalla
  scale = 200 / h;
  if (scale < 2) scale = 2;
  if (scale > 5) scale = 5;

  Serial.printf("cargado %s: %ux%u x%u frames @%ums, escala %u\n",
                path, w, h, frames, frameMs, scale);
  loaded = true;
  return true;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// Protocolo de carga por USB (para llenar la SD sin sacarla de la placa):
//   PUT <ruta> <bytes>\n  + datos crudos   -> "OK" ... "DONE"
//   LS\n                                   -> listado de /mons
// Usar con tools/send_sd.py
// ---------------------------------------------------------------------------

// La placa responde a cada fallo con una linea "SD: <motivo>" ANTES del "ERR",
// para que send_sd.py / la web puedan decir por que (los clientes antiguos solo
// miran el "ERR" y la ignoran).
static void sdFail(const char *why) {
  Serial.printf("SD: %s\n", why);
  Serial.println("ERR");
}

// Si la placa arranco sin tarjeta (o no la pudo leer), vuelve a intentarlo: asi
// se puede meter la microSD con la placa encendida y cargar sin reiniciar.
static bool sdEnsureMounted() {
  if (sdReady) return true;
  SD_MMC.end();
  if (sdBegin()) {
    thumbs.load();
    sdDirty = true;
  }
  return sdReady;
}

bool sdSerialCommand(const String &line) {
  if (line.startsWith("PUT ")) {
    int sp = line.lastIndexOf(' ');
    String path = line.substring(4, sp);
    uint32_t size = line.substring(sp + 1).toInt();
    if (size == 0 || size > 4 * 1024 * 1024) {
      sdFail("tamano invalido");
      return true;
    }
    if (!sdEnsureMounted()) {
      sdFail("no hay microSD montada (metida? en FAT32?)");
      return true;
    }
    if (!path.startsWith("/")) path = "/" + path;
    if (path.startsWith("/mons/")) SD_MMC.mkdir("/mons");
    if (SD_MMC.totalBytes() - SD_MMC.usedBytes() < (uint64_t)size + 64 * 1024) {
      sdFail("tarjeta llena");
      return true;
    }
    File f = SD_MMC.open(path, FILE_WRITE);
    if (!f) {
      sdFail("no se pudo crear el archivo");
      return true;
    }
    Serial.println("OK");
    static uint8_t buf[2048];
    uint32_t remaining = size;
    bool writeOk = true;
    Serial.setTimeout(5000);
    while (remaining > 0) {
      size_t want = remaining > sizeof(buf) ? sizeof(buf) : remaining;
      size_t n = Serial.readBytes(buf, want);
      if (n == 0) break;  // timeout: el PC dejo de mandar
      // si la escritura falla se sigue leyendo (y confirmando) hasta el final
      // del archivo, para que PC y placa no se desincronicen; luego ERR
      if (writeOk && f.write(buf, n) != n) writeOk = false;
      remaining -= n;
      Serial.println("#");  // ack: listo para el siguiente bloque
    }
    f.close();
    Serial.setTimeout(1000);
    sdLastPut = millis();
    if (remaining > 0) {
      sdFail("el PC dejo de mandar datos");
    } else if (!writeOk) {
      SD_MMC.remove(path);  // no dejar un archivo a medias
      sdFail("fallo al escribir en la tarjeta");
    } else {
      sdDirty = true;
      if (path.endsWith("thumbs.bin")) sdThumbsDirty = true;
      Serial.println("DONE");
    }
    return true;
  } else if (line == "SDINFO") {
    // estado de la tarjeta, para diagnosticar antes de cargar
    Serial.setTxTimeoutMs(500);
    sdEnsureMounted();
    if (!sdReady) {
      Serial.println("SD: no hay microSD montada (metida? en FAT32?)");
    } else {
      uint8_t t = SD_MMC.cardType();
      const char *tn = t == CARD_MMC ? "MMC" : t == CARD_SD ? "SD" : t == CARD_SDHC ? "SDHC" : "?";
      uint32_t files = 0;
      File dir = SD_MMC.open("/mons");
      if (dir) {
        File e;
        while ((e = dir.openNextFile())) { files++; e.close(); }
        dir.close();
      }
      Serial.printf("SD: montada %s, %llu MB, libres %llu MB, /mons con %u archivos\n", tn,
                    SD_MMC.cardSize() / (1024ULL * 1024ULL),
                    (SD_MMC.totalBytes() - SD_MMC.usedBytes()) / (1024ULL * 1024ULL), files);
      Serial.printf("SD: miniaturas cargadas: %u\n", thumbs.count);
    }
    Serial.println("DONE");
    Serial.flush();
    Serial.setTxTimeoutMs(0);
    return true;
  } else if (line == "LS") {
    // El firmware usa setTxTimeoutMs(0) para no bloquearse sin monitor, pero asi
    // un listado de ~1000 lineas se descartaba casi entero y send_sd.py --missing
    // / la web creian que la tarjeta estaba vacia. Aqui SI hay alguien leyendo
    // (acaba de pedir LS): se espera a que el host vacie el bufer.
    Serial.setTxTimeoutMs(500);
    sdEnsureMounted();
    File dir = sdReady ? SD_MMC.open("/mons") : File();
    if (!sdReady) Serial.println("SD: no hay microSD montada (metida? en FAT32?)");
    if (dir) {
      File e;
      while ((e = dir.openNextFile())) {
        Serial.printf("%s %u\n", e.name(), (uint32_t)e.size());
        e.close();
      }
      dir.close();
    }
    Serial.println("DONE");
    Serial.flush();
    Serial.setTxTimeoutMs(0);
    return true;
  }
  return false;
}

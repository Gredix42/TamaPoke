#include "pet.h"
#include "dex.h"
#include "audio.h"
#include "sdmon.h"

// la ficha cabe en un hueco de la caja de la SD (4 bytes de cabecera)
static_assert(sizeof(StoredPet) <= BOX_SLOT - 4, "StoredPet no cabe en BOX_SLOT");

void Pet::begin() {
  prefs.begin("tamapoke", false);
  if (!prefs.getBool("init", false)) {
    prefs.putBool("init", true);
    newEgg();
  } else {
    load();
  }
  lastTick = millis();
}

void Pet::newEgg() {
  ceremony = CER_NONE;
  ceremonyStored = false;
  neglectTicks = 0;
  weight = 0;
  speciesId = -1;
  prevSpeciesId = -1;
  eggTarget = pickEggSpecies();  // especie oculta segun rareza y pokedex
  starterPick = (registeredCount() == 0);  // primera partida: el jugador elige inicial
  eggGenPick = !starterPick;               // si no, elige la region del huevo
  // sorteo shiny: 1/48 base, mejor con despedida y con racha/vinculo altos
  int shinyBase = (lastEnd == CER_FAREWELL ? EGG_SHINY_BLESSED : EGG_SHINY_ODDS) - careBonus();
  if (shinyBase < EGG_SHINY_BEST) shinyBase = EGG_SHINY_BEST;
  eggShiny = (random(shinyBase) == 0);
  eggTaps = 0;
  fullness = 80;
  joy = 80;
  energy = 80;
  hygiene = 100;
  poops = 0;
  ageMinutes = 0;
  careMistakes = 0;
  mistakeCooldown = 0;
  sleeping = false;
  save();
}

// progresion offline: el tiempo paso aunque estuviera apagado, pero con
// piedad — las barras bajan con suelo en 15 (vuelve hambriento, no muerto),
// sin descuidos ni escapadas en ausencia
static uint8_t dropTo(uint8_t v, uint8_t d, uint8_t fl) {
  if (v <= fl) return v;
  return (v - fl > d) ? v - d : fl;
}

void Pet::setClock(uint32_t nowEpoch) {
  lastSeenEpoch = nowEpoch;
  if (nowEpoch) save();  // persiste ya: un corte de luz no pierde la referencia
}

void Pet::syncClock(uint32_t nowEpoch) {
  uint32_t seen = prefs.getUInt("seen", 0);
  lastSeenEpoch = nowEpoch;
  if (nowEpoch == 0) return;
  uint32_t mins = (seen && nowEpoch > seen) ? (nowEpoch - seen) / 60 : 0;
  if (mins < 2 || ceremony != CER_NONE) {
    save();  // primera vez o sin tiempo que aplicar: solo persistir la hora
    return;
  }
  if (mins > 14UL * 24 * 60) mins = 14UL * 24 * 60;  // tope: 2 semanas

  for (uint32_t i = 0; i < mins; i++) {
    ageMinutes++;
    if (isEgg()) {
      // eclosiona en tu ausencia, salvo si aun no has elegido inicial
      if (ageMinutes >= 3 && !starterPick && !eggGenPick) hatch();
      continue;
    }
    if (sleeping) {  // descanso: baja lento y con suelo, igual que en vivo
      energy = clamp100(energy + 6);
      if (ageMinutes % 2 == 0) {
        fullness = dropTo(fullness, 1, 30);
        joy = dropTo(joy, 1, 35);
      }
      if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
      continue;
    }
    fullness = dropTo(fullness, 2, 15);
    energy = dropTo(energy, 1, 15);
    hygiene = dropTo(hygiene, 1, 15);
    joy = dropTo(joy, 1, 15);
  }
  if (!isEgg()) {
    if (!sleeping) {  // durmiendo no ensucia
      uint8_t p = poops + mins / 240;
      poops = p > 3 ? 3 : p;
    }
    // la evolucion NO se aplica offline: queda lista y la dispara el usuario
    // tocando al bicho cuando vuelve (para que vea la transformacion)
  }
  Serial.printf("offline: %u min aplicados (nv.%u)\n", mins, level());
  save();
}

void Pet::update(uint32_t nowMs) {
  // fin de ceremonia: la criatura se va y queda un huevo nuevo
  if (ceremony != CER_NONE && millis() > ceremonyUntil) {
    newEgg();
    return;
  }
  while (nowMs - lastTick >= PET_TICK_MS) {
    lastTick += PET_TICK_MS;
    tick();
  }
}

void Pet::tick() {
  if (ceremony != CER_NONE) return;  // el tiempo se detiene en la despedida
  ageMinutes++;

  if (isEgg()) {
    // si no lo tocas, eclosiona solo a los 3 min. NUNCA mientras se elige el
    // inicial: antes eclosionaba con el sorteo previo (a veces Eevee o Pikachu)
    // y la pantalla de eleccion seguia saliendo sin servir para nada.
    if (ageMinutes >= 3 && !starterPick && !eggGenPick) hatch();
    return;
  }

  // el sueño es descanso: la energia se recupera y las necesidades bajan MUCHO
  // mas lento que despierto y con suelo (amanece pidiendo algo de mimo, no a
  // cero, sin descuidos ni escapadas). despierto: comida -2/min, hig/joy -1/min.
  // El peso aun se quema; la racha de buen cuidado (goodTicks) queda en pausa.
  if (sleeping) {
    energy = clamp100(energy + 6);
    if (weight > 0 && ageMinutes % 3 == 0) weight--;
    if (ageMinutes % 2 == 0) {                 // ~4x mas lento que despierto
      fullness = dropTo(fullness, 1, 30);
      joy = dropTo(joy, 1, 35);
    }
    if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
    checkMedals();  // aun puede cruzar un nivel por edad mientras duerme
    if (++ticksSinceSave >= 5) pendingSave = true;
    return;
  }

  if (ageMinutes % MINUTES_PER_LEVEL == 0) sfxPlay(SFX_LEVEL);  // subio de nivel (despierto)

  fullness = clamp100(fullness - 2);
  energy = clamp100(energy - 1);
  if (fullness > 40 && poops < 3 && random(100) < 15) poops++;

  hygiene = clamp100(hygiene - 1 - 4 * poops);
  // el sobrepeso da pereza: la energia cae el doble
  if (weight > 50) energy = clamp100(energy - 1);
  if (weight > 0 && ageMinutes % 3 == 0) weight--;

  // la disciplina forja la defensa: 12 h seguidas bien cuidado = +1 DEF
  if (lowestStat() >= 40) {
    if (++goodTicks >= 720) {
      goodTicks = 0;
      if (trDef < 100) trDef++;
    }
    // El vinculo tambien se forja con el cuidado sostenido: +1 cada
    // BOND_GOOD_MIN minutos con las cuatro barras por encima de 40. Con 15,
    // un dia entero bien cuidado da 96 puntos y lo deja practicamente al
    // maximo. No pasa por addBond() a proposito: el tope diario de 8 existe
    // para que no se farmee a base de caricias, y esto no se farmea, se gana
    // manteniendolo bien.
    if (++bondTicks >= BOND_GOOD_MIN) {
      bondTicks = 0;
      bond = clamp100(bond + 1);
    }
  } else {
    goodTicks = 0;
    bondTicks = 0;  // el descuido rompe la racha tambien para el vinculo
  }

  int dJoy = -1;
  if (fullness < 30) dJoy -= 2;
  if (hygiene < 30) dJoy -= 2;
  joy = clamp100(joy + dJoy);

  // Descuido: dejar una estadistica por los suelos cuenta como error de
  // cuidado (con enfriamiento para no contar el mismo descuido cada minuto)
  if (mistakeCooldown > 0) mistakeCooldown--;
  if (lowestStat() <= 10 && mistakeCooldown == 0) {
    careMistakes++;
    mistakeCooldown = 30;
    if (bond > 3) bond -= 3;  // el descuido enfria el vinculo
  }

  checkMedals();  // la evolucion la dispara el usuario (canEvolveNow + tap), no el tick

  // abandono total: con TODO a cero durante una hora queda lista para escaparse;
  // NO se va sola, la dispara el usuario con el boton (final triste, lo presencia)
  if (fullness == 0 && joy == 0 && energy == 0 && hygiene == 0) {
    if (neglectTicks < RUNAWAY_TICKS) neglectTicks++;
  } else {
    neglectTicks = 0;  // un solo cuidado la salva
  }

  // ciclo completo (forma final + 7 dias): la despedida NO salta sola; queda
  // lista (canFarewellNow) y la dispara el usuario con el boton, para que la vea

  // autoguardado periodico: NO escribir a flash aqui (corre dentro del loop,
  // mientras se anima); solo marcar y dejar que el loop lo vuelque al atenuar
  if (++ticksSinceSave >= 5) pendingSave = true;
}

// vuelca el guardado periodico pendiente (lo llama el loop en un momento sin
// animacion para que el paron de la escritura a flash no se vea)
void Pet::flushSave() {
  if (pendingSave) save();
}

// evoluciones de una especie. NO dependen de la region de los huevos: la region
// solo decide que sale del huevo, y evolucionar es la forma de conseguir las
// evoluciones de otras regiones (Golbat -> Crobat aunque juegues "solo Kanto").
uint8_t Pet::evoOptions(int16_t dex, int16_t *out, uint8_t *lvl) const {
  if (dex < 1 || dex > DEX_COUNT) return 0;
  const DexEntry &d = DEX_TBL[dex];
  uint8_t n = 0;
  for (uint8_t i = 0; i < d.evoCount && n < 8; i++) {
    const DexEvo &e = DEX_EVO[d.evoFirst + i];
    if (out) out[n] = e.to;
    if (lvl) lvl[n] = e.level;
    n++;
  }
  return n;
}

uint8_t Pet::evoLevel(int16_t dex) const {
  int16_t to[8];
  uint8_t lv[8];
  uint8_t n = evoOptions(dex, to, lv);
  uint8_t m = 0;
  for (uint8_t i = 0; i < n; i++)
    if (m == 0 || lv[i] < m) m = lv[i];
  return m;
}

// Sale de huevo si es de una region activa y es la primera de su linea. Unica
// excepcion: si lo que va antes es un BEBE de una region no activa (Pichu,
// Cleffa, Munchlax...), cuenta como primera: asi en "solo Kanto" sigue saliendo
// Pikachu como en la version de 151. Una evolucion de un Pokemon de otra region
// (Slowking, Crobat, Magnezone...) nunca sale de huevo: se consigue evolucionando.
bool Pet::isEggCandidate(int16_t dex) const {
  if (dex < 1 || dex > DEX_COUNT) return false;
  const DexEntry &d = DEX_TBL[dex];
  if (!genActive(d.gen)) return false;
  if (d.prevo == 0) return true;
  const DexEntry &p = DEX_TBL[d.prevo];
  return !genActive(p.gen) && (p.flags & DEXF_BABY);
}

// quedan miembros sin registrar en la linea evolutiva de esta base? (recorre
// todas las ramas: Eevee, Tyrogue, Wurmple...)
static bool lineUnreg(const Pet &p, int16_t dex, int depth) {
  if (depth > 6) return false;
  if (!p.isRegistered(dex)) return true;
  int16_t to[8];
  uint8_t n = p.evoOptions(dex, to, nullptr);
  for (uint8_t i = 0; i < n; i++)
    if (lineUnreg(p, to[i], depth + 1)) return true;
  return false;
}

bool Pet::lineHasUnregistered(int16_t base) const {
  return lineUnreg(*this, base, 0);
}

uint8_t Pet::eggRarity() const {
  return (eggTarget >= 1 && eggTarget <= DEX_COUNT) ? DEX_TBL[eggTarget].rarity : R_COMUN;
}

// cambia la region de la que salen los huevos. Si ahora mismo hay un huevo (sin
// eclosionar ni en la eleccion de inicial), se vuelve a sortear con la nueva.
void Pet::setEggGen(uint8_t gen) {
  if (gen > DEX_MAX_GEN) gen = 0;
  eggGen = gen;
  if (isEgg() && !starterPick && ceremony == CER_NONE) eggTarget = pickEggSpecies();
  save();
}

// elige la especie del huevo: tirada de rareza (mejorada por una despedida
// completa, castigada por una escapada) y sesgo hacia lineas incompletas
int16_t Pet::pickEggSpecies() {
  // primera partida: uno de los iniciales (de verdad lo decide el jugador en
  // la pantalla de eleccion; esto es solo el valor provisional del huevo)
  if (registeredCount() == 0) {
    uint8_t g = eggGen <= DEX_MAX_GEN ? eggGen : 0;
    return GEN_STARTERS[g][random(3)];
  }

  uint8_t tier = R_COMUN;
  if (lastEnd != CER_RUNAWAY) {
    bool blessed = (lastEnd == CER_FAREWELL);
    int rare = (blessed ? EGG_RARE_PCT_BLESSED : EGG_RARE_PCT) + careBonus();
    int leg = (registeredCount() >= EGG_LEG_MIN_REG)
                ? (blessed ? EGG_LEG_PCT_BLESSED : EGG_LEG_PCT) + careBonus() / 3
                : 0;
    int r = random(100);
    if (r < leg) tier = R_LEGENDARIO;
    else if (r < leg + rare) tier = R_RARO;
  }

  // candidatos del tier con linea incompleta; si no hay, baja de tier;
  // si la pokedex del tier esta completa, vale cualquiera del tier.
  // Solo formas base de las regiones activas (isEggCandidate). Se elige uno al
  // azar sin guardar la lista (muestreo de reservorio: con 493 no cabe en pila).
  for (int pass = 0; pass < 2; pass++) {
    for (int t = tier; t >= R_COMUN; t--) {
      int16_t pick = 0;
      uint16_t n = 0;
      for (int16_t d = 1; d <= DEX_COUNT; d++) {
        if (DEX_TBL[d].rarity != t || !isEggCandidate(d)) continue;
        if (pass == 0 && !lineHasUnregistered(d)) continue;
        if (random(++n) == 0) pick = d;
      }
      if (pick) return pick;
    }
  }
  return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];  // inalcanzable, por si acaso
}

void Pet::registerSpecies(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return;
  dexBitSet(dexReg, dex, true);
  if (shiny) dexBitSet(dexShinyReg, dex, true);
}

// la racha y el vinculo mejoran el sorteo del huevo (0..~14)
int Pet::careBonus() const {
  int s = streak > 30 ? 30 : streak;
  return s / 3 + bond / 25;
}

// primer cuidado del dia: avanza la racha y afianza el vinculo
void Pet::registerCare() {
  if (isEgg() || ceremony != CER_NONE) return;
  uint32_t d = today();
  if (d == 0 || d == lastCareDay) return;  // sin reloj, o ya conto hoy
  if (lastCareDay == 0 || d == lastCareDay + 1) {
    streak++;
  } else {
    streak = 1;        // hubo un hueco de dias
    lastMilestone = 0;
  }
  lastCareDay = d;
  bondToday = 0;
  if (streak > bestStreak) bestStreak = streak;
  bond = clamp100(bond + 4);
  uint16_t ms = (streak >= 100) ? 100 : (streak >= 30) ? 30
              : (streak >= 7)   ? 7   : (streak >= 3)  ? 3 : 0;
  if (ms > lastMilestone) {
    lastMilestone = ms;
    milestoneUntil = millis() + 4500;
  }
  checkMedals();
  save();
}

void Pet::addBond(uint8_t amt) {
  if (bondToday >= 8) return;  // tope diario: el vinculo no se farmea
  bond = clamp100(bond + amt);
  bondToday += amt;
}

void Pet::checkMedals() {
  if (isEgg()) return;
  uint16_t before = medals;
  if (level() >= 10) medals |= MED_LV10;
  if (level() >= 25) medals |= MED_LV25;
  if (level() >= 50) medals |= MED_LV50;
  if (berryKnown) medals |= MED_BERRY;
  if (streak >= 7) medals |= MED_STREAK7;
  if (bond >= 100) medals |= MED_BOND;
  if (isFinalForm(speciesId)) medals |= MED_FINAL;
  if (weight == 0 && level() >= 5 && careMistakes == 0) medals |= MED_FIT;
  uint16_t gained = medals & ~before;
  if (gained) {
    for (uint16_t m = gained; m; m &= (m - 1)) totalMedals++;
    newMedal = gained;
    medalUntil = millis() + 4000;
    if (!sleeping) sfxPlay(SFX_MEDAL);
    save();
  }
}

void Pet::rename(const char *name) {
  strncpy(nick, name, sizeof(nick) - 1);
  nick[sizeof(nick) - 1] = 0;
  save();
}

static uint16_t calcStat(uint8_t base, uint8_t gene, uint8_t lvl, uint8_t tr) {
  return (uint16_t)base * gene / 100 + lvl + tr;
}

uint16_t Pet::atkStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bAtk, geneAtk, level(), trAtk);
}
uint16_t Pet::defStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bDef, geneDef, level(), trDef);
}
uint16_t Pet::speStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bSpe, geneSpe, level(), trSpe);
}

// La ficha vive en la SD; si aun queda en NVS (guardada sin tarjeta, o de antes
// de la migracion), esa manda.
bool Pet::getStored(int16_t dex, StoredPet &out) {
  if (!isStored(dex)) return false;
  char key[8];
  snprintf(key, sizeof(key), "p%d", dex);
  if (prefs.isKey(key)) return prefs.getBytes(key, &out, sizeof(out)) == sizeof(out);
  return sdBoxRead(dex, &out, sizeof(out));
}

// Arranque con SD: pasa a la SD las fichas que sigan en NVS (version anterior o
// guardadas sin tarjeta) y libera la NVS, que solo tiene 20 KB.
void Pet::migrateBox() {
  if (!sdReady) return;
  uint16_t moved = 0, failed = 0;
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    if (!isStored(d)) continue;
    char key[8];
    snprintf(key, sizeof(key), "p%d", d);
    if (!prefs.isKey(key)) continue;
    StoredPet s = {}, chk = {};
    if (prefs.getBytes(key, &s, sizeof(s)) != sizeof(s)) continue;
    if (sdBoxWrite(d, &s, sizeof(s)) && sdBoxRead(d, &chk, sizeof(chk)) &&
        memcmp(&s, &chk, sizeof(s)) == 0) {
      prefs.remove(key);
      moved++;
    } else {
      failed++;
    }
  }
  if (moved || failed) Serial.printf("caja: %u fichas pasadas de NVS a la SD (%u fallos)\n", moved, failed);
}

uint16_t Pet::storedAtk(int16_t dex, const StoredPet &s) {
  return calcStat(DEX_TBL[dex].bAtk, s.geneAtk, storedLevel(s), s.trAtk);
}
uint16_t Pet::storedDef(int16_t dex, const StoredPet &s) {
  return calcStat(DEX_TBL[dex].bDef, s.geneDef, storedLevel(s), s.trDef);
}
uint16_t Pet::storedSpe(int16_t dex, const StoredPet &s) {
  return calcStat(DEX_TBL[dex].bSpe, s.geneSpe, storedLevel(s), s.trSpe);
}

uint16_t Pet::registeredCount() const {
  return registeredInGen(0);
}

uint16_t Pet::registeredInGen(uint8_t gen) const {
  if (gen > DEX_MAX_GEN) gen = 0;
  uint16_t n = 0;
  for (int i = GEN_FIRST[gen]; i <= GEN_LAST[gen]; i++)
    if (isRegistered(i)) n++;
  return n;
}

// Pruebas: rellena la pokedex entera. Con withShiny marca ademas la variante
// shiny de cada especie. No toca a los guardados ni al companero actual.
void Pet::fillDex(bool withShiny) {
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    dexBitSet(dexReg, d, true);
    if (withShiny) dexBitSet(dexShinyReg, d, true);
  }
  checkMedals();
  save();
}

void Pet::clearDex() {
  memset(dexReg, 0, sizeof(dexReg));
  memset(dexShinyReg, 0, sizeof(dexShinyReg));
  save();
}

uint16_t Pet::storedCount() const {
  uint16_t n = 0;
  for (int i = 1; i <= DEX_COUNT; i++)
    if (isStored(i)) n++;
  return n;
}

// Retira el companero actual a su hueco de la Pokedex. Se conserva lo que le
// hace unico (edad, genes, entrenamiento, vinculo, medallas, apodo); las
// necesidades no, porque al invocarlo vuelve descansado.
void Pet::storeCurrent() {
  if (isEgg() || speciesId < 1 || speciesId > DEX_COUNT) return;

  StoredPet s = {};
  s.ageMinutes = ageMinutes;
  s.geneAtk = geneAtk; s.geneDef = geneDef; s.geneSpe = geneSpe;
  s.trAtk = trAtk; s.trDef = trDef; s.trSpe = trSpe;
  s.bond = bond;
  s.medals = medals;
  s.weight = weight;
  s.careMistakes = careMistakes;
  s.flags = (shiny ? 1 : 0) | (berryKnown ? 2 : 0);
  strncpy(s.nick, nick, sizeof(s.nick) - 1);

  // a la SD; sin tarjeta (o si falla) a NVS, y migrateBox() la pasa luego
  char key[8];
  snprintf(key, sizeof(key), "p%d", speciesId);
  if (sdBoxWrite(speciesId, &s, sizeof(s))) {
    if (prefs.isKey(key)) prefs.remove(key);  // una ficha vieja en NVS mandaria
  } else {
    prefs.putBytes(key, &s, sizeof(s));
  }
  dexBitSet(dexStored, speciesId, true);
  save();
}

// Saca de la Pokedex un Pokemon guardado y lo convierte en el actual. Vuelve
// descansado (barras llenas) pero con su historia intacta.
bool Pet::summon(int16_t dex) {
  if (!isStored(dex)) return false;

  StoredPet s = {};
  if (!getStored(dex, s)) return false;

  speciesId = dex;
  prevSpeciesId = -1;
  ageMinutes = s.ageMinutes;
  geneAtk = s.geneAtk; geneDef = s.geneDef; geneSpe = s.geneSpe;
  trAtk = s.trAtk; trDef = s.trDef; trSpe = s.trSpe;
  bond = s.bond;
  medals = s.medals;
  weight = s.weight;
  careMistakes = s.careMistakes;
  shiny = (s.flags & 1);
  berryKnown = (s.flags & 2);
  strncpy(nick, s.nick, sizeof(nick) - 1);
  nick[sizeof(nick) - 1] = 0;

  // estado vivo: llega descansado y sin ceremonias ni aplazamientos pendientes
  fullness = 80; joy = 80; energy = 80; hygiene = 100;
  poops = 0;
  sleeping = false;
  ceremony = CER_NONE;
  eggTaps = 0;
  neglectTicks = 0;
  goodTicks = 0;
  bondTicks = 0;
  bondToday = 0;
  mistakeCooldown = 0;
  evoDeclinedLv = 0;
  farDeclinedAge = 0;
  newMedal = 0;

  // el hueco queda libre: ya no esta guardado, esta contigo
  // (el registro de la SD se queda, pero sin el bit no cuenta)
  dexBitSet(dexStored, dex, false);
  char key[8];
  snprintf(key, sizeof(key), "p%d", dex);
  if (prefs.isKey(key)) prefs.remove(key);

  registerSpecies(dex);
  sfxPlay(SFX_HATCH);
  save();
  return true;
}

// forma final que ya cumplio su ciclo (7 dias): lista para despedirse. La
// despedida la dispara el usuario con el boton (no salta sola, para que la vea)
bool Pet::canFarewellNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE &&
         isFinalForm(speciesId) && ageMinutes >= FAREWELL_AGE_MIN;
}

// abandono total durante 1h: lista para escaparse. La dispara el usuario con el
// boton (final triste); cuidarla un solo tick la salva (neglectTicks se resetea)
bool Pet::canRunawayNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE && neglectTicks >= RUNAWAY_TICKS;
}

void Pet::startFarewell() {
  if (isEgg() || ceremony != CER_NONE) return;
  storeCurrent();  // ya no desaparece: se retira a su hueco de la Pokedex
  ceremonyStored = true;
  lastEnd = CER_FAREWELL;
  ceremony = CER_FAREWELL;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;  // corazones durante toda la despedida
  sfxPlay(SFX_BYE);
  save();
}

void Pet::startRunaway() {
  ceremonyStored = false;
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_RUNAWAY;
  ceremony = CER_RUNAWAY;
  ceremonyUntil = millis() + CEREMONY_MS;
  sfxPlay(SFX_BYE);
  save();
}

// Dejarlo marchar desde el dialogo de fin de ciclo: no se guarda en la Pokedex,
// pero es una despedida en condiciones, asi que bendice el siguiente huevo igual
// que guardarlo. Se diferencia de release() (pulsacion larga), que es neutro.
void Pet::letGo() {
  if (isEgg() || ceremony != CER_NONE) return;
  ceremonyStored = false;
  lastEnd = CER_FAREWELL;
  ceremony = CER_FAREWELL;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::release() {
  if (isEgg() || ceremony != CER_NONE) return;
  ceremonyStored = false;
  lastEnd = CER_RELEASE;
  ceremony = CER_RELEASE;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::hatch() {
  starterPick = false;  // por si eclosiona por otra via (comando HATCH): ya hay bicho
  eggGenPick = false;
  speciesId = eggTarget;
  shiny = eggShiny;
  // genes del individuo: 90-110% por stat (cada crianza es unica)
  geneAtk = 90 + random(21);
  geneDef = 90 + random(21);
  geneSpe = 90 + random(21);
  trAtk = trDef = trSpe = 0;
  berryKnown = false;
  bond = HATCH_BOND;  // vinculo, medallas y nombre son del individuo
  bondToday = 0;
  // los aplazamientos son del bicho anterior: si no se limpian, el nuevo nace
  // con la despedida ya "pospuesta para siempre"
  evoDeclinedLv = 0;
  farDeclinedAge = 0;
  medals = 0;
  newMedal = 0;
  nick[0] = 0;
  registerSpecies(speciesId);  // criado = registrado en la pokedex
  checkMedals();     // por si nace ya en forma final (legendario)
  sfxPlay(SFX_HATCH);
  save();
}

// ¿se dan ya las condiciones para evolucionar? Cada descuido retrasa la
// evolucion 1 nivel, y ademas tiene que estar bien cuidado en ese momento
// (ninguna estadistica por debajo de 40). NO evoluciona sola: la dispara el
// usuario tocando al bicho (evolve()), para que vea la transformacion.
bool Pet::canEvolveNow() const {
  if (isEgg() || sleeping || ceremony != CER_NONE) return false;
  uint8_t lv = evoLevel(speciesId);
  if (lv == 0) return false;  // forma final (con las regiones activas)
  return level() >= lv + careMistakes && lowestStat() >= 40;
}

uint8_t Pet::evoChoices(int16_t *out) const {
  if (isEgg()) return 0;
  int16_t to[8];
  uint8_t lv[8];
  uint8_t n = evoOptions(speciesId, to, lv), k = 0;
  for (uint8_t i = 0; i < n; i++)
    if (level() >= lv[i] + careMistakes) out[k++] = to[i];
  return k;
}

void Pet::evolve(int16_t target) {
  if (!canEvolveNow()) return;
  int16_t to[8];
  uint8_t n = evoChoices(to);
  if (n == 0) return;
  // con ramas (Eevee, Tyrogue, Wurmple...) manda la eleccion del jugador; sin
  // eleccion valida, al azar prefiriendo las que falten en la pokedex
  int16_t next = 0;
  for (uint8_t i = 0; i < n; i++)
    if (to[i] == target) next = target;
  if (!next) {
    int16_t pick = 0, pickNew = 0;
    uint8_t nAll = 0, nNew = 0;
    for (uint8_t i = 0; i < n; i++) {
      if (random(++nAll) == 0) pick = to[i];
      if (!isRegistered(to[i]) && random(++nNew) == 0) pickNew = to[i];
    }
    next = pickNew ? pickNew : pick;
  }
  prevSpeciesId = speciesId;
  speciesId = next;
  registerSpecies(speciesId);
  sfxPlay(SFX_EVOLVE);
  evolveUntil = millis() + EVOLVE_ANIM_MS;
  save();
}

void Pet::feed() {
  feedBerry(0);
}

void Pet::feedBerry(uint8_t color) {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  if (lovesBerry(color)) {
    fullness = clamp100(fullness + 35);
    joy = clamp100(joy + 10);
    heartUntil = millis() + HEART_MS;  // "le encanta!"
    berryKnown = true;                 // descubierto: se muestra en la ficha
    addBond(2);
  } else {
    fullness = clamp100(fullness + 25);
  }
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::feedCandy() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  fullness = clamp100(fullness + 10);
  joy = clamp100(joy + 12);
  weight = clamp100(weight + 12);  // las chuches pasan factura
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::playResult(uint8_t score) {
  if (ceremony != CER_NONE || isEgg()) return;
  uint8_t v = trSpe + score / 5;  // jugar entrena la velocidad
  trSpe = v > 100 ? 100 : v;
  joy = clamp100(joy + 5 + (score > 15 ? 30 : score * 2));
  energy = dropTo(energy, 10 + score / 2, 5);
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - score * 2;  // el ejercicio quema peso
  weight = burn > 0 ? burn : 0;
  if (score >= 5) heartUntil = millis() + HEART_MS;
  if (score > gameHi) gameHi = score;  // nuevo record
  addBond(2);
  registerCare();
  save();
}

// saco de entrenamiento: los golpes entrenan la fuerza. Devuelve la subida.
uint8_t Pet::trainStrength(uint16_t hits) {
  if (ceremony != CER_NONE || isEgg()) return 0;
  uint8_t gain = hits / 4;          // ~4 golpes = 1 punto de entrenamiento
  if (gain > 18) gain = 18;         // tope por sesion: la FUE se forja a fuego lento
  uint8_t v = trAtk + gain;
  trAtk = v > 100 ? 100 : v;
  energy = dropTo(energy, 12, 5);   // cansa
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - hits / 3;  // tambien quema peso
  weight = burn > 0 ? burn : 0;
  joy = clamp100(joy + 6);
  if (hits >= 20) heartUntil = millis() + HEART_MS;
  if (hits > strHi) strHi = hits;   // record de golpes
  addBond(2);
  registerCare();
  save();
  return gain;
}

void Pet::play() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 25);
  energy = clamp100(energy - 10);
  fullness = clamp100(fullness - 5);
  heartUntil = millis() + HEART_MS;
  addBond(2);
  registerCare();
  save();
}

void Pet::toggleLight() {
  if (ceremony != CER_NONE) return;
  if (isEgg()) return;
  sleeping = !sleeping;
  save();
}

void Pet::clean() {
  if (ceremony != CER_NONE) return;
  poops = 0;
  hygiene = 100;
  addBond(1);
  registerCare();
  save();
}

void Pet::caress() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 5);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
}

void Pet::eggTap() {
  if (!isEgg()) return;
  if (++eggTaps >= 3) hatch();
  else save();
}

PetMood Pet::mood() const {
  if (sleeping) return MOOD_SLEEPING;
  if (eating()) return MOOD_EATING;
  if (lowestStat() < 25) return MOOD_SAD;
  return MOOD_HAPPY;
}

void Pet::save() {
  ticksSinceSave = 0;
  pendingSave = false;
  prefs.putUChar("full", fullness);
  prefs.putUChar("joy", joy);
  prefs.putUChar("ene", energy);
  prefs.putUChar("hyg", hygiene);
  prefs.putUChar("poop", poops);
  prefs.putUChar("wgt", weight);
  prefs.putUChar("gatk", geneAtk);
  prefs.putUChar("gdef", geneDef);
  prefs.putUChar("gspe", geneSpe);
  prefs.putUChar("tatk", trAtk);
  prefs.putUChar("tdef", trDef);
  prefs.putUChar("tspe", trSpe);
  prefs.putBool("bk", berryKnown);
  prefs.putBool("shy", shiny);
  prefs.putBool("eshy", eggShiny);
  prefs.putBool("stpk", starterPick);
  prefs.putBool("egpk", eggGenPick);
  prefs.putBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  prefs.putBytes("dexst", dexStored, sizeof(dexStored));
  prefs.putUInt("age", ageMinutes);
  prefs.putShort("dexn", speciesId);
  prefs.putShort("eggT2", eggTarget);
  prefs.putUChar("crack", eggTaps);
  prefs.putUChar("mist", careMistakes);
  prefs.putUChar("evodn", evoDeclinedLv);   // "mantener forma" sobrevive al reinicio
  prefs.putUInt("fardn", farDeclinedAge);   // "quedaros juntos" idem
  prefs.putBool("sleep", sleeping);
  prefs.putUChar("lend", lastEnd);
  prefs.putUChar("egen", eggGen);
  if (lastSeenEpoch) prefs.putUInt("seen", lastSeenEpoch);
  prefs.putBytes("dexreg", dexReg, sizeof(dexReg));
  prefs.putUShort("strk", streak);
  prefs.putUShort("bstrk", bestStreak);
  prefs.putUInt("cday", lastCareDay);
  prefs.putUChar("bond", bond);
  prefs.putUShort("medal", medals);
  prefs.putUShort("tmedal", totalMedals);
  prefs.putUShort("mstone", lastMilestone);
  prefs.putUShort("ghi", gameHi);
  prefs.putUShort("shi", strHi);
  prefs.putString("nick", nick);
}

void Pet::load() {
  fullness = prefs.getUChar("full", 80);
  joy = prefs.getUChar("joy", 80);
  energy = prefs.getUChar("ene", 80);
  hygiene = prefs.getUChar("hyg", 100);
  poops = prefs.getUChar("poop", 0);
  weight = prefs.getUChar("wgt", 0);
  geneAtk = prefs.getUChar("gatk", 0);
  geneDef = prefs.getUChar("gdef", 0);
  geneSpe = prefs.getUChar("gspe", 0);
  if (geneAtk == 0) {  // mascota anterior a los genes: tirada unica ahora
    geneAtk = 90 + random(21);
    geneDef = 90 + random(21);
    geneSpe = 90 + random(21);
  }
  trAtk = prefs.getUChar("tatk", 0);
  trDef = prefs.getUChar("tdef", 0);
  trSpe = prefs.getUChar("tspe", 0);
  berryKnown = prefs.getBool("bk", false);
  shiny = prefs.getBool("shy", false);
  eggShiny = prefs.getBool("eshy", false);
  starterPick = prefs.getBool("stpk", false);
  eggGenPick = prefs.getBool("egpk", false);
  prefs.getBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  prefs.getBytes("dexst", dexStored, sizeof(dexStored));
  ageMinutes = prefs.getUInt("age", 0);
  if (prefs.isKey("dexn")) {
    speciesId = prefs.getShort("dexn", -1);
    eggTarget = prefs.getShort("eggT2", 4);
  } else {
    // migracion desde la version con indices de flash (0-8)
    static const uint8_t OLD2DEX[9] = { 4, 5, 6, 1, 2, 3, 7, 8, 9 };
    int8_t old = prefs.getChar("spec", -1);
    speciesId = (old >= 0 && old < 9) ? OLD2DEX[old] : -1;
    int8_t oldT = prefs.getChar("eggT", 0);
    eggTarget = (oldT >= 0 && oldT < 9) ? OLD2DEX[oldT] : 4;
  }
  eggTaps = prefs.getUChar("crack", 0);
  careMistakes = prefs.getUChar("mist", 0);
  evoDeclinedLv = prefs.getUChar("evodn", 0);
  farDeclinedAge = prefs.getUInt("fardn", 0);
  sleeping = prefs.getBool("sleep", false);
  lastEnd = prefs.getUChar("lend", CER_NONE);
  eggGen = prefs.getUChar("egen", 0);
  if (eggGen > DEX_MAX_GEN) eggGen = 0;
  prefs.getBytes("dexreg", dexReg, sizeof(dexReg));
  streak = prefs.getUShort("strk", 0);
  bestStreak = prefs.getUShort("bstrk", 0);
  lastCareDay = prefs.getUInt("cday", 0);
  bond = prefs.getUChar("bond", 0);
  medals = prefs.getUShort("medal", 0);
  totalMedals = prefs.getUShort("tmedal", 0);
  lastMilestone = prefs.getUShort("mstone", 0);
  gameHi = prefs.getUShort("ghi", 0);
  strHi = prefs.getUShort("shi", 0);
  prefs.getString("nick", nick, sizeof(nick));
  // siembra: la mascota actual cuenta como criada (guardados antiguos)
  if (speciesId >= 1) registerSpecies(speciesId);
}

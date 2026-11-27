#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "dex.h"

// 1 tick = 1 minuto de juego. Baja este valor para probar mas rapido
// (p. ej. 5000UL = las estadisticas caen 12x mas rapido).
#define PET_TICK_MS 60000UL
// Minutos de juego por nivel. Con 60, CHARMANDER evoluciona a las ~16 h
// de juego con cuidado perfecto. Baja a 1 para ver evoluciones al momento.
#define MINUTES_PER_LEVEL 30  // original: 60. Con 30, un nivel cada media hora
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL              // animacion de evolucion (mas larga = mas epica)
#define CEREMONY_MS 10000UL                // duracion de la despedida en pantalla
#define FAREWELL_AGE_MIN 0UL               // 0 = sin espera: en forma final ya puede despedirse
                                           // (original: 3UL * 24 * 60, o sea 3 dias)
#define RUNAWAY_TICKS 60                   // se escapa tras 1 h con TODO a cero
// Al elegir "quedaros juntos": minutos hasta volver a ofrecer la despedida en la
// pantalla principal. 0 = no volver a ofrecerla (queda solo el boton de la ficha).
#define FAR_DECLINE_MIN 0                  // original: 1440 (un dia)

// --- Sorteo del huevo: rareza y shiny -----------------------------------
// "Bendecido" = la crianza anterior acabo en despedida (CER_FAREWELL).
// Una escapada (CER_RUNAWAY) fuerza comun y se salta todo esto.
#define EGG_RARE_PCT 27          // % de RARO en un huevo normal
#define EGG_RARE_PCT_BLESSED 45  // % de RARO tras una despedida
#define EGG_LEG_PCT 6            // % de LEGENDARIO en un huevo normal (original: 3)
#define EGG_LEG_PCT_BLESSED 20   // % de LEGENDARIO tras una despedida (original: 10)
#define EGG_LEG_MIN_REG 25       // legendarios solo con >= N registrados (0 = sin requisito)

// Vinculo con el que nace cada bicho (0-100). Con 0 (el original) el vinculo es
// del individuo y hay que ganarselo cuidandolo.
#define HATCH_BOND 0
// Minutos de cuidado sostenido (las 4 barras por encima de 40, despierto) por
// cada punto de vinculo. Con 15, un dia entero bien cuidado da 96 puntos: el
// vinculo se llena en ~1 dia de buen cuidado. Subelo para que cueste mas.
#define BOND_GOOD_MIN 15

// Shiny: probabilidad 1/N. Menor = mas facil. La racha y el vinculo restan a N
// (careBonus) y EGG_SHINY_BEST es el suelo, lo mas generoso posible.
#define EGG_SHINY_ODDS 48        // 1/48 en un huevo normal
#define EGG_SHINY_BLESSED 24     // 1/24 tras una despedida
#define EGG_SHINY_BEST 8         // tope: nunca mejor que 1/8

// ceremonias de fin de ciclo
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE };

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };

// Ficha de un Pokemon retirado a la Pokedex. Al "despedirse" ya no desaparece:
// se guarda aqui y se puede invocar mas adelante desde la galeria. Hay un hueco
// por especie (el numero de dex ES el hueco), asi que la Pokedex hace de caja.
// Se guarda en la SD (/tamapoke/box.bin, ver sdBoxWrite); sin SD cae a NVS
// con la clave "p<dex>" y se migra a la SD en el siguiente arranque con tarjeta.
// No cambiar el orden ni el tamano de los campos: es el formato del archivo.
struct StoredPet {
  uint32_t ageMinutes;
  uint8_t geneAtk, geneDef, geneSpe;
  uint8_t trAtk, trDef, trSpe;
  uint8_t bond;
  uint16_t medals;
  uint8_t weight;
  uint8_t careMistakes;
  uint8_t flags;      // bit0 = shiny, bit1 = baya favorita descubierta
  char nick[12];
};

// medallas del individuo (bitmask)
enum : uint16_t {
  MED_LV10 = 1 << 0, MED_LV25 = 1 << 1, MED_LV50 = 1 << 2,
  MED_BERRY = 1 << 3, MED_STREAK7 = 1 << 4, MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6, MED_FIT = 1 << 7,
};
#define MED_COUNT 8

class Pet {
public:
  // Estadisticas 0..100
  uint8_t fullness = 80;  // comida
  uint8_t joy = 80;       // felicidad
  uint8_t energy = 80;    // energia
  uint8_t hygiene = 100;  // limpieza
  uint8_t poops = 0;      // cacas en pantalla (max 3)
  uint8_t weight = 0;     // 0-100: las chuches engordan, el minijuego quema
  // genes (90-110%, se tiran al eclosionar) y entrenamiento (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  bool berryKnown = false;  // ya descubrio su baya favorita
  bool shiny = false;       // variante de color rara (se sortea en el huevo)
  uint32_t ageMinutes = 0;
  int16_t speciesId = -1;      // numero de Pokedex (1-DEX_COUNT), -1 = huevo
  int16_t prevSpeciesId = -1;  // para la animacion de evolucion
  uint8_t careMistakes = 0;   // descuidos: cada uno retrasa la evolucion 1 nivel
  bool sleeping = false;
  uint32_t lastSeenEpoch = 0;   // ultima hora RTC vista (para progresion offline)
  uint8_t ceremony = CER_NONE;  // despedida/escapada/liberacion en curso
  // la ceremonia en curso acaba con el bicho guardado en la Pokedex? Distingue
  // "hasta pronto" de "hasta siempre" sin mirar si hay OTRO de su especie
  // guardado de antes. No se persiste: la ceremonia no sobrevive a un reinicio.
  bool ceremonyStored = false;
  uint8_t lastEnd = CER_NONE;   // como acabo la anterior (afecta al huevo)
  // bitmaps de la pokedex (1 bit por especie). Al crecer DEX_COUNT, los blobs
  // antiguos de NVS (19 bytes = 151) se leen tal cual y el resto queda a cero.
  uint8_t dexReg[DEX_BITMAP_BYTES] = { 0 };       // pokedex de criados
  uint8_t dexShinyReg[DEX_BITMAP_BYTES] = { 0 };  // criados en version shiny
  uint8_t dexStored[DEX_BITMAP_BYTES] = { 0 };    // guardados y se pueden invocar
  // generacion de la que salen los huevos: 0 = todas, 1..DEX_MAX_GEN = solo esa.
  // La elige el jugador con cada huevo nuevo (chooseEggGen); la ultima elegida
  // sale marcada la proxima vez. No limita las evoluciones.
  uint8_t eggGen = 0;
  // racha de cuidado diario (del jugador: persiste entre crianzas)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  // vinculo (del bicho: sube lento con cuidado, se resetea al nacer otro)
  uint8_t bond = 0;
  char nick[12] = "";    // apodo (vacio = nombre de especie)
  // medallas: del individuo + contador acumulado entre todas las crianzas
  uint16_t medals = 0, totalMedals = 0;
  uint16_t newMedal = 0;   // recien conseguida(s), para celebrar
  uint16_t lastMilestone = 0;  // hito de racha ya celebrado
  uint16_t gameHi = 0;     // record del minijuego (del jugador)
  uint16_t strHi = 0;      // record de golpes al saco

  void begin();                 // carga estado de NVS (o crea el primer huevo)
  void update(uint32_t nowMs);  // llamar en cada loop()

  // Acciones (botones tactiles)
  void feed();              // baya roja (compatibilidad)
  void feedBerry(uint8_t color);  // 0 roja, 1 azul, 2 verde
  void feedCandy();
  bool lovesBerry(uint8_t color) const {
    return !isEgg() && (speciesId % 3) == color;  // gusto oculto por especie
  }
  void playResult(uint8_t score);  // recompensa del minijuego (entrena VEL)
  uint8_t trainStrength(uint16_t hits);  // saco de entrenamiento (entrena FUE)

  // stats de combate: base real x genes + nivel + entrenamiento
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  void play();
  void toggleLight();  // dormir / despertar
  void clean();
  void caress();  // tocar al bicho
  void eggTap();  // tocar el huevo: 3 toques y eclosiona
  void newEgg();   // empezar de cero con un inicial aleatorio
  void release();  // soltar (pulsacion larga + confirmar): final neutro
  void letGo();    // dejarlo marchar sin guardarlo, pero bendiciendo el huevo
  void syncClock(uint32_t nowEpoch);  // aplica el tiempo transcurrido apagado
  void setClock(uint32_t nowEpoch);   // fija la hora sin aplicar progresion
  void startFarewell();  // tambien usable desde la consola serie (BYE)
  void startRunaway();   // tambien usable desde la consola serie (RUN)

  bool isEgg() const { return speciesId < 0; }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return millis() < eatUntil; }
  bool showHeart() const { return millis() < heartUntil; }
  bool evolving() const { return millis() < evolveUntil; }
  float evolveT() const {     // progreso de la animacion de evolucion 0..1
    uint32_t n = millis();
    uint32_t left = evolveUntil > n ? evolveUntil - n : 0;
    return 1.0f - (float)left / (float)EVOLVE_ANIM_MS;
  }
  bool canEvolveNow() const;  // condiciones de evolucion cumplidas (lista)
  // Dispara la transformacion (la llama el dialogo). Con ramas, `target` es la
  // evolucion que eligio el jugador; 0 = al azar prefiriendo las no registradas
  // (lo usa la consola). Si `target` no es una rama valida ahora, tambien al azar.
  void evolve(int16_t target = 0);
  // ramas a las que puede evolucionar YA (por nivel); para el selector del dialogo
  uint8_t evoChoices(int16_t *out) const;
  bool canFarewellNow() const;  // forma final + 7 dias: lista para despedirse (boton)
  bool canRunawayNow() const;   // abandono total 1h: lista para escaparse (boton triste)
  // el usuario decide en un dialogo; "mantener/quedaros" pospone y re-ofrece luego
  bool wantEvolveButton() const { return canEvolveNow() && level() > evoDeclinedLv; }
  bool wantFarewellButton() const { return canFarewellNow() && ageMinutes >= farDeclinedAge; }
  void declineEvolve() { evoDeclinedLv = level(); save(); }      // re-ofrece al subir de nivel
  // "quedaros juntos": con FAR_DECLINE_MIN 0 no se vuelve a ofrecer en la
  // pantalla principal; la despedida sigue disponible en la ficha (perfil).
  void declineFarewell() {
    farDeclinedAge = FAR_DECLINE_MIN ? ageMinutes + FAR_DECLINE_MIN : 0xFFFFFFFFUL;
    save();
  }
  // primera partida (o tras WIPE): el jugador elige inicial entre los de las 4
  // regiones. Mientras elige, el huevo NO eclosiona (ni en vivo ni offline); al
  // elegir, el huevo arranca de cero (3 toques o 3 minutos, como siempre).
  bool awaitingStarter() const { return starterPick; }
  // cada huevo nuevo (salvo el de la primera partida, que es el inicial) espera a
  // que el jugador elija de que region sale: TODAS o una sola. Mientras tanto no
  // eclosiona. Al elegir se sortea la especie y el huevo arranca de cero.
  bool awaitingEggGen() const { return eggGenPick; }
  void chooseEggGen(uint8_t gen) {
    eggGen = gen <= DEX_MAX_GEN ? gen : 0;
    eggTarget = pickEggSpecies();
    eggGenPick = false;
    ageMinutes = 0;
    eggTaps = 0;
    save();
  }
  void chooseStarter(int16_t dex) {
    eggTarget = dex;
    starterPick = false;
    ageMinutes = 0;  // el tiempo que paso eligiendo no cuenta para eclosionar
    eggTaps = 0;
    save();
  }
  void factoryReset() { prefs.clear(); }  // borra la NVS (test: comando serie WIPE)
  void dbgRunawayReady() { fullness = joy = energy = hygiene = 0; neglectTicks = RUNAWAY_TICKS; }  // test
  uint8_t level() const { return 1 + ageMinutes / MINUTES_PER_LEVEL; }
  static bool dexBitGet(const uint8_t *bm, int16_t dex) {
    return dex >= 1 && dex <= DEX_COUNT && (bm[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  static void dexBitSet(uint8_t *bm, int16_t dex, bool on) {
    if (dex < 1 || dex > DEX_COUNT) return;
    if (on) bm[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
    else bm[(dex - 1) >> 3] &= ~(1 << ((dex - 1) & 7));
  }
  bool isRegistered(int16_t dex) const { return dexBitGet(dexReg, dex); }
  // marca la especie como criada (y shiny si el actual lo es). Publica para que
  // el comando SPEC registre igual que eclosionar, evolucionar o invocar.
  void registerSpecies(int16_t dex);
  bool isShinyRegistered(int16_t dex) const { return dexBitGet(dexShinyReg, dex); }
  uint16_t registeredInGen(uint8_t gen) const;  // registrados de una region (0 = todas)

  // --- generaciones activas y evoluciones (ramas incluidas) ---
  bool genActive(uint8_t gen) const { return eggGen == 0 || gen == eggGen; }
  // puede salir de un huevo con las generaciones activas? (es la forma base de
  // su linea DENTRO de las regiones activas: Pikachu en "solo Kanto", Pichu en "todas")
  bool isEggCandidate(int16_t dex) const;
  // evoluciones posibles de una especie (todas, sin importar la region de los
  // huevos). Devuelve cuantas y las copia en out[] (max 8).
  uint8_t evoOptions(int16_t dex, int16_t *out, uint8_t *lvl) const;
  bool isFinalForm(int16_t dex) const { return evoOptions(dex, nullptr, nullptr) == 0; }
  uint8_t evoLevel(int16_t dex) const;  // nivel de la evolucion mas temprana (0 = final)
  void setEggGen(uint8_t gen);  // cambia la region del huevo (si es huevo, lo re-sortea)

  // --- Pokemon guardados en la Pokedex ---
  bool isStored(int16_t dex) const { return dexBitGet(dexStored, dex); }
  uint16_t storedCount() const;
  void migrateBox();             // mueve las fichas de NVS a la SD (al arrancar con SD)
  void fillDex(bool withShiny);  // pruebas: registra la pokedex entera de golpe
  void clearDex();               // pruebas: vacia la pokedex
  void storeCurrent();          // retira el actual a su hueco de la Pokedex
  bool summon(int16_t dex);     // lo saca y pasa a ser el companero activo
  bool getStored(int16_t dex, StoredPet &out);  // lee la ficha guardada
  // stats de la ficha guardada (mismo calculo que los del companero activo)
  static uint8_t storedLevel(const StoredPet &s) { return 1 + s.ageMinutes / MINUTES_PER_LEVEL; }
  static uint16_t storedAtk(int16_t dex, const StoredPet &s);
  static uint16_t storedDef(int16_t dex, const StoredPet &s);
  static uint16_t storedSpe(int16_t dex, const StoredPet &s);
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;       // rareza del huevo actual (sin revelar especie)
  int16_t pickEggSpecies();        // publica para poder simular tiradas (EGGS)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  PetMood mood() const;
  // progreso de la ceremonia de despedida/escapada, 0..1 (para animarla)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    uint32_t n = millis();
    uint32_t left = ceremonyUntil > n ? ceremonyUntil - n : 0;
    return 1.0f - (float)left / (float)CEREMONY_MS;
  }

  // racha / vinculo / medallas / nombre
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  bool showMedal() const { return millis() < medalUntil; }
  bool showMilestone() const { return millis() < milestoneUntil; }
  int careBonus() const;  // mejora del huevo por racha + vinculo

  // guardado periodico diferido: tick() marca pendiente y el loop lo vuelca
  // cuando la pantalla esta atenuada/apagada (la escritura a flash congela
  // ~1s ambos cores: asi no se ve ni corta el tactil)
  bool savePending() const { return pendingSave; }
  void flushSave();
  // Guardado inmediato e incondicional. Lo usan los comandos de la consola
  // serie: cambian el estado en RAM y, si la placa se reinicia antes del
  // guardado periodico (abrir el puerto suele reiniciarla), se perdian.
  void forceSave() { save(); }

private:
  Preferences prefs;
  uint32_t lastTick = 0;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  int16_t eggTarget = 1;       // dex oculto que saldra del huevo
  bool eggShiny = false;       // sorpresa sorteada al crear el huevo
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // guardado periodico pendiente de volcar
  uint8_t evoDeclinedLv = 0;    // "mantener forma": no ofrecer evolucion hasta subir de nivel
  uint32_t farDeclinedAge = 0;  // "quedaros juntos": no ofrecer despedida hasta esta edad
  bool starterPick = false;     // primera partida: esperando que el jugador elija inicial
  bool eggGenPick = false;      // huevo nuevo: esperando que el jugador elija la region
  uint8_t neglectTicks = 0;
  uint16_t goodTicks = 0;  // racha bien cuidado: forja la DEF
  uint16_t bondTicks = 0;  // racha bien cuidado: forja el vinculo
  uint32_t ceremonyUntil = 0;
  uint8_t bondToday = 0;       // tope diario de subida de vinculo
  uint32_t medalUntil = 0;     // celebracion de medalla en pantalla
  uint32_t milestoneUntil = 0; // celebracion de hito de racha

  uint32_t today() const { return lastSeenEpoch ? lastSeenEpoch / 86400 : 0; }
  void registerCare();   // primer cuidado del dia: racha + vinculo
  void addBond(uint8_t amt);
  void checkMedals();
  void tick();
  void hatch();
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};

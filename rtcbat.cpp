#include "rtcbat.h"
#include "pin_config.h"  // define XPOWERS_CHIP_AXP2101
#include <Wire.h>
#include <time.h>
#include <SensorPCF85063.hpp>
#include <XPowersLib.h>

static SensorPCF85063 rtc;
static XPowersPMU pmu;
static bool rtcOk = false;
static bool pmuOk = false;

bool rtcBegin() {
  rtcOk = rtc.begin(Wire, IIC_SDA, IIC_SCL);
  if (!rtcOk) Serial.println("PCF85063 no detectado");
  return rtcOk;
}

uint32_t rtcEpoch() {
  if (!rtcOk) return 0;
  RTC_DateTime t = rtc.getDateTime();
  if (t.getYear() < 2025 || t.getYear() > 2120) return 0;  // sin hora valida
  struct tm tmv = {};
  tmv.tm_year = t.getYear() - 1900;
  tmv.tm_mon = t.getMonth() - 1;
  tmv.tm_mday = t.getDay();
  tmv.tm_hour = t.getHour();
  tmv.tm_min = t.getMinute();
  tmv.tm_sec = t.getSecond();
  time_t e = mktime(&tmv);  // TZ por defecto = UTC, consistente con gmtime_r
  return e > 0 ? (uint32_t)e : 0;
}

void rtcSetEpoch(uint32_t e) {
  if (!rtcOk) return;
  time_t tt = e;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  rtc.setDateTime(RTC_DateTime(tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                               tmv.tm_hour, tmv.tm_min, tmv.tm_sec));
}

bool batBegin() {
  pmuOk = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL);
  if (!pmuOk) {
    Serial.println("AXP2101 no detectado");
    return false;
  }
  // El medidor del AXP2101 arranca con los ADC apagados: sin habilitarlos,
  // isBatteryConnect() y getBatteryPercent() devuelven datos erraticos o -1 de
  // forma intermitente (el simbolo de bateria "perdia" la carga a ratos).
  pmu.enableBattDetection();
  pmu.enableBattVoltageMeasure();
  pmu.enableVbusVoltageMeasure();
  pmu.enableSystemVoltageMeasure();

  // Cargador. La celda de esta placa es una LiPo 1S de 3000 mAh: con la
  // corriente por defecto del AXP2101 (~200 mA) una recarga completa se va a
  // 15 h largas y parece que "no carga". A 1000 mA (0,33C, dentro del 1C que
  // admite la celda) baja a unas 3-4 h.
  // Requiere que el puerto USB de origen de verdad esa corriente; si el
  // cargador es flojo, el AXP2101 la limita solo.
  pmu.setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V2);
  pmu.setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_1000MA);
  pmu.enableCellbatteryCharge();  // en el AXP2101 no existe enableCharge()
  return pmuOk;
}

// Enciende la alimentacion de la AMOLED. En la Waveshare 1.75 el panel (OLED VDD)
// cuelga del rail BLDO1 a 3.3V del AXP2101. El firmware daba por hecho que estaba
// encendido; si el PMU se resetea (drenaje total), BLDO1 queda OFF y la pantalla
// se ve negra aunque el resto funcione. Hay que llamarla ANTES de gfx->begin().
void pmuEnablePanel() {
  if (!pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) {
    Serial.println("AXP2101 no detectado (pmuEnablePanel)");
    return;
  }
  pmu.setBLDO1Voltage(3300);   // OLED VDD
  pmu.enableBLDO1();
}

// el estado de energia (I2C) se cachea ~2 s: leerlo en cada frame del loop
// metia trafico I2C inutil y podia oscilar (parpadeo de brillo)
static uint32_t powerCacheT = 0;
static int cachedPct = -1;
static bool cachedCharging = false, cachedUsb = true;

// Sobrevoltaje que introduce la carga (I x R_interna). Si al quitar el cable el
// porcentaje sigue dando un salto, subir este valor; si ahora se queda corto
// mientras carga, bajarlo.
#define BAT_CHARGE_IR_MV 120

// Plan B cuando el medidor no da un porcentaje creible: estimarlo por tension.
// Curva tipica de una LiPo de 1 celda en reposo; con el USB puesto la tension
// sube algo, asi que sobreestima un poco mientras carga (mejor eso que un hueco).
static int pctFromMillivolts(uint16_t mv) {
  static const struct { uint16_t mv; uint8_t pct; } CURVE[] = {
    { 4150, 100 }, { 4050, 90 }, { 3960, 80 }, { 3890, 70 }, { 3830, 60 },
    { 3780, 50 },  { 3740, 40 }, { 3700, 30 }, { 3660, 20 }, { 3600, 10 },
    { 3450, 5 },   { 3300, 0 },
  };
  if (mv >= CURVE[0].mv) return 100;
  for (size_t i = 1; i < sizeof(CURVE) / sizeof(CURVE[0]); i++) {
    if (mv >= CURVE[i].mv) {  // interpolacion lineal dentro del tramo
      int dmv = CURVE[i - 1].mv - CURVE[i].mv;
      int dp = CURVE[i - 1].pct - CURVE[i].pct;
      return CURVE[i].pct + (int)((mv - CURVE[i].mv) * dp / dmv);
    }
  }
  return 0;
}

static void refreshPower() {
  uint32_t now = millis();
  if (powerCacheT && now - powerCacheT < 2000) return;
  powerCacheT = now ? now : 1;
  if (!pmuOk) { cachedPct = -1; cachedCharging = false; cachedUsb = true; return; }

  // La TENSION manda, y el medidor interno queda de reserva. El gauge del
  // AXP2101 necesita ciclos de carga completos para calibrarse y se queda
  // clavado: dejabas la placa cargando toda la noche, la desenchufabas y seguia
  // marcando bateria baja durante horas. La tension responde al momento.
  cachedCharging = pmu.isCharging();

  int pct = -1;
  uint16_t mv = pmu.getBattVoltage();
  if (mv > 2500) {
    // Compensacion de la resistencia interna: cargando, la corriente que entra
    // sube la tension en bornes (V_medida = V_celda + I x R_int) y el
    // porcentaje salia inflado; al quitar el cable caia de golpe. Con ~1 A y
    // una R_int tipica de 0,1 ohm el sobrevoltaje ronda los 120 mV.
    pct = pctFromMillivolts(mv);
  } else if (pmu.isBatteryConnect()) {
    int g = pmu.getBatteryPercent();
    if (g >= 0 && g <= 100) pct = g;
  }

  // --- Mientras carga, la tension no sirve para estimar la capacidad ---
  // El sobrevoltaje que mete la corriente de carga varia de forma continua (en
  // fase CV va decayendo), asi que ningun offset fijo acierta: la lectura se
  // inflaba y el porcentaje pegaba un salto al enchufar o desenchufar. En vez
  // de eso, al enchufar se congela el ultimo porcentaje medido en reposo (que
  // si es fiable) y se va sumando la carga por tiempo, con la capacidad de la
  // celda y la corriente util. Al desenchufar se vuelve a medir por tension.
  static int restingPct = -1;      // ultima lectura buena sin cargar
  static int chargeFromPct = -1;   // porcentaje al empezar a cargar
  static uint32_t chargeStartMs = 0;

  bool done = (pmu.getChargerStatus() == XPOWERS_AXP2101_CHG_DONE_STATE);

  if (!cachedCharging) {
    if (pct >= 0) restingPct = pct;
    chargeFromPct = -1;            // se reinicia para la proxima carga
  } else if (pct >= 0) {
    if (chargeFromPct < 0) {
      chargeFromPct = (restingPct >= 0) ? restingPct : pct;
      chargeStartMs = now;
    }
    if (done) {
      pct = 100;
    } else {
      // % por hora = corriente util / capacidad. Con 700 mA y 3000 mAh, ~23%/h.
      uint32_t mins = (now - chargeStartMs) / 60000UL;
      int ganado = (int)((uint32_t)BAT_CHARGE_MA_EFF * 100UL * mins / (BAT_CAPACITY_MAH * 60UL));
      pct = chargeFromPct + ganado;
      if (pct > 99) pct = 99;      // el 100% solo lo declara el chip (DONE)
    }
  }

  // Un unico -1 suelto solia hacer parpadear el icono: se mantiene la ultima
  // lectura buena y solo se da por ausente si falla dos veces seguidas.
  static uint8_t misses = 0;
  if (pct < 0) {
    if (cachedPct >= 0 && ++misses < 2) pct = cachedPct;
  } else {
    misses = 0;
  }

  cachedPct = pct;
  cachedUsb = pmu.isVbusIn();
}

int batPercent() { refreshPower(); return cachedPct; }

// Lecturas crudas, sin cache ni filtros: solo para el comando serie BAT.
uint16_t batVoltageMv() { return pmuOk ? pmu.getBattVoltage() : 0; }
bool batConnected() { return pmuOk ? pmu.isBatteryConnect() : false; }
int batGaugePercent() { return pmuOk ? pmu.getBatteryPercent() : -1; }

const char *batChargePhase() {
  if (!pmuOk) return "?";
  switch (pmu.getChargerStatus()) {
    case XPOWERS_AXP2101_CHG_TRI_STATE:  return "goteo";
    case XPOWERS_AXP2101_CHG_PRE_STATE:  return "pre";
    case XPOWERS_AXP2101_CHG_CC_STATE:   return "CC";
    case XPOWERS_AXP2101_CHG_CV_STATE:   return "CV";
    case XPOWERS_AXP2101_CHG_DONE_STATE: return "llena";
    default:                             return "parada";
  }
}
bool batCharging() { refreshPower(); return cachedCharging; }
bool usbPresent() { refreshPower(); return cachedUsb; }

void pwrSetup() {
  if (!pmuOk) return;
  pmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
  pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
  pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ);
  pmu.clearIrqStatus();
}

bool pwrShortPressed() {
  if (!pmuOk) return false;
  pmu.getIrqStatus();
  bool hit = pmu.isPekeyShortPressIrq();
  if (hit) pmu.clearIrqStatus();
  return hit;
}

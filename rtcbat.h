#pragma once
#include <Arduino.h>

// RTC PCF85063: hora persistente mientras la placa tenga alimentacion
bool rtcBegin();
uint32_t rtcEpoch();             // segundos unix; 0 si el RTC no es valido
void rtcSetEpoch(uint32_t e);

// PMU AXP2101: estado de la bateria
bool batBegin();
void pmuEnablePanel();           // enciende BLDO1 (OLED VDD 3.3V); llamar antes de gfx->begin()
// Datos de la celda y consumos, usados para estimar autonomia y tiempo de carga.
#define BAT_CAPACITY_MAH 3000   // LiPo 1S de la placa
#define BAT_DRAIN_MA 92         // consumo medio medido en un ciclo real de 23h:
                                // 100%->28%. En reposo con la pantalla atenuada
                                // son ~60 mA; jugando con ella encendida, ~115.
                                // 92 es la media de un dia de uso normal.
#define BAT_CHARGE_MA_EFF 760   // corriente util de carga: se piden 1000 mA, pero
                                // la fase final (CV) baja el ritmo. Medido: del
                                // 28% al 100% en ~2h51m -> unos 758 mA de media.

int batPercent();
uint16_t batVoltageMv();   // tension real de la bateria (0 = sin lectura)
bool batConnected();       // lo que opina el PMU sobre si hay bateria
int batGaugePercent();     // porcentaje del medidor interno, sin filtrar (-1 si no)
const char *batChargePhase();  // fase del cargador: CC / CV / llena / parada...                // 0-100, -1 si no hay bateria conectada
bool batCharging();
bool usbPresent();

// boton PWR del AXP2101: pulsacion larga 4s = apagado fisico (RTC sigue vivo);
// la pulsacion corta la captura el firmware (pantalla on/off)
void pwrSetup();
bool pwrShortPressed();  // sondear en el loop

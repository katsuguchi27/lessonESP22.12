#include <Arduino.h>
#include "esp_rom_sys.h"

#define DEBUG_MODE    0    // 1: тестові секунди, 0: реальний час
#define WDT_TEST      0      // 1: перевірка watchdog

constexpr uint32_t RELAY_PIN = 4;
constexpr bool RELAY_ON = HIGH;   // LOW, якщо реле з активним низьким рівнем
constexpr bool RELAY_OFF = !RELAY_ON;

#if DEBUG_MODE
  constexpr uint8_t PERIOD_S = 20; 
  constexpr uint8_t ON_TIME_S = 5;
#else
  constexpr uint32_t PERIOD_S = 3600;   // 1 година
  constexpr uint32_t ON_TIME_S = 900;    // 15 хвилин
#endif

constexpr uint32_t OFF_TIME_S = PERIOD_S - ON_TIME_S;
// watchdog чекає довше за найдовшу фазу
constexpr uint32_t WDT_TIME_S = (ON_TIME_S > OFF_TIME_S ? ON_TIME_S : OFF_TIME_S) + 5;
constexpr uint32_t US_PER_S = 1000000ULL;

hw_timer_t *fanTimer = NULL;
hw_timer_t *wdtTimer = NULL;
volatile bool relayState = true;

// Перемикання реле
void IRAM_ATTR onFanTimer() {
  relayState = !relayState;
  digitalWrite(RELAY_PIN, relayState ? RELAY_ON : RELAY_OFF);

  uint32_t seconds = relayState ? ON_TIME_S : OFF_TIME_S;
  timerAlarm(fanTimer, seconds * US_PER_S, true, 0);

  timerWrite(wdtTimer, 0);                 // вказуємо watchdog, що ми ще живі
  esp_rom_printf("Relay %s\n", relayState ? "ON" : "OFF");

#if WDT_TEST
  timerStop(fanTimer);                     // імітація збою
#endif
}

// Спрацьовує, якщо реле перестало перемикатися
void IRAM_ATTR onWatchdog() {
  esp_rom_printf("Watchdog reset!\n");
  esp_rom_software_reset_system();
}

void setup() {
  Serial.begin(115200);
  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);

  wdtTimer = timerBegin(1000000);          // 1 МГц частота читання таймера watchdog
  timerAttachInterrupt(wdtTimer, onWatchdog);

  fanTimer = timerBegin(1000000);          // 1 МГц частота читання таймера реле
  timerAttachInterrupt(fanTimer, onFanTimer);

  digitalWrite(RELAY_PIN, RELAY_ON);       // починаємо з увімкнення
  Serial.println("Relay ON");

  timerWrite(wdtTimer, 0);                 // відлік з нуля таймера watchdog
  timerWrite(fanTimer, 0);                 // відлік з нуля таймера реле
  // timerAlarm(таймер, тіки, повторювати, кількість повторів: 0 = без обмежень)
  timerAlarm(wdtTimer, WDT_TIME_S * US_PER_S, false, 0);
  timerAlarm(fanTimer, ON_TIME_S * US_PER_S, true, 0);
}

void loop() {
  //Всю роботу виконують апаратні таймери
}

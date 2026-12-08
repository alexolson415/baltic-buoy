// =====================================================================
// bringup-esp32 — BB-BUP Step 2: prove the MCU is alive and identify it
// =====================================================================
// Program folder : firmware/src/bringup-esp32/
// Environments   : c3-bringup-esp32, c6-bringup-esp32 (platformio.ini)
// Procedure      : BB-FW Rev B Step 5; results go on a BB-TST record
// Change         : banner reprinted on demand (any key) and heartbeat made
//                  non-blocking. Logged in BB-LOG-004; to be absorbed into
//                  BB-FW Rev C Step 5.
//
// WHAT IT PROVES
//   The chip boots, runs code, and reports WHO it is (chip model, MAC),
//   WHICH firmware it runs (fw_version), and WHY it last restarted.
//   Each line is a field you can copy onto the test record.
//
// HOW AN ARDUINO PROGRAM RUNS
//   The Arduino core supplies main(): it starts FreeRTOS, calls setup()
//   once, then calls loop() forever. The board runs this on its own; the
//   laptop is only needed to flash it and to read the serial output.
//
// HOW TO READ THE BANNER
//   Open the serial monitor and press any key. The banner is printed again
//   on every key press, so it can always be captured for the record.
// =====================================================================

#include <Arduino.h>      // core API: Serial, millis(), delay(), ESP object
#include <esp_mac.h>      // esp_read_mac(): read the factory MAC from eFuse
#include <esp_system.h>   // esp_reset_reason(): why the chip last restarted

// FW_VERSION is normally injected at build time by scripts/fw_version.py
// (from `git describe`). This fallback keeps the program compiling if the
// script is ever missing. "unknown" in the banner is itself a red flag.
#ifndef FW_VERSION
#define FW_VERSION "unknown"
#endif

// Heartbeat period in milliseconds.
static const uint32_t ALIVE_PERIOD_MS = 2000;

// Translate the chip's reset-cause code into words. This becomes useful
// later: a "watchdog" or "brownout" reset on the bench or the water is
// evidence of a fault (power sag, hung code) that would otherwise be
// invisible. `static` = only used in this file.
static const char* resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "power-on";
    case ESP_RST_SW:        return "software";
    case ESP_RST_PANIC:     return "panic";        // crash / exception
    case ESP_RST_INT_WDT:                          // fall through: all
    case ESP_RST_TASK_WDT:                         // three are watchdog
    case ESP_RST_WDT:       return "watchdog";     // resets
    case ESP_RST_DEEPSLEEP: return "deep-sleep wake";
    case ESP_RST_BROWNOUT:  return "brownout";     // supply dipped too low
    default:                return "other";
  }
}

// ---- identification banner: copy these lines onto the test record ----
// Printed once at boot and again whenever a key is received (see loop()).
// The reset reason stays the one from the last restart, so a reprint
// reports the same values as the boot banner, apart from free heap.
static void printBanner() {
  // Read the factory-programmed MAC. It should match the SER= value from
  // `pio device list` and the MAC esptool prints during upload.
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);

  Serial.println("=== BB bring-up: esp32 ===");
  // Must equal the git tag for a recorded test, and never end in -dirty.
  Serial.printf("fw_version : %s\n", FW_VERSION);
  // Settles which physical board this is (ESP32-C3 vs ESP32-C6).
  Serial.printf("chip       : %s rev %d\n", ESP.getChipModel(), ESP.getChipRevision());
  // %02X = two-digit uppercase hex, zero-padded.
  Serial.printf("mac        : %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  // Flash size as configured for the build. esptool's "Embedded Flash"
  // line at upload is the hardware reading; the two should agree.
  Serial.printf("flash      : %lu bytes\n", (unsigned long)ESP.getFlashChipSize());
  Serial.printf("reset      : %s\n", resetReason());
  // Free RAM: a baseline to compare against later programs.
  Serial.printf("free heap  : %lu bytes\n", (unsigned long)ESP.getFreeHeap());
}

void setup() {
  // Serial over the native USB-C port (C3 build flags in platformio.ini).
  Serial.begin(115200);

  // Wait up to 3 s for USB to come up, but never block forever: a deployed
  // unit has no laptop attached. On the C3's native USB, Serial reports
  // ready once the host's USB is active, which is usually before a monitor
  // has opened the port, so this boot banner is often lost (BB-LOG-004).
  // The on-demand reprint in loop() is the reliable way to read it.
  // (Subtracting millis() values stays correct even when the counter wraps.)
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) { delay(10); }

  printBanner();
}

void loop() {
  // Any received character: discard the input and reprint the banner.
  if (Serial.available() > 0) {
    while (Serial.available() > 0) { Serial.read(); }
    printBanner();
  }

  // Heartbeat every 2 s: proves the program keeps running after boot.
  // Timed with millis() rather than delay(), so key presses are answered
  // straight away. %lu prints an unsigned long.
  static uint32_t lastAlive = 0;
  uint32_t now = millis();
  if (now - lastAlive >= ALIVE_PERIOD_MS) {
    lastAlive = now;
    Serial.printf("alive %lu s\n", (unsigned long)(now / 1000));
  }

  delay(10);  // yield; keeps the loop from spinning at full speed
}

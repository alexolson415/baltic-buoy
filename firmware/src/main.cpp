// =====================================================================
// main.cpp — Baltic Buoy firmware (BB-FW), skeleton
// =====================================================================
// PURPOSE AT THIS STAGE
//   1. Prove that the pinned platform and all four libraries resolve
//      and compile together (a "dependency smoke test").
//   2. Print a version banner at boot, so every test record can show
//      which firmware build was actually running on the unit.
//
// HOW AN ARDUINO PROGRAM RUNS
//   There is no main() here. The Arduino core provides it. On the
//   ESP32 it starts FreeRTOS, runs setup() ONCE, then calls loop()
//   repeatedly for as long as the board has power. The board runs this
//   program on its own: the laptop is only needed to upload it and to
//   read the serial output.
// =====================================================================

// #include copies a header file in before compiling. Headers declare
// what a library offers: its classes, functions and constants.
#include <Arduino.h>            // core API: Serial, delay(), millis(), pins
#include <RadioLib.h>           // LoRa radio driver (SPI bus)
#include <OneWire.h>            // 1-Wire bus protocol
#include <DallasTemperature.h>  // DS18B20 temperature sensor, uses OneWire
#include <TinyGPSPlus.h>        // NMEA parser for the GPS module (UART)
// The four library headers are unused for now. Including them forces
// the compiler to process them, which proves the pinned versions build
// against this core. Unused code is dropped at link time, so it costs
// no flash space.


// setup() runs once, immediately after power-on or reset.
void setup() {
  // Start the serial port. With ARDUINO_USB_CDC_ON_BOOT=1 (see
  // platformio.ini) this is the USB-C cable, which appears on the
  // laptop as /dev/ttyACM0.
  Serial.begin(115200);

  // ESP32-C3 USB QUIRK: after a reset, the USB connection re-enumerates
  // (Linux sees the device disappear and come back). Anything printed
  // during that gap is lost, including the banner we need as evidence.
  // So wait until the serial monitor is connected, but give up after
  // 3000 ms. The timeout matters: deployed on the buoy with no laptop
  // attached, the firmware must still boot.
  //   millis()  milliseconds since boot (unsigned long; the subtraction
  //             form below stays correct even when the counter wraps)
  //   !Serial   true while no host has the port open
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) {
    delay(10);  // short pause so the loop doesn't spin the CPU at 100%
  }

  // VERSION BANNER. FW_VERSION is not defined anywhere in this file:
  // scripts/fw_version.py injects it at build time. The preprocessor
  // swaps the name for a text literal such as "fw-v0.1.0".
  // Expected output:   BB-FW fw-v0.1.0
  // Copy this line onto the test record. If it ends in "-dirty" or
  // reads "unknown", the build is not valid for a recorded test.
  Serial.print("BB-FW ");
  Serial.println(FW_VERSION);
}


// loop() runs repeatedly after setup() returns. Empty for now. Sensor
// reads, the radio, and sleep/duty-cycle logic will live here later.
void loop() {
}

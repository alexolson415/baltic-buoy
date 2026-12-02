# Baltic Buoy

An open-source environmental monitoring buoy for coastal Baltic waters near Tallinn, built and documented to a written acceptance standard: build traveler, traceable bill of materials, workmanship inspection, test records, non-conformance reports and a signed acceptance certificate.

**Status:** Bench v0.1, in bring-up. MCU boards on the bench; radio modules not yet sourced; nothing deployed.

## Hardware (v0.1)

| Role | Board |
|---|---|
| Node | Seeed XIAO ESP32-C3 |
| Base | Espressif ESP32-C6-DevKitC-1 |
| Radio | LoRa, SX1262 or SX1276 (868 MHz, ETSI EN 300 220, 1 % duty cycle) |
| First measurand | Water temperature (DS18B20) |

## Repository layout

```
docs/
  procedures/     controlled procedures (BB-FW, BB-BUP), revised by letter
  templates/      blank controlled forms (traveler, BOM, inspection, test, NCR, acceptance)
  session-logs/   BB-LOG records of bench and workstation sessions
records/
  BB-001/         completed paperwork for unit BB-001; never overwritten
firmware/
  platformio.ini  pinned platform and libraries; one environment per program per board
  DEPENDENCIES.txt  generated list of every resolved package
  scripts/        build helpers (version stamp)
  src/            one folder per bring-up program
```

## Build

Requires PlatformIO Core.

```bash
cd firmware
pio run -e c3-bringup-esp32                       # build
pio run -e c3-bringup-esp32 -t upload -t monitor  # flash and watch
```

Every build prints its git version at boot. Releases are tagged `fw-vMAJOR.MINOR.PATCH`; test records cite the tag. See `docs/procedures/BB-FW_firmware-repo-setup.md`.

## License

MIT. See `LICENSE`.

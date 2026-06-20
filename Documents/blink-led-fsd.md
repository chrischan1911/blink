# Blink LED Project — Functional Specification Document (FSD)

<!-- ============ FRONT MATTER ============ -->

## 1. System Overview

### Purpose

This project demonstrates basic GPIO output control and UART debugging on an ESP32-DevKitC-VE development board. Three LEDs at different blink frequencies provide visual indication of correct timing behavior, while UART debug messages confirm the green LED's state transitions. The primary purpose is educational — verifying that ESP-IDF toolchain, GPIO configuration, timer/PWM handling, and serial output all function correctly.

### Goals

- Configure three GPIO pins as outputs driving LEDs at precise 1 Hz, 2 Hz, and 3 Hz blink rates.
- Print debug messages to UART0 each time the green LED changes state (on/off).
- Build, flash, and monitor the firmware using ESP-IDF native tools.

### Non-Goals

- WiFi / BLE connectivity.
- OTA firmware updates.
- Configurable blink parameters at runtime.
- Power management or battery operation.

### High-Level System Flow

```
Power On → ESP32 boot → GPIO init (outputs) → Timer interrupt ticks every 1 ms
  → each tick, toggle LED states according to duty cycle → UART message on green edge change
```

## 2. System Architecture

### 2.1 Logical Architecture

The system consists of a single ESP32 application running one FreeRTOS task (or the default `app_main` loop) that:

1. Initializes three GPIO pins as push-pull outputs.
2. Uses hardware timers (ESP-IDF `timer.h`) or software timing (`esp_timer`) to generate precise blink intervals.
3. Toggles LED output states and writes UART messages when the green LED transitions.

### 2.2 Hardware / Platform Architecture

| Item | Specification |
|------|---------------|
| Dev board | ESP32-DevKitC-VE |
| MCU | ESP32 (Xtensa LX6, 240 MHz) |
| LEDs | Green on GPIO15, Yellow on GPIO14, Red on GPIO13 |
| UART | UART0 (default: TX=GPIO1, RX=GPIO3, 115200 baud) |
| Power | USB-C (dev board supply) |

Pinout summary:

| LED   | Color  | GPIO | Blink Freq | Duty Cycle |
|-------|--------|------|------------|------------|
| LED1  | Green  | 15   | 1 Hz       | 50%        |
| LED2  | Yellow | 14   | 2 Hz       | 50%        |
| LED3  | Red    | 13   | 3 Hz       | 50%        |

### 2.3 Software Architecture

- **Framework:** ESP-IDF (native, not Arduino)
- **Entry point:** `app_main()` — called by FreeRTOS boot sequence
- **Timing mechanism:** ESP-IDF `esp_timer` or hardware timer peripheral with a periodic callback
- **Blink logic:** Periodic callback compares current tick count against per-LED period counters; toggles outputs when thresholds are met
- **Logging:** `ESP_LOGI` / `printf` to UART0 via `esp_vfs_dev_uart_set_rx_tx` (default configuration)

### 2.4 Component Layering & Source Layout

This is a Low-complexity project — one MCU, no external protocols. The layering is minimal:

```
┌─ L2 · Application logic ──────────────────────
│   Blink Scheduler (per-LED state machines)
│                       ▼ depends on
├─ L1 · Interfaces ─────────────────────────────
│   GPIO Driver (esp_gpio) · UART Driver (esp_uart)
│                       ▼ depends on
├─ L0 · Foundation / platform ──────────────────
│   ESP-IDF ROM/SRAM · FreeRTOS · Xtensa CPU
└────────────────────────────────────────────────
```

Source layout convention:

- `main/` — application entry point (`main.c`) and blink logic module (`blink_scheduler.c` / `blink_scheduler.h`)
- `led/` — LED abstraction (`led.c` / `led.h`) wrapping GPIO set/get
- `CMakeLists.txt` or `idf_component.yml` — ESP-IDF project build config

Lower layers (ESP-IDF drivers, FreeRTOS) are provided by the SDK; this project only implements the L2 application logic. Each module is its own file to allow independent review and testing.

## 3. Implementation Phases

### Phase 1 — GPIO LED Drivers (Foundation)

**Scope:** Initialize all three GPIO pins as outputs with known start state (LEDs off). Verify each LED illuminates correctly when driven high.

**Deliverables:**
- `led.c`/`led.h` module with init, set_state functions for each LED
- GPIO configuration in `sdkconfig` / `menuconfig`

**Exit criteria:** All three LEDs can be individually controlled via `led_set()`; measured output voltage at each pin is ~3.3 V (high) and ~0 V (low).

### Phase 2 — Blink Scheduler (Core Feature)

**Scope:** Implement periodic blink logic for all three LEDs at their specified frequencies.

**Deliverables:**
- Blink scheduler using timer interrupt or `esp_timer` API
- Configuration constants for each LED's frequency and duty cycle

**Exit criteria:** Oscilloscope or multimeter confirms: Green toggles at 1 Hz, Yellow at 2 Hz, Red at 3 Hz, all with ~50% duty cycle. No missed ticks over a 60-second observation window.

### Phase 3 — UART Debug Output (Observability)

**Scope:** Add debug logging for green LED state transitions.

**Deliverables:**
- UART messages: `"Green LED is now on."` and `"Green LED is now off."`
- Messages printed only on actual state change (no duplicate prints while steady-state)

**Exit criteria:** `idf.py monitor` shows exactly one "on"/"off" message per green LED transition, at 1-second intervals. No extraneous log lines related to the blink logic.

## 4. Risks, Assumptions & Dependencies

### Risks

| Risk | Likelihood | Impact | Mitigation |
|------|-----------|--------|------------|
| GPIO15 is strapped to ADC2; WiFi may interfere if added later | Low (no WiFi here) | Medium | Document GPIO15 quirk; avoid WiFi stacks if project expands |
| Timer resolution insufficient for accurate 3 Hz blink | Very low | Low | ESP-IDF hardware timers provide sub-millisecond resolution at 80 MHz APB clock |
| UART output blocks on full FIFO buffer | Low | Low | Use non-blocking `esp_rom_printf` or check buffer availability before write |

### Assumptions (marked `(assumed)`)

- LEDs are wired with anode to the GPIO pin and cathode to GND through a current-limiting resistor (`assumed` — resistor value not specified).
- UART0 is at its factory default pins (TX=GPIO1, RX=GPIO3) and baud rate 115200 (`assumed`).
- LEDs are active-high: GPIO logic 1 = LED on (`assumed` from "logic 1" wording in blink.md).
- All three blink frequencies start simultaneously at boot (`assumed`).

### Dependencies

| Dependency | Version / Source | Notes |
|-----------|-----------------|-------|
| ESP-IDF | v5.x (stable) | Required for `esp_timer` and modern GPIO API |
| ESP32-DevKitC-VE hardware | — | Specific pin mapping assumed correct per board datasheet |
| USB cable with data lines | — | For flashing and UART monitoring |

## 4. Blink Scheduler (L2 Application Logic)

### Purpose

The blink scheduler is the core application logic: it drives the on/off state of each LED at its specified frequency based on elapsed time since boot.

### Requirements

- **FR-1.1** [Must]: The system shall toggle the Green LED (GPIO15) at 1 Hz (period = 1000 ms, high for 500 ms, low for 500 ms).
- **FR-1.2** [Must]: The system shall toggle the Yellow LED (GPIO14) at 2 Hz (period = 500 ms, high for 250 ms, low for 250 ms).
- **FR-1.3** [Must]: The system shall toggle the Red LED (GPIO13) at 3 Hz (period = 333 ms, high for ~167 ms, low for ~167 ms). All three remaining ms per cycle compensate to maintain average 50% duty over each full period.
- **FR-1.4** [Must]: Each LED shall begin blinking immediately after boot, with initial state off (GPIO logic 0).
- **FR-1.5** [Should]: The scheduler shall use a timer-based approach (not busy-wait delays) to allow potential future extension without blocking other operations.

### Decision Logic

A single periodic callback fires every 1 ms. Each LED has an independent counter:

```c
// For each LED i:
led_i.tick_count += 1;           // increments every 1 ms tick
if (led_i.tick_count >= period_ms / 2) {
    led_toggle(led_i.pin);
    led_i.tick_count = 0;
}
```

The Green LED's state change triggers a UART print.

### Failure Modes & Safe States

| Failure | Response |
|---------|----------|
| Timer callback crashes | FreeRTOS watchdog (if configured) resets the task; LEDs stop blinking — obvious visual failure |
| GPIO initialization fails | `esp_gpio_set_direction()` returns error; application logs fault and loops in place (LEDs remain off) |

### Constants & Tunables

```c
#define LED_GREEN_PIN    15
#define LED_YELLOW_PIN   14
#define LED_RED_PIN      13

#define GREEN_PERIOD_MS  1000  // 1 Hz
#define YELLOW_PERIOD_MS 500   // 2 Hz
#define RED_PERIOD_MS    333   // 3 Hz (with 1 ms quantization)

#define TICK_INTERVAL_US 1000  // 1 ms timer tick
```

## 5. GPIO LED Interface (L1)

### Purpose

The GPIO LED interface abstracts the ESP-IDF GPIO driver, providing a simple `led_set(pin, state)` API for all three LEDs.

### Requirements

- **FR-2.1** [Must]: The system shall configure GPIO13, GPIO14, and GPIO15 as push-pull outputs with `esp_gpio_set_direction()`.
- **FR-2.2** [Must]: `led_set(pin, STATE_HIGH)` shall drive the specified pin to logic 1 (~3.3 V).
- **FR-2.3** [Must]: `led_set(pin, STATE_LOW)` shall drive the specified pin to logic 0 (~0 V).
- **NFR-2.1** [Should]: The GPIO abstraction shall isolate application code from ESP-IDF GPIO API version changes.

### Configuration

Pin mapping is defined in the LED module's header (see Constants table in §4). No runtime configuration — pins are fixed at compile time.

### Failure Modes & Recovery

| Failure | Recovery |
|---------|----------|
| Pin already claimed by another peripheral | `esp_gpio_set_direction()` returns `ESP_ERR_INVALID_ARG`; application should log and halt |
| GPIO matrix failure (hardware fault) | Undetectable in software; physical measurement required |

## 6. UART Debug Interface (L1)

### Purpose

Provides human-readable debug output on UART0 to indicate the Green LED's state transitions, enabling quick visual verification without an oscilloscope.

### Requirements

- **FR-3.1** [Must]: When the Green LED transitions to logic 1 (on), the system shall print: `"Green LED is now on."`
- **FR-3.2** [Must]: When the Green LED transitions to logic 0 (off), the system shall print: `"Green LED is now off."`
- **FR-3.3** [Must]: Messages shall be printed exactly once per state transition — no duplicate prints while the LED remains in a steady state.
- **FR-3.4** [Must]: UART0 operates at 115200 baud, 8 data bits, 1 stop bit, no parity (default ESP-IDF configuration).

### Protocol / Wire Format

Standard serial terminal output. No framing protocol — plain ASCII text lines terminated by `\r\n`.

### Handlers / Flow

```
Timer tick → blink scheduler detects green edge change
  → compare current_state vs previous_state
  → if different: esp_log_write("Green LED is now on/off.")
  → update previous_state = current_state
```

### Failure Modes & Recovery

| Failure | Recovery |
|---------|----------|
| UART TX FIFO full | `esp_rom_printf` blocks until space available; blink timing unaffected (decoupled) |
| Monitor not connected | Messages are dropped silently on the TX side; no impact on LED behavior |

## 7. Operational Procedures

### Flashing the Device

```bash
# Build
idf.py build

# Flash to device (adjust port as needed)
idf.py -p /dev/ttyUSB0 flash

# Monitor output
idf.py -p /dev/ttyUSB0 monitor
```

### Configuration

No runtime configuration. All parameters are compile-time constants defined in `blink_scheduler.h`. To change frequencies or pins, edit the constants and rebuild.

### Normal Operation

1. Connect USB cable to ESP32-DevKitC-VE.
2. Press the `EN` (enable) button to reset the board.
3. Observe three LEDs blinking at different rates.
4. Watch UART monitor for green LED state transition messages.

### Recovery

If the board becomes unresponsive:
1. Press `EN` button to reset.
2. If reset does not recover, re-flash via `idf.py flash`.
3. Verify boot log output in monitor for error messages.

## 8. Verification & Validation

### 8.0 Test Architecture

#### Test Tiers (Embedded)

| Tier | Runs on | Speed | Catches |
|------|---------|-------|---------|
| **host** | Dev machine, plain `gcc` | ms, every commit | Blink scheduler pure logic: period calculations, state transition detection |
| **target** | ESP32, real ESP-IDF | seconds, pre-merge | GPIO toggling, UART output timing, timer interrupt behavior |
| **bench** | Device + oscilloscope/serial terminal | minutes, pre-release | End-to-end: actual LED blink rates, message correctness, no missed transitions over long runs |

#### Tier Mapping to Layers

| Layer | host tier | target tier | bench tier |
|-------|-----------|-------------|------------|
| L2 Blink Scheduler | Pure-function tests of period/state logic | Timer callback behavior on real hardware | Measured blink frequency accuracy |
| L1 GPIO Interface | — | `led_set()` verified with multimeter | N/A |
| L1 UART Interface | — | UART message content and timing | N/A |
| L0 Foundation | — (transitive) | — (transitive) | — (transitive) |

### 8.1 Acceptance Tests

| # | Objective | Preconditions | Steps | Expected Result |
|---|-----------|--------------|-------|-----------------|
| AT-01 | Verify Green LED blink rate | Board powered, connected to monitor | Observe Green LED for 10 seconds | Exactly 10 on/off transitions; messages appear at 1-second intervals |
| AT-02 | Verify Yellow LED blink rate | Board powered | Observe Yellow LED for 10 seconds | Exactly 20 on/off transitions (2 Hz × 10 s) |
| AT-03 | Verify Red LED blink rate | Board powered | Observe Red LED for 10 seconds | Exactly 30 on/off transitions (3 Hz × 10 s), approximated with 1 ms timer resolution |
| AT-04 | Verify UART debug messages | Monitor connected via `idf.py monitor` | Watch output for 10 seconds | Messages alternate "Green LED is now on." / "Green LED is now off." exactly every 1 second, no duplicates |
| AT-05 | Verify build and flash workflow | ESP-IDF v5.x installed, USB cable connected | `idf.py build && idf.py flash` | Build succeeds with zero warnings/errors; firmware runs immediately on next boot |

### 8.2 Traceability

Traceability is generated — see `tests/coverage-matrix.md` (component × tier) and `tests/gaps.md` (uncovered requirements), produced by the traceability tool from the requirement IDs in these chapters and the test specs.

The linkage between this FSD's requirements and test cases:

| Requirement | Test(s) |
|------------|---------|
| FR-1.1 Green LED 1 Hz | AT-01, target-tier scheduler logic test |
| FR-1.2 Yellow LED 2 Hz | AT-02, target-tier scheduler logic test |
| FR-1.3 Red LED 3 Hz | AT-03, target-tier scheduler logic test |
| FR-1.4 LEDs off at boot | AT-01–AT-03 (initial state) |
| FR-1.5 Timer-based scheduling | host-tier unit test of scheduler API |
| FR-2.1 GPIO init | target-tier gpio driver test |
| FR-2.2/2.3 led_set() | target-tier gpio driver test |
| FR-3.1 "Green LED is now on." | AT-04, bench-tier UART capture |
| FR-3.2 "Green LED is now off." | AT-04, bench-tier UART capture |
| FR-3.3 No duplicate prints | AT-04, host-tier state-dedup unit test |
| FR-3.4 UART config | AT-05 (implicit in successful monitor) |

## Appendices

### A. Project File Structure (Target Layout)

```
blink/
├── CMakeLists.txt              # ESP-IDF project root build file
├── sdkconfig.defaults          # Default ESP-IDF configuration
├── main/
│   ├── CMakeLists.txt          # Component build file
│   ├── app.c                   # app_main() entry point
│   ├── blink_scheduler.h       # Scheduler API + constants
│   ├── blink_scheduler.c       # Timer callback + period logic
│   ├── led.h                   # LED abstraction API
│   └── led.c                   # GPIO wrapper implementation
├── docs/
│   └── blink-led-fsd.md        # This FSD
└── tests/
    ├── coverage-matrix.md       # Generated: requirement × tier coverage
    └── gaps.md                  # Generated: requirements with no test
```

### B. Timing Derivation

| LED | Freq (Hz) | Period (ms) | Half-period (ms) | Timer ticks per half |
|-----|-----------|-------------|-------------------|----------------------|
| Green | 1 | 1000 | 500 | 500 |
| Yellow | 2 | 500 | 250 | 250 |
| Red | 3 | 333.33… | 166.67… | 166 (high), 167 (low) alternates to average 50% |

The Red LED's 333 ms period is an approximation of the exact 333.33… ms required for 3 Hz at 1 ms timer resolution. Over one full cycle (166 ms high + 167 ms low), the duty cycle is exactly 50%. The timing error relative to the true 3 Hz period is 0.33 ms — negligible for visual observation.

### C. ESP-IDF API References

- `esp_timer_create()` / `esp_timer_start_periodic()` — timer setup
- `esp_timer_get_time()` — monotonic time source
- `gpio_set_direction()` / `gpio_set_level()` — GPIO output control
- `ESP_LOGI()` — structured log to UART

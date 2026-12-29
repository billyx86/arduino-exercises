# arduino-exercises

A repository of code I use for my Arduino projects. Each sketch lives in its
own folder (`<sketch>/<sketch>.ino`) and opens directly in the Arduino IDE.

## Sketches

| Sketch | What it does | Pins | Serial (9600) |
| --- | --- | --- | --- |
| [01-digitalInputs](01-digitalInputs/) | Two momentary buttons drive one LED (latching, debounced ~30 ms): button A turns it on, button B turns it off. | LED 5, button A 8 (pull-up), button B 9 (pull-up) | — |
| [analogRead](analogRead/) | Reads an analog pin and prints the corresponding 0–5 V voltage twice a second. | A3 | voltage, e.g. `2.31v read on pin 17` |
| [dimmableLED](dimmableLED/) | A potentiometer sets an LED's PWM brightness live; a small dead zone stops flicker at zero. | pot A3, LED 9 (PWM) | brightness 0–255 |
| [potentiometerRead](potentiometerRead/) | A potentiometer switches an LED with hysteresis: turns on above 4.1 V, off below 3.9 V. | pot A3, LED 9 | voltage, with a note when the LED turns on |
| [serialMonitorInput](serialMonitorInput/) | Type a number (1–100) in the Serial Monitor and the LED blinks that many times. | LED 5 | prompt, then `Blinking N times...` |
| [stringRead](stringRead/) | Type a colour (`red`, `green` or `blue`) and that RGB LED channel blinks for five seconds. | red 2, green 4, blue 6 | prompt, then `Blinking red...` etc. |

Target board is the Arduino Uno (10-bit ADC, PWM on pin 9); any board with the
same pin-out will work. All serial output is at 9600 baud.

## Building / compiling

**Arduino IDE** — File → Open, pick the sketch folder. Select
*Boards → Arduino Uno*, then *Sketch → Verify/Compile*.

**arduino-cli** (headless, pinned to `1.5.1`):

CI pins `arduino-cli` `1.5.1` in
[.github/workflows/ci.yml](.github/workflows/ci.yml) for reproducible builds
and to avoid breakage from upstream CLI flag or default changes. Use `1.5.1`
locally to match CI (other recent 1.x releases should also work):

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:uno <sketch>/<sketch>
```

## Testing

Use the root [Makefile](Makefile) to run the test suites (or compile every
sketch):

```sh
make test       # run everything: validate + host serial-read harness
make validate   # structural checks only (python3 tests/validate_sketches.py)
make harness    # host C++17 serial-read harness only (requires g++ and make)
make compile    # compile every sketch for Uno (mirrors CI; requires arduino-cli on PATH)
```

Or run the structural validator directly:

```sh
python3 tests/validate_sketches.py   # structural checks (layout, setup/loop, docs, serial-example drift)
```

### Serial-example drift guard (`SERIAL_EXAMPLE_LITERALS`)

`tests/validate_sketches.py` enforces a serial-example drift guard via the
`SERIAL_EXAMPLE_LITERALS` contract:

- **What it checks:** every backticked serial example in a sketch's `README.md`
  and in the top-level `README.md` `Serial` column is checked against the
  required literal substrings in `<sketch>/<sketch>.ino`.
- **Fail-closed contract:** any backticked serial example not listed in
  `SERIAL_EXAMPLE_LITERALS` fails validation (so new examples cannot silently
  bypass drift detection), and any contract entry no longer present in the docs
  also fails.
- **Adding a new example:** add the sketch (if new) and map the backticked
  example text to the tuple of required literal strings from
  `<sketch>/<sketch>.ino` inside `SERIAL_EXAMPLE_LITERALS` in
  `tests/validate_sketches.py`, then run:

  ```sh
  python3 tests/validate_sketches.py
  ```

### Host-compiled serial-read harness (`tests/serial-read-harness/`)

A standalone C++17 host test harness exercises the bounded serial-read
functions directly without hardware or `arduino-cli`:

```sh
make -C tests/serial-read-harness test
```

- **What it covers:** `#include`s `stringRead/stringRead.ino`
  (`readColourInput()`) and `serialMonitorInput/serialMonitorInput.ino`
  (`readBlinkCount()`) verbatim against a minimal Arduino API shim
  (`tests/serial-read-harness/shim.hpp`) with a simulated `millis()`/`delay()`
  clock and scripted `Serial` byte arrival. Tests cover input timeouts,
  partial-line timeouts, CRLF and surrounding whitespace trimming, case
  folding, non-numeric input, and blink-count range validation.
- **Host-only:** this harness is separate from `tests/validate_sketches.py`
  (no hardware or `arduino-cli` required), runs in
  [.github/workflows/ci.yml](.github/workflows/ci.yml), and can be run locally
  with `g++` (C++17) and `make`.

Continuous Integration ([.github/workflows/ci.yml](.github/workflows/ci.yml))
runs `python3 tests/validate_sketches.py`, builds and runs
`tests/serial-read-harness/` with `g++` (C++17), and compiles **every** sketch
for the Uno with pinned `arduino-cli` `1.5.1` on every push and pull request.

## Layout

```
<sketch-name>/
  <sketch-name>.ino   # the sketch — folder name must match
  README.md           # what it does, pins, expected serial output
tests/
  validate_sketches.py
  serial-read-harness/  # standalone host C++17 tests for bounded serial reads
```

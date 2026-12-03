# 01-digitalInputs

Two momentary buttons drive one LED using latching press-edge detection.

- **Button A** (pin 8, internal pull-up) → turns the LED on (latching, debounced ~30 ms)
- **Button B** (pin 9, internal pull-up) → turns the LED off (latching, debounced ~30 ms)
- **LED** on pin 5

Wire each button between its pin and GND (the internal pull-up keeps the
input HIGH until the button is pressed), and the LED to pin 5 through a
~220 Ω resistor to GND.

There is no serial output. LED state is stored in bit 0 of `leds` and
updated only on debounced press edges (~30 ms lockout per button) rather
than live while held — holding a button down no longer overrides a
subsequent press on the other button.

# potentiometerRead

A potentiometer acts as a voltage threshold switch with hysteresis around
4.0 V: the LED turns on above 4.1 V, turns off below 3.9 V, and holds its
previous state in the 3.9–4.1 V band.

- **Potentiometer** on A3 (wiper to A3, outer legs to 5 V and GND)
- **LED** on pin 9, through a ~220 Ω resistor to GND
- **Serial** (9600 baud): the voltage once every 250 ms, with a note when
  the LED turns on above 4.1 V, e.g.
  `4.32, redPin set to HIGH: above 4.1v!`

With a 10 kΩ pot at 9600 baud the 3.9–4.1 V hysteresis band keeps the LED
from chattering when the wiper rests near the 4.0 V threshold.

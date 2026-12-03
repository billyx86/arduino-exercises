int ledPin = 5;
int buttonAPin = 8;
int buttonBPin = 9; // Assign buttons to pins

byte leds = 0; // Bit 0 holds the latched LED state (1 = on, 0 = off)

const unsigned long debounceMs = 30; // Ignore further edges for ~30 ms per button
int lastButtonA = HIGH;              // INPUT_PULLUP rests HIGH when released
int lastButtonB = HIGH;
unsigned long lastEdgeAMs = 0;       // Time (ms) of last accepted edge on Button A
unsigned long lastEdgeBMs = 0;       // Time (ms) of last accepted edge on Button B

void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(buttonAPin, INPUT_PULLUP);
  pinMode(buttonBPin, INPUT_PULLUP);
}

void loop() {
  unsigned long now = millis();

  // Detect a debounced edge on Button A; latch the LED bit on when pressed (HIGH -> LOW)
  int readingA = digitalRead(buttonAPin);
  if (readingA != lastButtonA && (now - lastEdgeAMs) >= debounceMs) {
    lastEdgeAMs = now;
    lastButtonA = readingA;
    if (readingA == LOW) {
      leds |= 0x01; // Turn on the LED when Button A (Pin 8) is pressed
    }
  }

  // Detect a debounced edge on Button B; clear the LED bit when pressed (HIGH -> LOW)
  int readingB = digitalRead(buttonBPin);
  if (readingB != lastButtonB && (now - lastEdgeBMs) >= debounceMs) {
    lastEdgeBMs = now;
    lastButtonB = readingB;
    if (readingB == LOW) {
      leds &= static_cast<byte>(~0x01); // Turn off the LED when Button B (Pin 9) is pressed
    }
  }

  digitalWrite(ledPin, (leds & 0x01) ? HIGH : LOW);
}

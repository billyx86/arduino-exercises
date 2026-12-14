String myColour {};
int redPin { 2 };
int greenPin { 4 };
int bluePin { 6 };
int delayTime { 5000 };
int inputTimeoutMs { 5000 };   // wait up to 5 s for input before re-prompting
int lineTimeoutMs { 2000 };    // wait up to 2 s for newline once input starts

// Wait (up to inputTimeoutMs) for a line from the Serial Monitor, read up to
// '\n' within lineTimeoutMs, strip whitespace and trailing '\r', and lower-case
// it so "Red", "RED" and " red " all work. Returns "" on timeout so loop() can
// re-prompt.
String readColourInput() {
  unsigned long start = millis();
  while (!Serial.available()) {
    if (millis() - start > static_cast<unsigned long>(inputTimeoutMs)) {
      Serial.println("No serial input detected, re-prompting...");
      return "";
    }
    delay(10);
  }

  String input {};
  bool gotNewline = false;
  unsigned long lineStart = millis();
  while (millis() - lineStart <= static_cast<unsigned long>(lineTimeoutMs)) {
    if (Serial.available()) {
      char c = static_cast<char>(Serial.read());
      if (c == '\n') {
        gotNewline = true;
        break;
      }
      input += c;
    } else {
      delay(10);
    }
  }

  if (!gotNewline) {
    Serial.println("Line incomplete (timed out waiting for newline), re-prompting...");
    return "";
  }

  input.trim();            // drop surrounding whitespace
  // CRLF lines leave a trailing '\r' before '\n'.
  if (input.endsWith("\r")) {
    input.remove(input.length() - 1);
  }
  input.toLowerCase();
  return input;
}

void setup() {
  Serial.begin(9600);
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);
}

void loop() {
  Serial.println("What colour LED would you like to blink? (red / green / blue)");
  myColour = readColourInput();
  if (myColour.length() == 0) {
    return;
  }

  if (myColour == "red") {
    Serial.println("Blinking red...");
    digitalWrite(redPin, HIGH);
    delay(delayTime);
    digitalWrite(redPin, LOW);
  } else if (myColour == "green") {
    Serial.println("Blinking green...");
    digitalWrite(greenPin, HIGH);
    delay(delayTime);
    digitalWrite(greenPin, LOW);
  } else if (myColour == "blue") {
    Serial.println("Blinking blue...");
    digitalWrite(bluePin, HIGH);
    delay(delayTime);
    digitalWrite(bluePin, LOW);
  } else {
    Serial.print("Sorry, I don't know the colour \"");
    Serial.print(myColour);
    Serial.println("\". Try red, green or blue.");
  }
}

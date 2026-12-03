int readPIN { A3 };
int delayTime { 250 };
float V2 {};
int redPin { 9 };
float highThreshold { 4.1f }; // turn LED on above 4.1 V
float lowThreshold { 3.9f };  // turn LED off below 3.9 V (hold state in 3.9-4.1 V band)
bool ledOn { false };

void setup() {
  pinMode(readPIN, INPUT);
  pinMode(redPin, OUTPUT);
  digitalWrite(redPin, LOW);
  Serial.begin(9600);
}

void loop() {
  V2 = (5./1023.) * analogRead(readPIN);

  // Hysteresis around 4.0 V stops the LED chattering when V2 hovers near the threshold.
  bool turnedOn = false;
  if (!ledOn && V2 > highThreshold) {
    ledOn = true;
    turnedOn = true;
    digitalWrite(redPin, HIGH);
  } else if (ledOn && V2 < lowThreshold) {
    ledOn = false;
    digitalWrite(redPin, LOW);
  }

  if (turnedOn) {
    Serial.print(V2);
    Serial.println(", redPin set to HIGH: above 4.1v!");
  } else {
    Serial.println(V2);
  }

  delay(delayTime);
}

int IN1 = 8;
int IN2 = 9;
int ENA = 10;
int SENSOR_PIN = 2;

int FORWARD_MS  = 20000; // 20 sec — pump water out (tank -> container)
int BACKWARD_MS = 60000; // 60 sec — full refill (container -> tank)
int PAUSE_MS    = 2000;

const int NO_WATER = HIGH; // INPUT_PULLUP: dry = HIGH, wet = LOW

void stopPump() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
}

void flushSerial() {
  while (Serial.available()) Serial.read();
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(SENSOR_PIN, INPUT_PULLUP);
  Serial.begin(9600);
  stopPump();
  delay(2000);
  Serial.println("Ready. Waiting for G...");
}

bool sensorDry() {
  // Debounce: sensor must read NO_WATER for 2 full seconds before we trust it
  for (int i = 0; i < 20; i++) {
    if (digitalRead(SENSOR_PIN) != NO_WATER) return false;
    delay(100);
  }
  return true;
}

void loop() {
  // Auto-refill: triggers once when sensor goes dry, resets when sensor is wet again
  static bool refilled = true; // start true so we don't refill on boot/reset until sensor first sees water
  if (digitalRead(SENSOR_PIN) != NO_WATER) {
    refilled = false; // sensor is wet — allow refill next time it goes dry
  }
  if (!refilled && sensorDry()) {
    Serial.println("SENSOR:EMPTY");
    Serial.println("Low water — refilling for 60 seconds");
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, 200);
    delay(BACKWARD_MS);
    stopPump();
    flushSerial();
    refilled = true;
    delay(PAUSE_MS);
    Serial.println("SENSOR:REFILL");
    Serial.println("Refill done. Waiting for G...");
    return;
  }

  // Pump forward when G received — only if not in refill state
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'G') {
      Serial.println("Triggered! Pumping tank -> container");
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
      analogWrite(ENA, 200);
      delay(FORWARD_MS);
      stopPump();
      flushSerial(); // discard any G's that queued up during the pump run
      delay(PAUSE_MS);
      Serial.println("Done.");

      // Check sensor right after pump — if dry, refill immediately
      if (digitalRead(SENSOR_PIN) == NO_WATER && !refilled) {
        Serial.println("SENSOR:EMPTY");
        Serial.println("Low water after pump — refilling for 60 seconds");
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, HIGH);
        analogWrite(ENA, 200);
        delay(BACKWARD_MS);
        stopPump();
        flushSerial();
        refilled = true;
        delay(PAUSE_MS);
        Serial.println("SENSOR:REFILL");
        Serial.println("Refill done. Waiting for G...");
      }
    }
  }
}

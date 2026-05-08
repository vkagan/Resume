int IN1 = 8;
int IN2 = 9;
int ENA = 10;
int SENSOR_PIN = 2;

int FORWARD_MS = 3000;
int BACKWARD_MS = 3000;
int PAUSE_MS = 3000;

const int NO_WATER = HIGH;

void pumpForward() {
  Serial.println("Running forward: tank -> container");
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 255);
  delay(FORWARD_MS);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
  Serial.println("Forward done");
}

void pumpBackward() {
  Serial.println("Running backward: container -> tank (refilling)");
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, 255);
  delay(BACKWARD_MS);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
  Serial.println("Refill done");
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(SENSOR_PIN, INPUT);
  Serial.begin(9600);
  Serial.println("Pump starting in 3 seconds...");
  delay(3000);
}

void loop() {
  int waterLevel = digitalRead(SENSOR_PIN);

  if (waterLevel == NO_WATER) {
    Serial.println("SENSOR:EMPTY");
    pumpBackward();
    delay(PAUSE_MS);
    Serial.println("SENSOR:REFILL");
  } else {
    pumpForward();
    delay(PAUSE_MS);
    pumpBackward();
    delay(PAUSE_MS);
  }
}

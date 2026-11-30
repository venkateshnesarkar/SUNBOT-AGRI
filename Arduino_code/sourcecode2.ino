#define BLYNK_TEMPLATE_ID "TMPL3zECf5EW7"
#define BLYNK_TEMPLATE_NAME "Esp32 Robot"
#define BLYNK_AUTH_TOKEN "3wDhPuOGDeOv91ujvk25UReFqbj6a2SR"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "123456";
char pass[] = "*********";
char auth[] = BLYNK_AUTH_TOKEN;

// ----- MOTOR DRIVER 1 (FRONT) -----
#define F_IN1 25
#define F_IN2 26
#define F_IN3 27
#define F_IN4 14
#define F_ENA 13   // Enable pin for front motors
#define F_ENB 12   // Enable pin for front motors

// ----- MOTOR DRIVER 2 (BACK) -----
#define B_IN1 16
#define B_IN2 17
#define B_IN3 18
#define B_IN4 19
#define B_ENA 21   // Enable pin for back motors
#define B_ENB 22   // Enable pin for back motors

// ----- MOTOR DRIVER 3 (LIFT) -----
#define LIFT_IN1 32
#define LIFT_IN2 33

// ---------- FUNCTION DECLARATIONS ----------
void moveForward();
void moveBackward();
void turnLeft();
void turnRight();
void stopAll();
void liftUp();
void liftDown();
void stopLift();
int getDistance();

void setup() {
  Serial.begin(115200);
  Blynk.begin(auth, ssid, pass);

  int pins[] = {F_IN1, F_IN2, F_IN3, F_IN4, B_IN1, B_IN2, B_IN3, B_IN4, LIFT_IN1, LIFT_IN2};
  for (int i = 0; i < 10; i++) pinMode(pins[i], OUTPUT);

  pinMode(F_ENA, OUTPUT);
  pinMode(F_ENB, OUTPUT);
  pinMode(B_ENA, OUTPUT);
  pinMode(B_ENB, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
}

BLYNK_WRITE(V0) { if (param.asInt() == 1) moveForward(); else stopAll(); }
BLYNK_WRITE(V1) { if (param.asInt() == 1) moveBackward(); else stopAll(); }
BLYNK_WRITE(V2) { if (param.asInt() == 1) turnLeft(); else stopAll(); }
BLYNK_WRITE(V3) { if (param.asInt() == 1) turnRight(); else stopAll(); }
BLYNK_WRITE(V4) { stopAll(); }
BLYNK_WRITE(V5) { if (param.asInt() == 1) liftUp(); else stopLift(); }
BLYNK_WRITE(V6) { if (param.asInt() == 1) liftDown(); else stopLift(); }
void loop() {
  Blynk.run();
}

 void moveForward() {
  Serial.println("Forward");
  analogWrite(F_ENA, speedValue);
  analogWrite(F_ENB, speedValue);
  analogWrite(B_ENA, speedValue);
  analogWrite(B_ENB, speedValue);

  digitalWrite(F_IN1, HIGH); digitalWrite(F_IN2, LOW);
  digitalWrite(F_IN3, HIGH); digitalWrite(F_IN4, LOW);
  digitalWrite(B_IN1, HIGH); digitalWrite(B_IN2, LOW);
  digitalWrite(B_IN3, HIGH); digitalWrite(B_IN4, LOW);
}

void moveBackward() {
  Serial.println("Backward");
  analogWrite(F_ENA, speedValue);
  analogWrite(F_ENB, speedValue);
  analogWrite(B_ENA, speedValue);
  analogWrite(B_ENB, speedValue);

  digitalWrite(F_IN1, LOW); digitalWrite(F_IN2, HIGH);
  digitalWrite(F_IN3, LOW); digitalWrite(F_IN4, HIGH);
  digitalWrite(B_IN1, LOW); digitalWrite(B_IN2, HIGH);
  digitalWrite(B_IN3, LOW); digitalWrite(B_IN4, HIGH);
}

void turnLeft() {
  Serial.println("Left");
  analogWrite(F_ENA, speedValue);
  analogWrite(B_ENA, speedValue);

  digitalWrite(F_IN1, LOW); digitalWrite(F_IN2, HIGH);
  digitalWrite(F_IN3, LOW); digitalWrite(F_IN4, LOW);
  digitalWrite(B_IN1, LOW); digitalWrite(B_IN2, HIGH);
  digitalWrite(B_IN3, LOW); digitalWrite(B_IN4, LOW);
}

void turnRight() {
  Serial.println("Right");
  analogWrite(F_ENB, speedValue);
  analogWrite(B_ENB, speedValue);

  digitalWrite(F_IN1, LOW); digitalWrite(F_IN2, LOW);
  digitalWrite(F_IN3, LOW); digitalWrite(F_IN4, HIGH);
  digitalWrite(B_IN1, LOW); digitalWrite(B_IN2, LOW);
  digitalWrite(B_IN3, LOW); digitalWrite(B_IN4, HIGH);
}

void stopAll() {
  Serial.println("Stop");
  int pins[] = {F_IN1, F_IN2, F_IN3, F_IN4, B_IN1, B_IN2, B_IN3, B_IN4};
  for (int i = 0; i < 8; i++) digitalWrite(pins[i], LOW);
  analogWrite(F_ENA, 0);
  analogWrite(F_ENB, 0);
  analogWrite(B_ENA, 0);
  analogWrite(B_ENB, 0);
}

void liftUp() {
  Serial.println("Lift Up");
  digitalWrite(LIFT_IN1, HIGH);
  digitalWrite(LIFT_IN2, LOW);
}

void liftDown() {
  Serial.println("Lift Down");
  digitalWrite(LIFT_IN1, LOW);
  digitalWrite(LIFT_IN2, HIGH);
}

void stopLift() {
  digitalWrite(LIFT_IN1, LOW);
  digitalWrite(LIFT_IN2, LOW);
}

int getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  duration = pulseIn(ECHO, HIGH);
  distance = duration * 0.034 / 2;
  Serial.print("Distance: ");
  Serial.println(distance);
  return distance;
}


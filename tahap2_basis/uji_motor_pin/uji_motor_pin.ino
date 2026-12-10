// Uji motor dengan pin wiring baru, tanpa encoder.
// Serial Monitor 115200. Kirim 'p'. ANGKAT RODA dari lantai.
// Tiap motor berputar maju 2 detik, jeda, mundur 2 detik. Catat roda mana yang bergerak.

const uint8_t EN[3]  = {8, 9, 10};
const uint8_t IN1[3] = {28, 30, 32};
const uint8_t IN2[3] = {29, 31, 33};

void motor(uint8_t i, int pwm) {
  if (pwm > 0)      { digitalWrite(IN1[i], HIGH); digitalWrite(IN2[i], LOW); }
  else if (pwm < 0) { digitalWrite(IN1[i], LOW);  digitalWrite(IN2[i], HIGH); }
  else              { digitalWrite(IN1[i], LOW);  digitalWrite(IN2[i], LOW); }
  analogWrite(EN[i], abs(pwm));
}

void uji() {
  for (uint8_t i = 0; i < 3; i++) {
    Serial.print(F("motor ")); Serial.print(i + 1); Serial.println(F(" maju"));
    motor(i, 200); delay(2000); motor(i, 0); delay(800);
    Serial.print(F("motor ")); Serial.print(i + 1); Serial.println(F(" mundur"));
    motor(i, -200); delay(2000); motor(i, 0); delay(800);
  }
  Serial.println(F("selesai"));
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(EN[i], OUTPUT); pinMode(IN1[i], OUTPUT); pinMode(IN2[i], OUTPUT);
    motor(i, 0);
  }
  Serial.println(F("Siap. Kirim 'p' untuk uji motor."));
}

void loop() {
  if (Serial.available() && Serial.read() == 'p') uji();
}

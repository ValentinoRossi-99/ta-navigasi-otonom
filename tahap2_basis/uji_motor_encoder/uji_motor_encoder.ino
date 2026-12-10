// Tahap 2a: uji arah motor dan encoder (loop terbuka, belum ada PID)
// Serial Monitor 115200, akhiran "Newline" atau "No line ending".
// Kirim 'p' = jalankan uji tiap motor, 'r' = baca encoder saat roda diputar tangan.
// ANGKAT RODA dari lantai selama uji.

// ISI SESUAI PEMASANGAN KABEL ANDA
const uint8_t EN[3]    = {6, 8, 5};      // ENA1, ENA2, ENA3
const uint8_t IN1[3]   = {24, 32, 22};
const uint8_t IN2[3]   = {25, 33, 23};
const uint8_t ENC_A[3] = {18, 2, 3};   // roda 1, 2, 3
const uint8_t ENC_B[3] = {28, 30, 29};

const int PWM_UJI = 255;                 // 0..255, naikkan kalau motor tidak berputar

volatile long hitung[3] = {0, 0, 0};

void isr0() { hitung[0] += digitalRead(ENC_B[0]) ? -1 : 1; }
void isr1() { hitung[1] += digitalRead(ENC_B[1]) ? -1 : 1; }
void isr2() { hitung[2] += digitalRead(ENC_B[2]) ? -1 : 1; }

long ambil(uint8_t i) {
  noInterrupts();
  long v = hitung[i];
  interrupts();
  return v;
}

void motor(uint8_t i, int pwm) {
  if (pwm > 0)      { digitalWrite(IN1[i], HIGH); digitalWrite(IN2[i], LOW); }
  else if (pwm < 0) { digitalWrite(IN1[i], LOW);  digitalWrite(IN2[i], HIGH); }
  else              { digitalWrite(IN1[i], LOW);  digitalWrite(IN2[i], LOW); }
  analogWrite(EN[i], abs(pwm));
}

void ujiMotor() {
  for (uint8_t i = 0; i < 3; i++) {
    for (int arah = 1; arah >= -1; arah -= 2) {
      noInterrupts(); hitung[i] = 0; interrupts();
      motor(i, arah * PWM_UJI);
      delay(1000);
      motor(i, 0);
      delay(200);
      Serial.print(F("motor ")); Serial.print(i + 1);
      Serial.print(arah > 0 ? F(" maju: ") : F(" mundur: "));
      Serial.println(ambil(i));
      delay(500);
    }
  }
  Serial.println(F("selesai"));
}

void bacaManual() {
  Serial.println(F("Putar roda dengan tangan, 10 detik. Format: roda1,roda2,roda3"));
  noInterrupts();
  for (uint8_t i = 0; i < 3; i++) hitung[i] = 0;
  interrupts();
  for (int k = 0; k < 50; k++) {
    Serial.print(ambil(0)); Serial.print(",");
    Serial.print(ambil(1)); Serial.print(",");
    Serial.println(ambil(2));
    delay(200);
  }
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(EN[i], OUTPUT);
    pinMode(IN1[i], OUTPUT);
    pinMode(IN2[i], OUTPUT);
    pinMode(ENC_A[i], INPUT_PULLUP);
    pinMode(ENC_B[i], INPUT_PULLUP);
    motor(i, 0);
  }
  attachInterrupt(digitalPinToInterrupt(ENC_A[0]), isr0, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[1]), isr1, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[2]), isr2, RISING);
  Serial.println(F("Siap. p = uji motor, r = baca encoder manual"));
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'p') ujiMotor();
    else if (c == 'r') bacaManual();
  }
}

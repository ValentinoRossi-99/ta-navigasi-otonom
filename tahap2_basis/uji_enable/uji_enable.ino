// Uji enable L298N: apakah pin EN benar-benar mengendalikan motor?
// Kirim 'e' di Serial Monitor 115200. ANGKAT RODA.
// Tiap motor diuji 3 kondisi, hitungan encoder dalam 1 detik:
//   EN_rendah : motor HARUS diam (hitungan sekitar 0)
//   EN_tinggi : motor berputar penuh
//   PWM_60    : harus jelas lebih lambat dari EN_tinggi

const uint8_t EN[3]    = {6, 8, 5};
const uint8_t IN1[3]   = {24, 32, 22};
const uint8_t IN2[3]   = {25, 33, 23};
const uint8_t ENC_A[3] = {18, 2, 3};   // roda 1, 2, 3
const uint8_t ENC_B[3] = {28, 30, 29};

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

void ukur(uint8_t i, const __FlashStringHelper* nama, int mode) {
  digitalWrite(IN1[i], HIGH);
  digitalWrite(IN2[i], LOW);
  if (mode == 0)      digitalWrite(EN[i], LOW);
  else if (mode == 1) digitalWrite(EN[i], HIGH);
  else                analogWrite(EN[i], 60);
  delay(700);
  noInterrupts(); hitung[i] = 0; interrupts();
  delay(1000);
  long c = ambil(i);
  digitalWrite(EN[i], LOW);
  digitalWrite(IN1[i], LOW);
  Serial.print(i + 1); Serial.print(","); Serial.print(nama); Serial.print(",");
  Serial.println(c);
  delay(500);
}

void uji() {
  Serial.println(F("motor,kondisi,hitungan_1_detik"));
  for (uint8_t i = 0; i < 3; i++) {
    ukur(i, F("EN_rendah"), 0);
    ukur(i, F("EN_tinggi"), 1);
    ukur(i, F("PWM_60"), 2);
  }
  Serial.println(F("selesai"));
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(EN[i], OUTPUT);
    pinMode(IN1[i], OUTPUT);
    pinMode(IN2[i], OUTPUT);
    pinMode(ENC_A[i], INPUT_PULLUP);
    pinMode(ENC_B[i], INPUT_PULLUP);
    digitalWrite(EN[i], LOW);
    digitalWrite(IN1[i], LOW);
    digitalWrite(IN2[i], LOW);
  }
  attachInterrupt(digitalPinToInterrupt(ENC_A[0]), isr0, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[1]), isr1, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[2]), isr2, RISING);
  Serial.println(F("Siap. Kirim 'e' untuk mulai."));
}

void loop() {
  if (Serial.available() && Serial.read() == 'e') uji();
}

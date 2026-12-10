// Diagnosa motor 3: tiap kanal driver dijalankan penuh, ketiga encoder dibaca sekaligus.
// Serial Monitor 115200. Kirim 'u' untuk mulai (sekitar 12 detik). ANGKAT RODA.
// Hasil: nilai absolut hitungan per detik untuk e1, e2, e3.

const uint8_t EN[3]    = {6, 8, 5};
const uint8_t IN1[3]   = {24, 32, 22};
const uint8_t IN2[3]   = {25, 33, 23};
const uint8_t ENC_A[3] = {18, 2, 3};
const uint8_t ENC_B[3] = {28, 30, 29};

volatile long h[3] = {0, 0, 0};

void isr0() { h[0] += digitalRead(ENC_B[0]) ? -1 : 1; }
void isr1() { h[1] += digitalRead(ENC_B[1]) ? -1 : 1; }
void isr2() { h[2] += digitalRead(ENC_B[2]) ? -1 : 1; }

void nol() { noInterrupts(); h[0] = h[1] = h[2] = 0; interrupts(); }

void ukur(uint8_t k, bool maju) {
  digitalWrite(IN1[k], maju ? HIGH : LOW);
  digitalWrite(IN2[k], maju ? LOW : HIGH);
  digitalWrite(EN[k], HIGH);
  delay(600);
  nol();
  delay(1000);
  long a, b, c;
  noInterrupts(); a = h[0]; b = h[1]; c = h[2]; interrupts();
  digitalWrite(EN[k], LOW);
  digitalWrite(IN1[k], LOW);
  digitalWrite(IN2[k], LOW);
  Serial.print(F("kanal ")); Serial.print(k + 1);
  Serial.print(maju ? F(" maju:   ") : F(" mundur: "));
  Serial.print(F("e1=")); Serial.print(abs(a));
  Serial.print(F(" e2=")); Serial.print(abs(b));
  Serial.print(F(" e3=")); Serial.println(abs(c));
  delay(400);
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(EN[i], OUTPUT); pinMode(IN1[i], OUTPUT); pinMode(IN2[i], OUTPUT);
    pinMode(ENC_A[i], INPUT_PULLUP); pinMode(ENC_B[i], INPUT_PULLUP);
    digitalWrite(EN[i], LOW); digitalWrite(IN1[i], LOW); digitalWrite(IN2[i], LOW);
  }
  attachInterrupt(digitalPinToInterrupt(ENC_A[0]), isr0, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[1]), isr1, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[2]), isr2, RISING);
  Serial.println(F("Siap. Kirim 'u'."));
}

void loop() {
  if (Serial.available() && Serial.read() == 'u') {
    for (uint8_t k = 0; k < 3; k++) { ukur(k, true); ukur(k, false); }
    Serial.println(F("selesai"));
  }
}

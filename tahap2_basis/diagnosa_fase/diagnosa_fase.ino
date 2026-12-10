// Memisahkan pulsa A saat B rendah dan saat B tinggi, per encoder.
// Encoder sehat: salah satu angka mendekati nol. Kirim 'u' di Serial Monitor 115200.
// Format e1=rendah/tinggi. Total pulsa A = rendah + tinggi, hitungan bersih = rendah - tinggi.
// ANGKAT RODA.

const uint8_t EN[3]    = {6, 8, 5};
const uint8_t IN1[3]   = {24, 32, 22};
const uint8_t IN2[3]   = {25, 33, 23};
const uint8_t ENC_A[3] = {18, 2, 3};
const uint8_t ENC_B[3] = {28, 30, 29};

volatile long rd[3] = {0, 0, 0};
volatile long tg[3] = {0, 0, 0};

void isr0() { if (digitalRead(ENC_B[0])) tg[0]++; else rd[0]++; }
void isr1() { if (digitalRead(ENC_B[1])) tg[1]++; else rd[1]++; }
void isr2() { if (digitalRead(ENC_B[2])) tg[2]++; else rd[2]++; }

void ukur(uint8_t k, bool maju) {
  digitalWrite(IN1[k], maju ? HIGH : LOW);
  digitalWrite(IN2[k], maju ? LOW : HIGH);
  digitalWrite(EN[k], HIGH);
  delay(600);
  noInterrupts();
  for (uint8_t i = 0; i < 3; i++) { rd[i] = 0; tg[i] = 0; }
  interrupts();
  delay(1000);
  long a[3], b[3];
  noInterrupts();
  for (uint8_t i = 0; i < 3; i++) { a[i] = rd[i]; b[i] = tg[i]; }
  interrupts();
  digitalWrite(EN[k], LOW);
  digitalWrite(IN1[k], LOW);
  digitalWrite(IN2[k], LOW);
  Serial.print(F("kanal ")); Serial.print(k + 1);
  Serial.print(maju ? F(" maju:   ") : F(" mundur: "));
  for (uint8_t i = 0; i < 3; i++) {
    Serial.print(F("e")); Serial.print(i + 1); Serial.print(F("="));
    Serial.print(a[i]); Serial.print(F("/")); Serial.print(b[i]); Serial.print(F("  "));
  }
  Serial.println();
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

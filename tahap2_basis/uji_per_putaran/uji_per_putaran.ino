// Hitungan encoder per putaran roda. Kirim 'r' di Serial Monitor 115200.
// Setelah 'r', putar SATU roda dengan tangan (jumlah putaran yang Anda tentukan, misalnya 5),
// lalu diamkan roda. Setelah 10 detik, hasil akhir tercetak.
// total = semua pulsa A (andal), bersih = pulsa A dengan tanda arah dari kanal B.

const uint8_t ENC_A[3] = {18, 2, 3};
const uint8_t ENC_B[3] = {28, 30, 29};

volatile long rd[3] = {0, 0, 0};
volatile long tg[3] = {0, 0, 0};

void isr0() { if (digitalRead(ENC_B[0])) tg[0]++; else rd[0]++; }
void isr1() { if (digitalRead(ENC_B[1])) tg[1]++; else rd[1]++; }
void isr2() { if (digitalRead(ENC_B[2])) tg[2]++; else rd[2]++; }

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(ENC_A[i], INPUT_PULLUP);
    pinMode(ENC_B[i], INPUT_PULLUP);
  }
  attachInterrupt(digitalPinToInterrupt(ENC_A[0]), isr0, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[1]), isr1, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[2]), isr2, RISING);
  Serial.println(F("Siap. Kirim 'r', lalu putar satu roda."));
}

void loop() {
  if (Serial.available() && Serial.read() == 'r') {
    noInterrupts();
    for (uint8_t i = 0; i < 3; i++) { rd[i] = 0; tg[i] = 0; }
    interrupts();
    Serial.println(F("Putar sekarang, lalu diamkan. Hasil keluar dalam 10 detik."));
    delay(10000);
    long a[3], b[3];
    noInterrupts();
    for (uint8_t i = 0; i < 3; i++) { a[i] = rd[i]; b[i] = tg[i]; }
    interrupts();
    Serial.print(F("AKHIR total="));
    for (uint8_t i = 0; i < 3; i++) { Serial.print(a[i] + b[i]); if (i < 2) Serial.print(','); }
    Serial.print(F("  bersih="));
    for (uint8_t i = 0; i < 3; i++) { Serial.print(a[i] - b[i]); if (i < 2) Serial.print(','); }
    Serial.println();
  }
}

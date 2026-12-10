// Tahap 2b: kurva PWM terhadap kecepatan tiap motor (loop terbuka).
// Serial Monitor 115200. Kirim 's' untuk mulai (sekitar 1 menit). ANGKAT RODA dari lantai.
// Hasil: hitungan encoder per detik, "maju" seharusnya positif.

const uint8_t EN[3]    = {8, 9, 10};
const uint8_t IN1[3]   = {28, 30, 32};
const uint8_t IN2[3]   = {29, 31, 33};
const uint8_t ENC_A[3] = {2, 3, 4};   // roda 1, 2, 3
const uint8_t ENC_B[3] = {22, 23, 24};

const int LEVEL[] = {60, 100, 140, 180, 220, 255};
const uint8_t N_LEVEL = sizeof(LEVEL) / sizeof(LEVEL[0]);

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

void sweep() {
  Serial.println(F("motor,arah,pwm,hitungan_per_detik"));
  for (uint8_t i = 0; i < 3; i++) {
    for (int arah = 1; arah >= -1; arah -= 2) {
      for (uint8_t l = 0; l < N_LEVEL; l++) {
        motor(i, arah * LEVEL[l]);
        delay(600);                       // tunggu kecepatan stabil
        noInterrupts(); hitung[i] = 0; interrupts();
        delay(500);                       // jendela pengukuran 0,5 detik
        long c = ambil(i);
        motor(i, 0);
        Serial.print(i + 1); Serial.print(",");
        Serial.print(arah > 0 ? F("maju") : F("mundur")); Serial.print(",");
        Serial.print(LEVEL[l]); Serial.print(",");
        Serial.println(c * 2);
        delay(400);
      }
    }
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
    motor(i, 0);
  }
  attachInterrupt(digitalPinToInterrupt(ENC_A[0]), isr0, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[1]), isr1, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[2]), isr2, RISING);
  Serial.println(F("Siap. Kirim 's' untuk mulai."));
}

void loop() {
  if (Serial.available() && Serial.read() == 's') sweep();
}

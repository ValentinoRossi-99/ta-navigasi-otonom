// Tahap 2: firmware basis robot omnidirectional 3 roda (Arduino Mega 2560)
// Serial 115200, tiap perintah diakhiri \n.
//   V,vx,vy,w   kecepatan robot: m/s, m/s, rad/s (w positif = berputar berlawanan jarum jam)
//               balasan: OK,vx,vy,w
//   W,r1,r2,r3  target tiap roda dalam putaran/detik (untuk menyetel PID). Balasan: OK,r1,r2,r3
//   S           berhenti. Balasan: OK,0,0,0
//   L,1 / L,0   telemetri aktif / mati. Baris: T,ms,t1,t2,t3,m1,m2,m3,p1,p2,p3
//   Paket salah: ERR. Tidak ada perintah selama 300 ms: berhenti dan cetak STOP.
// Kecepatan roda diukur dari laju pulsa kanal A saja. Tandanya diambil dari arah perintah,
// karena kanal B encoder 3 tidak andal.

#include <math.h>
#include <stdlib.h>
#include <string.h>

// ===== PARAMETER YANG HARUS DIISI SETELAH DIUKUR =====
const bool  GEOMETRI_TERUKUR = false;   // ubah ke true setelah R_RODA dan L_PUSAT diisi
const float R_RODA  = 0.030f;           // jari-jari roda (m)
const float L_PUSAT = 0.200f;           // jarak pusat robot ke tengah roda (m)
// Posisi tiap roda terhadap sumbu depan robot, dalam derajat berlawanan jarum jam.
// Contoh: dua roda di depan dan satu di belakang = {60, 180, 300}.
const float SUDUT_DEG[3] = {60.0f, 300.0f, 180.0f};
// Ubah ke -1 untuk roda yang berputar berlawanan dengan arah yang diharapkan.
const int8_t ARAH[3] = {1, 1, 1};

// ===== PIN (sesuai kabel saat ini) =====
const uint8_t EN[3]    = {8, 9, 10};
const uint8_t IN1[3]   = {28, 30, 32};
const uint8_t IN2[3]   = {29, 31, 33};
const uint8_t ENC_A[3] = {2, 3, 18};    // pin interrupt Mega; kanal B tidak dipakai

// ===== KALIBRASI ENCODER (pulsa A per putaran roda, dari uji putar tangan) =====
const float PPR[3] = {797.6f, 807.2f, 528.4f};

// ===== PENYETELAN PID (nilai awal, setel dengan skrip respons langkah) =====
const float KP = 30.0f;                  // PWM per (putaran/detik) galat
const float KI = 40.0f;                 // PWM per (putaran) galat terintegral
const int   PWM_MIN = 8;                // PWM awal agar motor bergerak saat ada beban
const float RPS_MAKS = 1.4f;             // batas target roda (putaran/detik)
const float RAMP = 2.0f;                 // batas laju perubahan target roda (putaran/detik per detik)
const float ALFA = 0.5f;                 // filter kecepatan terukur, 0 sampai 1, kecil = lebih halus
const unsigned long PERIODE_MS  = 50;    // periode kendali
const unsigned long WATCHDOG_MS = 300;
const uint8_t BATAS_TANPA_PULSA = 30;    // 30 periode (1,5 detik) tanpa pulsa saat motor diberi daya -> berhenti

volatile unsigned long pulsa[3] = {0, 0, 0};
uint8_t tanpaPulsa[3] = {0, 0, 0};
unsigned long pulsaLalu[3] = {0, 0, 0};
float target[3]    = {0, 0, 0};          // putaran/detik, bertanda
float ukur[3]      = {0, 0, 0};          // besar kecepatan terfilter, putaran/detik
float tRamp[3]     = {0, 0, 0};          // target setelah dibatasi rampa
float integral[3]  = {0, 0, 0};
int   pwmKeluar[3] = {0, 0, 0};          // bertanda
int8_t arahAktual[3] = {0, 0, 0};        // arah putar roda saat ini (0 = diam)
bool  aktif = false;
bool  galat = false;                     // pengaman encoder aktif; dikunci sampai perintah S
bool  telemetri = false;
unsigned long tTick = 0;
unsigned long tPerintah = 0;
char buf[64];
uint8_t n = 0;

void isr0() { pulsa[0]++; }
void isr1() { pulsa[1]++; }
void isr2() { pulsa[2]++; }

float batas(float x, float lo, float hi) {
  return x < lo ? lo : (x > hi ? hi : x);
}

// pwm > 0 maju, pwm < 0 mundur, pwm = 0 rem (kedua IN rendah, enable tinggi)
void tulisMotor(uint8_t i, int pwm) {
  int p = pwm * ARAH[i];
  if (p > 0) {
    digitalWrite(IN1[i], HIGH); digitalWrite(IN2[i], LOW);
    analogWrite(EN[i], p);
  } else if (p < 0) {
    digitalWrite(IN1[i], LOW); digitalWrite(IN2[i], HIGH);
    analogWrite(EN[i], -p);
  } else {
    digitalWrite(IN1[i], LOW); digitalWrite(IN2[i], LOW);
    analogWrite(EN[i], 255);
  }
}

void berhenti() {
  aktif = false;
  for (uint8_t i = 0; i < 3; i++) {
    target[i] = 0; tRamp[i] = 0; integral[i] = 0; pwmKeluar[i] = 0; tanpaPulsa[i] = 0;
    tulisMotor(i, 0);
  }
}

// Kinematika invers: kecepatan robot -> target putaran/detik tiap roda.
// Sumbu x ke depan, y ke kiri, w positif berlawanan jarum jam.
void setRobot(float vx, float vy, float w) {
  float t[3];
  float maks = 0;
  for (uint8_t i = 0; i < 3; i++) {
    float a = SUDUT_DEG[i] * 0.01745329252f;
    float v = -sinf(a) * vx + cosf(a) * vy + L_PUSAT * w;   // m/s di roda
    t[i] = v / (6.2831853f * R_RODA);
    if (fabsf(t[i]) > maks) maks = fabsf(t[i]);
  }
  float k = (maks > RPS_MAKS) ? RPS_MAKS / maks : 1.0f;     // skala agar arah gerak tetap
  for (uint8_t i = 0; i < 3; i++) target[i] = t[i] * k;
}

void kendali() {
  unsigned long now = millis();
  float dt = (now - tTick) / 1000.0f;
  tTick = now;
  if (dt <= 0) return;
  for (uint8_t i = 0; i < 3; i++) {
    unsigned long p;
    noInterrupts(); p = pulsa[i]; interrupts();
    unsigned long d = p - pulsaLalu[i];
    pulsaLalu[i] = p;
    float besar = d / (PPR[i] * dt);
    ukur[i] = ALFA * besar + (1.0f - ALFA) * ukur[i];

    float langkah = RAMP * dt;
    tRamp[i] += batas(target[i] - tRamp[i], -langkah, langkah);
    float tmag = fabsf(tRamp[i]);
    if (!aktif || tmag < 0.02f) {
      integral[i] = 0; pwmKeluar[i] = 0;
      tulisMotor(i, 0);
      if (ukur[i] < 0.05f) arahAktual[i] = 0;
      continue;
    }
    int s = tRamp[i] > 0 ? 1 : -1;
    if (arahAktual[i] != 0 && s != arahAktual[i] && ukur[i] > 0.15f) {
      // roda masih berputar ke arah lawan: rem dulu, jangan langsung dibalik
      integral[i] = 0; pwmKeluar[i] = 0;
      tulisMotor(i, 0);
      continue;
    }
    float e = tmag - ukur[i];
    integral[i] = batas(integral[i] + e * dt, -255.0f / KI, 255.0f / KI);
    float u = PWM_MIN + KP * e + KI * integral[i];
    int mag = (int)batas(u, 0.0f, 255.0f);
    // Pengaman: motor diberi daya tapi encoder tidak menghitung (encoder lepas atau roda macet)
    if (tmag > 0.1f && ukur[i] < 0.03f) {
      if (++tanpaPulsa[i] >= BATAS_TANPA_PULSA) {
        berhenti();
        galat = true;
        Serial.print(F("ERR,ENC,")); Serial.println(i + 1);
        return;
      }
    } else {
      tanpaPulsa[i] = 0;
    }
    pwmKeluar[i] = s * mag;
    arahAktual[i] = s;
    tulisMotor(i, pwmKeluar[i]);
  }
  if (telemetri) {
    Serial.print(F("T,")); Serial.print(now);
    for (uint8_t i = 0; i < 3; i++) { Serial.print(','); Serial.print(target[i], 3); }
    for (uint8_t i = 0; i < 3; i++) {
      int sg = target[i] > 0 ? 1 : (target[i] < 0 ? -1 : arahAktual[i]);
      Serial.print(',');
      Serial.print(sg * ukur[i], 3);
    }
    for (uint8_t i = 0; i < 3; i++) { Serial.print(','); Serial.print(pwmKeluar[i]); }
    Serial.println();
  }
}

void balas(float a, float b, float c) {
  Serial.print(F("OK,")); Serial.print(a, 3);
  Serial.print(',');      Serial.print(b, 3);
  Serial.print(',');      Serial.println(c, 3);
}

void tangani(char* s) {
  if (s[0] == 'S' && s[1] == 0) {
    berhenti();
    galat = false;                       // perintah S membuka kunci pengaman
    Serial.println(F("OK,0,0,0"));
    return;
  }
  if (s[1] != ',') { Serial.println(F("ERR")); return; }
  float v[3] = {0, 0, 0};
  uint8_t k = 0;
  char* p = strtok(s + 2, ",");
  while (p && k < 3) { v[k++] = atof(p); p = strtok(NULL, ","); }

  if ((s[0] == 'V' || s[0] == 'W') && galat) {
    Serial.println(F("ERR,ENC"));        // ditolak sampai ada perintah S
    return;
  }
  if (s[0] == 'V' && k == 3) {
    setRobot(v[0], v[1], v[2]);
    aktif = true; tPerintah = millis();
    balas(v[0], v[1], v[2]);
  } else if (s[0] == 'W' && k == 3) {
    for (uint8_t i = 0; i < 3; i++) target[i] = batas(v[i], -RPS_MAKS, RPS_MAKS);
    aktif = true; tPerintah = millis();
    balas(v[0], v[1], v[2]);
  } else if (s[0] == 'L' && k >= 1) {
    telemetri = (v[0] > 0.5f);
    Serial.println(F("OK,L"));
  } else {
    Serial.println(F("ERR"));
  }
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(EN[i], OUTPUT);
    pinMode(IN1[i], OUTPUT);
    pinMode(IN2[i], OUTPUT);
    pinMode(ENC_A[i], INPUT_PULLUP);
    tulisMotor(i, 0);
  }
  attachInterrupt(digitalPinToInterrupt(ENC_A[0]), isr0, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[1]), isr1, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_A[2]), isr2, RISING);
  tTick = millis();
  Serial.println(F("Siap Tahap 2."));
  if (!GEOMETRI_TERUKUR) {
    Serial.println(F("PERINGATAN: R_RODA dan L_PUSAT masih nilai awal, belum terukur."));
  }
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      buf[n] = 0;
      if (n > 0) tangani(buf);
      n = 0;
    } else if (c != '\r' && n < sizeof(buf) - 1) {
      buf[n++] = c;
    }
  }
  if (aktif && (millis() - tPerintah > WATCHDOG_MS)) {
    berhenti();
    Serial.println(F("STOP"));
  }
  if (millis() - tTick >= PERIODE_MS) kendali();
}

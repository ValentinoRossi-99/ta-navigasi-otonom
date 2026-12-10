// Mencari pin encoder: putar SATU roda dengan tangan, sketch menunjukkan pin yang berubah.
// Kirim 's' di Serial Monitor (115200), lalu putar satu roda perlahan selama 8 detik.
// Nomor 54 sampai 69 adalah A0 sampai A15.

const uint8_t KANDIDAT[] = {
  2, 3, 4, 7, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
  26, 27, 28, 29, 30, 31, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
  44, 45, 46, 47, 48, 49, 50, 51, 52, 53,
  54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69
};
const uint8_t N = sizeof(KANDIDAT);
unsigned int ubah[sizeof(KANDIDAT)];
uint8_t terakhir[sizeof(KANDIDAT)];

void pindai() {
  for (uint8_t i = 0; i < N; i++) {
    ubah[i] = 0;
    terakhir[i] = digitalRead(KANDIDAT[i]);
  }
  Serial.println(F("Putar satu roda sekarang (8 detik)..."));
  unsigned long mulai = millis();
  while (millis() - mulai < 8000) {
    for (uint8_t i = 0; i < N; i++) {
      uint8_t v = digitalRead(KANDIDAT[i]);
      if (v != terakhir[i]) {
        ubah[i]++;
        terakhir[i] = v;
      }
    }
  }
  Serial.println(F("Pin yang berubah:"));
  bool ada = false;
  for (uint8_t i = 0; i < N; i++) {
    if (ubah[i] > 2) {
      Serial.print(F("  pin "));
      Serial.print(KANDIDAT[i]);
      Serial.print(F(": "));
      Serial.println(ubah[i]);
      ada = true;
    }
  }
  if (!ada) Serial.println(F("  tidak ada. Cek 5V dan GND encoder, lalu coba lagi."));
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < N; i++) pinMode(KANDIDAT[i], INPUT_PULLUP);
  Serial.println(F("Kirim 's', lalu putar SATU roda dengan tangan selama 8 detik."));
}

void loop() {
  if (Serial.available() && Serial.read() == 's') pindai();
}

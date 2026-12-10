// Menahan satu motor berputar penuh selama 10 detik untuk diukur dengan multimeter.
// Serial Monitor 115200. ANGKAT RODA.
// '1','2','3' = motor 1,2,3 maju.  'a','b','c' = motor 1,2,3 mundur.

const uint8_t EN[3]  = {6, 8, 5};
const uint8_t IN1[3] = {24, 32, 22};
const uint8_t IN2[3] = {25, 33, 23};

void tahan(uint8_t i, bool maju) {
  digitalWrite(IN1[i], maju ? HIGH : LOW);
  digitalWrite(IN2[i], maju ? LOW : HIGH);
  digitalWrite(EN[i], HIGH);
  Serial.print(F("motor ")); Serial.print(i + 1);
  Serial.println(maju ? F(" maju, 10 detik") : F(" mundur, 10 detik"));
  delay(10000);
  digitalWrite(EN[i], LOW);
  digitalWrite(IN1[i], LOW);
  digitalWrite(IN2[i], LOW);
  Serial.println(F("selesai"));
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(EN[i], OUTPUT); pinMode(IN1[i], OUTPUT); pinMode(IN2[i], OUTPUT);
    digitalWrite(EN[i], LOW); digitalWrite(IN1[i], LOW); digitalWrite(IN2[i], LOW);
  }
  Serial.println(F("Siap. 1/2/3 = maju, a/b/c = mundur"));
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c >= '1' && c <= '3') tahan(c - '1', true);
  else if (c >= 'a' && c <= 'c') tahan(c - 'a', false);
}

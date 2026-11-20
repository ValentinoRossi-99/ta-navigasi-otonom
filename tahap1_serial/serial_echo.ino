// Tahap 1: uji protokol serial laptop <-> Arduino Mega 2560
// Format perintah: V,vx,vy,w\n   (m/s, m/s, rad/s)
// Balasan sukses: OK,vx,vy,w   Balasan gagal: ERR   Watchdog: STOP

const unsigned long WATCHDOG_MS = 300;

char buf[48];
uint8_t n = 0;
unsigned long lastCmd = 0;
bool active = false;
float vx = 0, vy = 0, w = 0;

void setup() {
  Serial.begin(115200);
}

void handleLine(char* line) {
  if (line[0] != 'V' || line[1] != ',') {
    Serial.println("ERR");
    return;
  }
  char* p = strtok(line + 2, ",");
  if (!p) { Serial.println("ERR"); return; }
  float a = atof(p);

  p = strtok(NULL, ",");
  if (!p) { Serial.println("ERR"); return; }
  float b = atof(p);

  p = strtok(NULL, ",");
  if (!p) { Serial.println("ERR"); return; }
  float c = atof(p);

  vx = a; vy = b; w = c;
  lastCmd = millis();
  active = true;

  Serial.print("OK,");
  Serial.print(vx, 3); Serial.print(",");
  Serial.print(vy, 3); Serial.print(",");
  Serial.println(w, 3);
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n') {
      buf[n] = 0;
      if (n > 0) handleLine(buf);
      n = 0;
    } else if (ch != '\r' && n < sizeof(buf) - 1) {
      buf[n++] = ch;
    }
  }

  // Watchdog: tidak ada perintah baru dalam 300 ms -> berhenti
  if (active && (millis() - lastCmd > WATCHDOG_MS)) {
    vx = 0; vy = 0; w = 0;
    active = false;
    Serial.println("STOP");
  }
}

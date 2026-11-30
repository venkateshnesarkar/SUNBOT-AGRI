#define BLYNK_TEMPLATE_ID "TMPL3q1fLnF8"
#define BLYNK_TEMPLATE_NAME "SOIL SENSOR VALUES"
#define BLYNK_AUTH_TOKEN "wihyiYSTJJBY7yLYXg0tl1LAix8GeEl"

#include <WiFi.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>
#include <HardwareSerial.h>
#include <time.h>

char ssid[] = "ABCDEFG";
char pass[] = "123456789";

String scriptURL = "https://script.google.com/macros/s/AKfycbyxeI8t1OemEcc5cMoc6VS0j9ZOcuL1n44SxY3dHKOXjoaSH52rYp1UCe4jbEyM3TkW1A/exec";

// ------------------- MODBUS DEFINITIONS -------------------
#define RE 2
#define DE 4
HardwareSerial mod(2);   // UART2 → GPIO16 RX2, GPIO17 TX2

// ---------- CRC16 ----------
uint16_t calcCRC(byte *arr, int len) {
  uint16_t crc = 0xFFFF;
  for (int pos = 0; pos < len; pos++) {
    crc ^= (uint16_t)arr[pos];
    for (int i = 0; i < 8; i++) {
      if (crc & 1) crc = (crc >> 1) ^ 0xA001;
      else crc >>= 1;
    }
  }
  return crc;
}

// ---------- READ A REGISTER ----------
int readRegister(uint16_t regAddr, bool &ok) {
  ok = false;
  byte frame[8];
  frame[0] = 0x01;
  frame[1] = 0x03;
  frame[2] = highByte(regAddr);
  frame[3] = lowByte(regAddr);
  frame[4] = 0x00;
  frame[5] = 0x01;
  uint16_t crc = calcCRC(frame, 6);
  frame[6] = lowByte(crc);
  frame[7] = highByte(crc);

  digitalWrite(DE, HIGH);
  digitalWrite(RE, HIGH);
  delayMicroseconds(200);
  mod.write(frame, 8);
  mod.flush();
  digitalWrite(DE, LOW);
  digitalWrite(RE, LOW);

  byte resp[8];
  int len = 0;
  unsigned long start = millis();
  while (millis() - start < 300) {
    if (mod.available()) resp[len++] = mod.read();
  }
  if (len >= 7 && resp[1] == 0x03) {
    ok = true;
    return (resp[3] << 8) | resp[4];
  }
  return 0;
}

// ---------- READ TEMPERATURE ----------
float readTemperature(bool &ok) {
  int raw = readRegister(0x0013, ok);
  if (!ok) return 0;
  if (raw > 32767) raw -= 65536;
  return raw / 10.0;
}

// ------------------- GLOBAL SENSOR VARIABLES -------------------
float moisture = 0.0f, temperature = 0.0f, ph = 0.0f, ec = 0.0f;
int n_val = 0, p_val = 0, k_val = 0;

// ------------------- TIMESTAMP FUNCTION -------------------
String getTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "NA";
  char buffer[30];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
  return String(buffer);
}

// ---------- READ ALL SENSOR VALUES (instrumented) ----------
void readSensors() {
  bool okMoist = false, okTemp = false, okPH = false, okEC = false, okN = false, okP = false, okK = false;

  moisture = readRegister(0x0012, okMoist) / 10.0;
  temperature = readTemperature(okTemp);
  ph = readRegister(0x0006, okPH) / 100.0;
  ec = readRegister(0x0015, okEC);
  n_val = readRegister(0x001E, okN);
  p_val = readRegister(0x001F, okP);
  k_val = readRegister(0x0020, okK);

  Serial.println("========== SENSOR READINGS ==========");
  Serial.print("okMoist: "); Serial.print(okMoist); Serial.print("  Moisture: "); Serial.println(moisture);
  Serial.print("okTemp:  "); Serial.print(okTemp);  Serial.print("  Temperature: "); Serial.println(temperature);
  Serial.print("okPH:    "); Serial.print(okPH);    Serial.print("  pH: "); Serial.println(ph);
  Serial.print("okEC:    "); Serial.print(okEC);    Serial.print("  EC: "); Serial.println(ec);
  Serial.print("okN:     "); Serial.print(okN);     Serial.print("  N: "); Serial.println(n_val);
  Serial.print("okP:     "); Serial.print(okP);     Serial.print("  P: "); Serial.println(p_val);
  Serial.print("okK:     "); Serial.print(okK);     Serial.print("  K: "); Serial.println(k_val);
  Serial.println("======================================\n");
}

// ------------------- UPDATE BLYNK -------------------
void updateBlynk() {
  Blynk.virtualWrite(V1, moisture);
  Blynk.virtualWrite(V2, temperature);
  Blynk.virtualWrite(V3, ph);
  Blynk.virtualWrite(V4, ec);
  Blynk.virtualWrite(V5, n_val);
  Blynk.virtualWrite(V6, p_val);
  Blynk.virtualWrite(V7, k_val);
  Serial.println("Blynk updated V1..V7");
}

// ------------------- SEND TO GOOGLE SHEETS (instrumented) ----------
void sendToSheet() {
  String timestamp = getTimestamp();

  // Build JSON carefully
  String jsonData = "{";
  jsonData += "\"timestamp\":\"" + timestamp + "\",";
  jsonData += "\"moisture\":" + String(moisture, 2) + ",";
  jsonData += "\"temp\":" + String(temperature, 2) + ",";
  jsonData += "\"ph\":" + String(ph, 2) + ",";
  jsonData += "\"ec\":" + String((long)ec) + ",";
  jsonData += "\"n\":" + String(n_val) + ",";
  jsonData += "\"p\":" + String(p_val) + ",";
  jsonData += "\"k\":" + String(k_val);
  jsonData += "}";

  // Print JSON to Serial for verification
  Serial.println("==== JSON TO SEND ====");
  Serial.println(jsonData);
  Serial.println("======================");

  // POST JSON
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(scriptURL);
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(jsonData);
    String resp = http.getString();
    Serial.println("HTTP Code: " + String(code));
    Serial.println("Response: " + resp);
    http.end();
  } else {
    Serial.println("WiFi not connected - cannot send to sheet");
  }

  /*
  // --- ALTERNATIVE: Quick GET test (uncomment to use) ---
  // String url = scriptURL + "?timestamp=" + timestamp + "&moisture=" + String(moisture) + "&temp=" + String(temperature)
  //           + "&ph=" + String(ph) + "&ec=" + String(ec) + "&n=" + String(n_val) + "&p=" + String(p_val) + "&k=" + String(k_val);
  // Serial.println("GET URL: " + url);
  // HTTPClient http;
  // http.begin(url);
  // int code = http.GET();
  // Serial.println("GET Code: " + String(code) + " Response: " + http.getString());
  // http.end();
  */
}

// ------------------- BLYNK BUTTON HANDLER -------------------
BLYNK_WRITE(V0) {
  if (param.asInt() == 1) {
    readSensors();   // Step 1
    updateBlynk();   // Step 2
    sendToSheet();   // Step 3
  }
}

// ------------------- SETUP -------------------
void setup() {
  Serial.begin(115200);

  // RS485
  pinMode(RE, OUTPUT);
  pinMode(DE, OUTPUT);
  digitalWrite(RE, LOW);
  digitalWrite(DE, LOW);
  mod.begin(9600, SERIAL_8N1, 16, 17);

  // WiFi connect
  WiFi.begin(ssid, pass);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  // Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // NTP Time (Indian Time UTC+5:30)
  configTime(19800, 0, "pool.ntp.org", "time.nist.gov");
}

// ------------------- LOOP -------------------
void loop() {
  Blynk.run();
}

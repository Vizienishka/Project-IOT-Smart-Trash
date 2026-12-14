#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include <time.h>

// Jika tab secrets.h dibuat di Wokwi, otomatis dipakai.
// Jika tidak dibuat, otomatis memakai Wi-Fi virtual Wokwi ("Wokwi-GUEST").
#if __has_include("secrets.h")
  #include "secrets.h"
#else
  const char* WIFI_SSID     = "Wokwi-GUEST";
  const char* WIFI_PASSWORD = "";
  const char* TB_SERVER     = "mqtt.thingsboard.cloud";
  const int   TB_PORT       = 8883;
  const char* TB_TOKEN      = "TOKEN_DEVICE_THINGSBOARD_KAMU";
  const char* TB_ROOT_CA    = "";
#endif

const int TRIG_PIN      = 5;
const int ECHO_PIN      = 18;
const int RAIN_AO_PIN   = 34; // Potensiometer di Wokwi (simulasi sensor Rainmeter AO)
const int SERVO_PIN     = 2;
const int LED_GREEN_PIN = 26;
const int LED_RED_PIN   = 27;
const int RESET_BTN_PIN = 0;  // Pushbutton Reset / Tombol BOOT ESP32

const float TRASH_DETECT_CM        = 15.0;
const int   CONFIRM_HITS           = 1;
const int   MAX_BIN_CAPACITY       = 15;
const int   RAIN_STD_DRY_MIN       = 2500;
const int   RAIN_STD_WET_THRESHOLD = 3750;
const int   RAIN_DROP_DELTA        = 180;
const int   MIN_WET_SAMPLES        = 3;

const unsigned long PULSE_TIMEOUT_US = 15000;
const unsigned long SCAN_PERIOD_US   = 35000;
const unsigned long SETTLE_DELAY_MS  = 1000;
const unsigned long READ_DURATION_MS = 4000;
const unsigned long TILT_HOLD_MS     = 3000;
const unsigned long COOLDOWN_MS      = 2000;
const unsigned long RESET_HOLD_MS    = 300; // Dipercepat sedikit agar mudah diklik di Wokwi

const int ANGLE_NEUTRAL = 90;
const int ANGLE_WET     = 25;
const int ANGLE_DRY     = 155;

const int SERVO_STEP_DEG   = 3;
const int SERVO_STEP_DELAY = 15;

Servo sorterServo;
WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);

unsigned long lastReconnectAttempt = 0;
const unsigned long RECONNECT_INTERVAL_MS = 10000;
unsigned long lastStandbyLog = 0;
const unsigned long STANDBY_LOG_INTERVAL_MS = 2000;

bool wasWifiConnected     = false;
bool ntpSynced            = false;
bool sensorBaselineNormal = true;
int  currentServoAngle    = ANGLE_NEUTRAL;
int  rainDryBaseline      = 4095;
int  rainEffectiveWetMax  = 3750;
int  consecutiveHits      = 0;
int  scanCountPerWindow   = 0;
int  totalBasah           = 0;
int  totalKering          = 0;
unsigned long bootBtnPressStart = 0;
bool bootResetDone        = false;

bool isBinFull() {
  return (totalBasah >= MAX_BIN_CAPACITY) || (totalKering >= MAX_BIN_CAPACITY);
}

void updateRedLed() {
  digitalWrite(LED_RED_PIN, isBinFull() ? HIGH : LOW);
}

void checkResetButton() {
  if (digitalRead(RESET_BTN_PIN) == LOW) {
    if (bootBtnPressStart == 0) {
      bootBtnPressStart = millis();
    } else if (!bootResetDone && (millis() - bootBtnPressStart >= RESET_HOLD_MS)) {
      bootResetDone = true;
      totalBasah = 0;
      totalKering = 0;
      updateRedLed();
      Serial.println("\n[RESET] Tombol RESET ditekan -> Wadah KOSONG (Basah: 0, Kering: 0). LED Merah MATI.");

      if (WiFi.status() == WL_CONNECTED && mqttClient.connected()) {
        mqttClient.publish("v1/devices/me/telemetry", "{\"total_basah\":0,\"total_kering\":0}");
      }
    }
  } else {
    bootBtnPressStart = 0;
    bootResetDone = false;
  }
}

bool hasValidToken() {
  return String(TB_TOKEN) != "TOKEN_DEVICE_THINGSBOARD_KAMU" && String(TB_TOKEN).length() > 5;
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String topicStr = String(topic);
  if (!topicStr.startsWith("v1/devices/me/rpc/request/")) return;

  String reqId = topicStr.substring(26);
  String body = "";
  for (unsigned int i = 0; i < length; i++) {
    body += (char)payload[i];
  }

  String respTopic = "v1/devices/me/rpc/response/" + reqId;

  if (body.indexOf("resetBasah") >= 0) {
    totalBasah = 0;
    updateRedLed();
    mqttClient.publish(respTopic.c_str(), "{\"ok\":true,\"reset\":\"basah\"}");
    mqttClient.publish("v1/devices/me/telemetry", "{\"total_basah\":0}");
    Serial.println("\n[RPC] Reset dari ThingsBoard -> Wadah & Alarm BASAH di-reset ke 0!");
  } else if (body.indexOf("resetKering") >= 0) {
    totalKering = 0;
    updateRedLed();
    mqttClient.publish(respTopic.c_str(), "{\"ok\":true,\"reset\":\"kering\"}");
    mqttClient.publish("v1/devices/me/telemetry", "{\"total_kering\":0}");
    Serial.println("\n[RPC] Reset dari ThingsBoard -> Wadah & Alarm KERING di-reset ke 0!");
  } else {
    mqttClient.publish(respTopic.c_str(), "{\"ok\":false}");
  }
}

int readRainFiltered() {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(RAIN_AO_PIN);
    delay(4);
  }
  return sum / 8;
}

bool isWetReading(int val) {
  if (sensorBaselineNormal) {
    bool belowStd = (val < rainEffectiveWetMax);
    bool droppedEnough = ((rainDryBaseline - val) >= RAIN_DROP_DELTA);
    return belowStd || droppedEnough;
  }
  return abs(val - rainDryBaseline) >= RAIN_DROP_DELTA;
}

void calibrateDryBaseline() {
  Serial.println("[KALIBRASI] Mengukur nilai kering standar pelat rainmeter...");
  long total = 0;
  for (int i = 0; i < 20; i++) {
    total += readRainFiltered();
    delay(25);
  }
  rainDryBaseline = total / 20;

  if (rainDryBaseline >= RAIN_STD_DRY_MIN) {
    sensorBaselineNormal = true;
    int dropLimit = rainDryBaseline - RAIN_DROP_DELTA;
    rainEffectiveWetMax = (RAIN_STD_WET_THRESHOLD > dropLimit) ? RAIN_STD_WET_THRESHOLD : dropLimit;
    if (rainEffectiveWetMax > rainDryBaseline - 80) {
      rainEffectiveWetMax = rainDryBaseline - 80;
    }

    Serial.print("[KALIBRASI] Standar Aktif | Baseline Kering: ");
    Serial.print(rainDryBaseline);
    Serial.print(" | Batas Basah: < ");
    Serial.println(rainEffectiveWetMax);
  } else {
    sensorBaselineNormal = false;
    rainEffectiveWetMax = rainDryBaseline;
    Serial.print("[PERINGATAN] Baseline tidak standar (");
    Serial.print(rainDryBaseline);
    Serial.println(" < 2500)! Pastikan potensiometer di posisi kanan (kering) saat start.");
    Serial.print("[KALIBRASI] Mode Fallback Selisih >= ");
    Serial.println(RAIN_DROP_DELTA);
  }
}

void moveServoSmooth(int targetAngle) {
  if (!sorterServo.attached()) {
    sorterServo.attach(SERVO_PIN, 500, 2400);
    sorterServo.write(currentServoAngle);
    delay(100);
  }

  if (currentServoAngle < targetAngle) {
    for (int pos = currentServoAngle; pos <= targetAngle; pos += SERVO_STEP_DEG) {
      sorterServo.write(pos);
      delay(SERVO_STEP_DELAY);
    }
  } else {
    for (int pos = currentServoAngle; pos >= targetAngle; pos -= SERVO_STEP_DEG) {
      sorterServo.write(pos);
      delay(SERVO_STEP_DELAY);
    }
  }

  sorterServo.write(targetAngle);
  currentServoAngle = targetAngle;
}

float readDistanceCm() {
  if (digitalRead(ECHO_PIN) == HIGH) return -1.0;

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(4);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(12);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, PULSE_TIMEOUT_US);
  if (duration == 0) return -1.0;
  return (duration * 0.0343f) / 2.0f;
}

void syncNtpTime() {
  if (ntpSynced || WiFi.status() != WL_CONNECTED || !hasValidToken()) return;

  Serial.print("[NTP] Sinkronisasi waktu untuk validasi TLS");
  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  unsigned long startWait = millis();
  while (time(nullptr) < 1700000000 && millis() - startWait < 3500) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  ntpSynced = true;
  if (time(nullptr) >= 1700000000) {
    Serial.println("[NTP] Waktu tersinkronisasi!");
  } else {
    Serial.println("[NTP] Belum dapat waktu NTP (lanjut memakai koneksi TLS).");
  }
}

void maintainConnection() {
  bool isConnected = (WiFi.status() == WL_CONNECTED);

  if (isConnected && !wasWifiConnected) {
    wasWifiConnected = true;
    Serial.print("[ONLINE] Terhubung ke Wi-Fi ");
    Serial.print(WIFI_SSID);
    Serial.print(" | IP: ");
    Serial.println(WiFi.localIP());
    syncNtpTime();
  } else if (!isConnected && wasWifiConnected) {
    wasWifiConnected = false;
    Serial.println("[OFFLINE] Koneksi Wi-Fi terputus! Tidak terhubung ke internet.");
  }

  if (isConnected && mqttClient.connected()) {
    mqttClient.loop();
    return;
  }

  unsigned long now = millis();
  if (now - lastReconnectAttempt < RECONNECT_INTERVAL_MS) {
    return;
  }
  lastReconnectAttempt = now;

  if (!isConnected) {
    Serial.print("[OFFLINE] Tidak terhubung ke internet. Mencoba ulang Wi-Fi '");
    Serial.print(WIFI_SSID);
    Serial.println("' di background...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    return;
  }

  if (!hasValidToken()) return;

  syncNtpTime();

  Serial.println("[MQTT] Menghubungkan ke ThingsBoard (TLS 8883)...");
  if (mqttClient.connect("ESP32_SmartTrash_Wokwi", TB_TOKEN, NULL)) {
    mqttClient.subscribe("v1/devices/me/rpc/request/+");
    Serial.println("[MQTT] Terhubung ke ThingsBoard! (RPC Reset siap)");
  } else {
    Serial.print("[MQTT] Gagal terhubung ke ThingsBoard, rc=");
    Serial.println(mqttClient.state());
  }
}

void sendTelemetry(const char* jenisSampah, int rainVal, float distanceCm) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] Tidak terhubung ke internet - pemilahan lokal tetap berhasil.");
    return;
  }

  if (!hasValidToken() || !mqttClient.connected()) {
    Serial.print("[SIMULASI LOKAL] Data siap kirim -> Basah: ");
    Serial.print(totalBasah);
    Serial.print(" | Kering: ");
    Serial.println(totalKering);
    return;
  }

  char payload[256];
  snprintf(payload, sizeof(payload),
           "{\"jenis_sampah\":\"%s\",\"rain_value\":%d,\"distance_cm\":%.1f,"
           "\"total_basah\":%d,\"total_kering\":%d}",
           jenisSampah, rainVal, distanceCm, totalBasah, totalKering);

  if (mqttClient.publish("v1/devices/me/telemetry", payload)) {
    Serial.print("[MQTT] Terkirim: ");
    Serial.println(payload);
  } else {
    Serial.println("[MQTT] Gagal mengirim telemetri.");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== SIMULASI WOKWI: SMART TRASH BIN ESP32 ===");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RAIN_AO_PIN, INPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(RESET_BTN_PIN, INPUT_PULLUP);

  digitalWrite(LED_GREEN_PIN, LOW);
  updateRedLed();

  analogReadResolution(12);
  analogSetPinAttenuation(RAIN_AO_PIN, ADC_11db);

  sorterServo.attach(SERVO_PIN, 500, 2400);
  sorterServo.write(ANGLE_NEUTRAL);

  calibrateDryBaseline();

  WiFi.mode(WIFI_STA);
  Serial.print("[NET] Menghubungkan ke Wi-Fi '");
  Serial.print(WIFI_SSID);
  Serial.println("'...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startConnect = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startConnect < 6000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    wasWifiConnected = true;
    Serial.print("[ONLINE] Terhubung ke Wi-Fi! IP: ");
    Serial.println(WiFi.localIP());
    syncNtpTime();
  } else {
    wasWifiConnected = false;
    Serial.println("[OFFLINE] Mode lokal (edge) aktif.");
  }

  if (strlen(TB_ROOT_CA) > 0) {
    secureClient.setCACert(TB_ROOT_CA);
  }
  mqttClient.setServer(TB_SERVER, TB_PORT);
  mqttClient.setCallback(onMqttMessage);
  mqttClient.setBufferSize(512);
  lastStandbyLog = millis();
}

void loop() {
  unsigned long cycleStartUs = micros();

  checkResetButton();
  maintainConnection();

  float distanceCm = readDistanceCm();
  scanCountPerWindow++;

  if (distanceCm > 0 && distanceCm <= TRASH_DETECT_CM) {
    consecutiveHits++;
  } else {
    consecutiveHits = 0;
  }

  if (consecutiveHits >= CONFIRM_HITS) {
    consecutiveHits = 0;
    scanCountPerWindow = 0;

    Serial.print("\n[DETEKSI] Sampah terdeteksi! Jarak: ");
    Serial.print(distanceCm, 1);
    Serial.println(" cm");
    Serial.println("[TUNGGU] LED Hijau NYALA 1 detik, putar potensiometer ke KIRI untuk simulasi sampah BASAH...");
    digitalWrite(LED_GREEN_PIN, HIGH);
    delay(SETTLE_DELAY_MS);
    digitalWrite(LED_GREEN_PIN, LOW);

    Serial.println("[PROSES] Memutuskan basah/kering dalam 4 detik...");

    int wetSamples   = 0;
    int totalSamples = 0;
    int minRainVal   = 4095;
    long sumRainVal  = 0;
    unsigned long startTime = millis();
    int lastSecPrinted = -1;
    int totalSecs = READ_DURATION_MS / 1000;

    while (millis() - startTime < READ_DURATION_MS) {
      int val = readRainFiltered();
      totalSamples++;
      sumRainVal += val;
      if (val < minRainVal) {
        minRainVal = val;
      }
      if (isWetReading(val)) {
        wetSamples++;
      }

      int secElapsed = (millis() - startTime) / 1000;
      if (secElapsed != lastSecPrinted && secElapsed < totalSecs) {
        lastSecPrinted = secElapsed;
        Serial.print("  Detik ke-");
        Serial.print(secElapsed + 1);
        Serial.print("/");
        Serial.print(totalSecs);
        Serial.print(" | ADC: ");
        Serial.print(val);
        Serial.print(" | Sampel Basah: ");
        Serial.println(wetSamples);
      }

      if (mqttClient.connected()) {
        mqttClient.loop();
      }
      delay(150);
    }

    int avgRainVal = (totalSamples > 0) ? (sumRainVal / totalSamples) : rainDryBaseline;
    Serial.print("[KEPUTUSAN 4 DETIK] Rata-rata ADC: ");
    Serial.print(avgRainVal);
    Serial.print(" | Min ADC: ");
    Serial.print(minRainVal);
    Serial.print(" | Sampel Basah: ");
    Serial.print(wetSamples);
    Serial.print("/");
    Serial.println(totalSamples);

    const char* jenisSampah;
    if (wetSamples >= MIN_WET_SAMPLES) {
      jenisSampah = "basah";
      totalBasah++;
      Serial.println("[AKSI] Sampah BASAH -> Servo miring ke KIRI (25 derajat)");
      moveServoSmooth(ANGLE_WET);
    } else {
      jenisSampah = "kering";
      totalKering++;
      Serial.println("[AKSI] Sampah KERING -> Servo miring ke KANAN (155 derajat)");
      moveServoSmooth(ANGLE_DRY);
    }

    updateRedLed();
    if (isBinFull()) {
      Serial.print("[PENUH] Wadah penuh (Basah: ");
      Serial.print(totalBasah);
      Serial.print("/");
      Serial.print(MAX_BIN_CAPACITY);
      Serial.print(", Kering: ");
      Serial.print(totalKering);
      Serial.print("/");
      Serial.print(MAX_BIN_CAPACITY);
      Serial.println(") -> LED Merah NYALA! Klik tombol biru RESET WADAH untuk mengosongkan.");
    }

    delay(TILT_HOLD_MS);

    moveServoSmooth(ANGLE_NEUTRAL);
    Serial.println("[AKSI] Servo kembali ke posisi NETRAL (90 derajat)");

    sendTelemetry(jenisSampah, minRainVal, distanceCm);

    delay(COOLDOWN_MS);
    lastStandbyLog = millis();
  } else {
    unsigned long now = millis();
    if (now - lastStandbyLog >= STANDBY_LOG_INTERVAL_MS) {
      int scanRateHz = (scanCountPerWindow * 1000) / (now - lastStandbyLog);
      lastStandbyLog = now;
      scanCountPerWindow = 0;

      int rainNow = analogRead(RAIN_AO_PIN);
      Serial.print("[STANDBY ");
      Serial.print(scanRateHz);
      Serial.print("x/dtk] Jarak: ");
      if (distanceCm < 0) {
        Serial.print(">250 cm");
      } else {
        Serial.print(distanceCm, 1);
        Serial.print(" cm");
      }
      Serial.print(" | ADC: ");
      Serial.print(rainNow);
      Serial.print(" (Basah < ");
      Serial.print(rainEffectiveWetMax);
      Serial.println(")");
    }
  }

  unsigned long elapsedUs = micros() - cycleStartUs;
  if (elapsedUs < SCAN_PERIOD_US) {
    delay((SCAN_PERIOD_US - elapsedUs) / 1000);
  }
}

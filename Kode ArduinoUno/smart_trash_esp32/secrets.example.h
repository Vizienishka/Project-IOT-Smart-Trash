#ifndef SECRETS_H
#define SECRETS_H

// Salin file ini menjadi "secrets.h" lalu isi kredensial asli kamu.
// File "secrets.h" sudah otomatis diabaikan oleh .gitignore agar aman.

// Kredensial Wi-Fi / Hotspot
const char* WIFI_SSID     = "NAMA_WIFI_KAMU";
const char* WIFI_PASSWORD = "PASSWORD_WIFI_KAMU";

// Konfigurasi ThingsBoard Cloud (MQTT TLS port 8883)
const char* TB_SERVER = "mqtt.thingsboard.cloud";
const int   TB_PORT   = 8883;

// Ganti dengan Access Token unik dari Device ThingsBoard Cloud kamu
const char* TB_TOKEN  = "TOKEN_DEVICE_THINGSBOARD_KAMU";

// Unduh bundel Root CA resmi ThingsBoard Cloud (tb-cloud-root-ca.pem) dari:
// https://thingsboard.cloud/api/device-connectivity/mqtts/certificate/download
const char* TB_ROOT_CA = R"EOF(
-----BEGIN CERTIFICATE-----
ISI_DENGAN_SERTIFIKAT_TB_CLOUD_ROOT_CA_PEM
-----END CERTIFICATE-----
)EOF";

#endif

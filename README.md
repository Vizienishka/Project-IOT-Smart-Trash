# Tempat Sampah Pintar Pemilah Sampah Basah dan Kering Otomatis Berbasis IoT

Sistem IoT *end-to-end* berbasis **ESP32** yang memilah sampah **basah** dan **kering** secara otomatis menggunakan kombinasi sensor ultrasonik (**HC-SR04**), sensor kelembapan pelat (**Rainmeter / Raindrop Sensor**), aktuator **Motor Servo**, indikator **LED Hijau & Merah**, serta pemantauan *real-time* terenkripsi (**MQTT over TLS Port 8883**) pada **ThingsBoard Cloud**.

---

## Fitur Utama

1. **Pemilahan Otomatis di Edge (Lokal & Tahan Putus Internet)**
   - Saat sampah jatuh melewati sensor ultrasonik (`<= 15 cm`), **LED Hijau** menyala selama **1 detik** sebagai indikator deteksi.
   - Sensor **Rainmeter** membaca tingkat kebasahan selama **4 detik** secara lokal di ESP32.
   - **Servo** memiringkan pelat ke **Kiri (`25°`)** untuk sampah **basah** atau ke **Kanan (`155°`)** untuk sampah **kering**, lalu kembali ke posisi netral (`90°`).
   - Tetap berfungsi penuh memilah sampah meskipun koneksi Wi-Fi/internet terputus (*Edge Computing*), serta otomatis menyambung ulang (*auto-reconnect*) di latar belakang.

2. **Indikator Kapasitas Penuh & Mekanisme Reset Ganda**
   - **LED Merah** menyala otomatis saat wadah basah mencapai **`15` sampah** atau wadah kering mencapai **`15` sampah**.
   - **Reset Fisik Lokal**: tahan tombol **`BOOT` (`GPIO 0`)** pada ESP32 selama 1 detik untuk mengosongkan hitungan kembali ke `0` dan mematikan LED Merah.
   - **Reset Jarak Jauh (Cloud RPC)**: klik tombol **`Reset Alarm & Wadah Basah`** atau **`Reset Alarm & Wadah Kering`** langsung dari Dashboard ThingsBoard.

3. **Integrasi Cloud, Time-Series, & Keamanan**
   - **MQTT over TLS (Port `8883`)**: verifikasi sertifikat Root CA resmi ThingsBoard Cloud (`tb-cloud-root-ca.pem`) + sinkronisasi waktu NTP.
   - **Pemisahan Kredensial**: SSID/Password Wi-Fi dan Access Token unik disimpan di `secrets.h` (dikecualikan oleh `.gitignore`).
   - **Dashboard & Alarm ThingsBoard**: 4 kartu metrik *real-time*, 2 grafik *time-series* terpisah dengan agregasi (`AVG` per 1 menit), retensi data (*TTL* 30 hari / `2592000` detik), 2 aturan alarm kritis kapasitas penuh (`>= 15`), serta pembatasan hak akses pengguna melalui akun **Customer (RBAC)**.

---

## Simulasi Wokwi & Skema Rangkaian

![Skema Rangkaian Smart Trash Bin](./Peta%20rangkaian/Gambar%20rangkaian%20hanya%20%20kabel%201%20banding%201%20dalam%20website.png)

Proyek simulasi rangkaian lengkap (menggunakan *Half Breadboard* tanpa jalur rel tepi `+/-` dan potensiometer sebagai simulasi sinyal analog Rainmeter `AO` di `GPIO 34`) dapat dijalankan langsung di:

- **Link Wokwi:** [https://wokwi.com/projects/483400920837647361](https://wokwi.com/projects/483400920837647361)

---

## Konfigurasi Pin Hardware (ESP32 Dev Module)

| Komponen | Pin Komponen | Pin ESP32 | Keterangan |
| :--- | :--- | :--- | :--- |
| **Sensor Ultrasonik HC-SR04** | `VCC` / `GND` | `5V` / `GND` | Deteksi sampah jatuh (`<= 15.0 cm`) |
| | `TRIG` | `GPIO 5` | Output pulsa pemicu ultrasonik |
| | `ECHO` | `GPIO 18` | Input pantulan ultrasonik |
| **Sensor Rainmeter (Raindrop)** | `VCC` / `GND` | `3V3` / `GND` | Tegangan referensi ADC 3.3V |
| | `AO` | `GPIO 34` | Pembacaan ADC 12-bit (`0 – 4095`) |
| **Motor Servo Pemilah** | `PWM` (Signal) | `GPIO 2` | Netral `90°`, Basah `25°`, Kering `155°` |
| **LED Hijau** (+ Resistor `220 Ω`) | Anoda (`+`) | `GPIO 26` | Menyala `1 detik` saat sampah terdeteksi |
| **LED Merah** (+ Resistor `220 Ω`) | Anoda (`+`) | `GPIO 27` | Menyala saat kapasitas wadah `>= 15` |
| **Tombol Reset Lokal** | `BOOT` (Onboard) | `GPIO 0` | Tahan `1 detik` untuk reset wadah ke `0` |

---

## Cara Instalasi & Upload Firmware

1. Buka **Arduino IDE** dan pastikan board **ESP32** sudah terpasang (*Select Board*: **`ESP32 Dev Module`**).
2. Pasang library berikut melalui **Library Manager**:
   - `ESP32Servo`
   - `PubSubClient`
3. Masuk ke folder `Kode ArduinoUno/smart_trash_esp32/`:
   - Salin file `secrets.example.h` menjadi **`secrets.h`**.
   - Isi `WIFI_SSID`, `WIFI_PASSWORD`, `TB_TOKEN`, dan sertifikat `TB_ROOT_CA` (`tb-cloud-root-ca.pem` dari ThingsBoard Cloud).
4. Buka `smart_trash_esp32.ino` di Arduino IDE, pilih port COM ESP32, lalu klik **Upload**.

---

## Struktur Repositori

```text
├── Kode ArduinoUno/
│   └── smart_trash_esp32/
│       ├── smart_trash_esp32.ino    # Firmware utama ESP32 (Edge + MQTTS 8883 + RPC)
│       └── secrets.example.h        # Template konfigurasi kredensial (aman untuk publik)
├── Peta rangkaian/                  # Gambar skema wiring 1:1 rangkaian ESP32
├── Simulasi Wokwi/
│   ├── sketch.ino                   # Kode simulasi untuk Wokwi
│   ├── diagram.json                 # Skema rangkaian ESP32 + Half Breadboard di Wokwi
│   ├── libraries.txt                # Daftar library Wokwi
│   └── CARA_PAKAI_WOKWI.md          # Panduan menjalankan skenario uji di Wokwi
├── Panduan_Langkah_ThingsBoard.md   # Dokumentasi konfigurasi ThingsBoard Cloud
├── Rencana_Progres_Project_IoT.md   # Roadmap & checklist progres pengerjaan
└── .gitignore                       # Mencegah secrets.h ikut ter-upload ke repositori
```

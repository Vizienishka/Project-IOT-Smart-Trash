# Rencana Pengerjaan Projek Akhir IoT — Smart Trash Bin (Basah & Kering)

Dokumen ini berisi urutan langkah kerja (*roadmap*) untuk menyelesaikan seluruh ketentuan pada `Perintah/Project IOT Perintah Ketentuan.docx` secara terstruktur.

---

## Ringkasan Status Saat Ini

| Komponen | Status | Catatan |
| :--- | :---: | :--- |
| **1. Arsitektur & Hardware** | 🟡 | Hardware fisik (ESP32, HC-SR04, Rainmeter, Servo) sudah jalan; tinggal **Diagram 6 Lapisan**. |
| **2. Software** | 🟡 | Firmware Arduino sudah jalan; tinggal **Simulasi Wokwi** & **Repositori Kode**. |
| **3. Edge Computing** | 🟢 | Keputusan lokal & **uji saat internet putus (`[OFFLINE]`)** sudah terbukti berhasil. |
| **4. Cloud & Dashboard** | 🟢 | Data masuk ThingsBoard, **Dashboard** & **2 Alarm Rules** sudah aktif (tinggal uji trigger alarm). |
| **5. Time-series** | 🟡 | **Agregasi (`AVG` 1 mnt)** & **Retensi TTL (30 hari)** sudah aktif; tinggal catat **Analisis Sederhana**. |
| **6. Keamanan** | 🟡 | TLS 8883, `secrets.h`, & **Customer (`Pengelola Tempat Sampah`)** sudah dibuat; tinggal **aktivasi screenshot Customer** & **Analisis Ancaman**. |

---

## Urutan Plan Pengerjaan

### Tahap 1 — Finalisasi Hardware & Firmware Lokal *(Selesai)*
- [x] Rakit ESP32 + Sensor HC-SR04 (`TRIG=5`, `ECHO=18`) + Sensor Rainmeter (`AO=34`) + Servo (`PIN=2`).
- [x] Konfigurasi board `ESP32 Dev Module` dan file kredensial terpisah (`secrets.h`).
- [x] Tuning kecepatan servo agar tidak menyebabkan *brownout* (`SERVO_STEP_DEG = 3`, `SERVO_STEP_DELAY = 15`).
- [x] Optimasi sensitivitas HC-SR04 untuk jarak deteksi `15.0 cm` (`SCAN_PERIOD_US = 35000`, `PULSE_TIMEOUT_US = 15000`, `CONFIRM_HITS = 1`).
- [x] Verifikasi koneksi Wi-Fi & pemilahan lokal berjalan normal.

---

### Tahap 2 — Integrasi ThingsBoard Cloud & Keamanan TLS 8883 *(Selesai)*
- [x] Login ke **ThingsBoard Cloud** (`thingsboard.cloud`).
- [x] Buat Device baru (`SmartTrash_ESP32`) dan salin **Access Token** uniknya.
- [x] Ganti nilai `TB_TOKEN` & bundel sertifikat resmi `tb-cloud-root-ca.pem` di `Kode ArduinoUno/smart_trash_esp32/secrets.h`.
- [x] Upload ulang firmware ke ESP32 dan verifikasi Serial Monitor:
  - `[MQTT] Terhubung ke ThingsBoard!` (via TLS port `8883`).
  - `[MQTT] Terkirim: {"jenis_sampah":...,"rain_value":...,"distance_cm":...,"total_basah":...,"total_kering":...}`.
- [x] Verifikasi di menu **Devices → Latest Telemetry** ThingsBoard bahwa ke-5 key telemetri masuk secara *real-time*.

---

### Tahap 3 — Dashboard, Alarm, Time-Series (Agregasi & TTL), dan Akses Customer
- [x] **Buat Dashboard ThingsBoard** (`Dashboard Smart Trash Bin IoT`) berisi:
  - 4 Kartu angka (*Value Card*) untuk `total_basah`, `total_kering`, `jenis_sampah`, dan `rain_value`.
  - 2 Grafik time-series terpisah: **`Grafik Sampah Basah & Kering`** (`total_basah` & `total_kering`) dan **`Grafik Nilai ADC Rainmeter`** (`rain_value`).
  - Tabel *Alarms* (dengan fitur *Acknowledge* & *Clear* aktif).
  - 2 Tombol RPC Reset terpisah: **`Reset Alarm & Wadah Basah`** (`resetBasah`) dan **`Reset Alarm & Wadah Kering`** (`resetKering`).
- [x] **Buat Minimal 1 Alarm** (dibuat 2 aturan di *Device Profile `default` → Alarm Rules*):
  - `Wadah Sampah Basah Penuh` (Critical jika `total_basah >= 15`, auto-clear jika `< 15`).
  - `Wadah Sampah Kering Penuh` (Critical jika `total_kering >= 15`, auto-clear jika `< 15`).
- [x] Uji alarm hingga muncul di dashboard (`Wadah Sampah Kering Penuh | Critical` sudah terverifikasi muncul saat `total_kering` mencapai 15+) — tinggal simpan screenshot bukti.
- [x] **Konfigurasi Time-Series (Agregasi & TTL)**:
  - **Agregasi**: diaktifkan di Timewindow Dashboard & grafik (`Average` / `AVG` per interval `1 minute`, *Realtime - last 1 hour*).
  - **Retensi (TTL)**: diatur pada `Root Rule Chain` → node `save time series` → `Default TTL = 2592000` detik (30 hari).
- [ ] **Analisis Sederhana Time-Series**: catat hasil pengujian (rasio sampah basah vs kering, rata-rata nilai ADC rainmeter saat basah vs kering, akurasi deteksi).
- [x] **Akses Customer (RBAC)**:
  - Buat akun **Customer** `Pengelola Tempat Sampah` + user `petugas.smarttrash@example.com`.
  - Assign Device `SmartTrash_ESP32` dan `Dashboard Smart Trash Bin IoT` ke Customer tersebut.
- [ ] Aktivasi password Customer (via *Incognito*) untuk ambil screenshot bukti tampilan akses terbatas Customer.

---

### Tahap 4 — Pengujian Edge Computing (Mode Offline) *(Selesai)*
- [x] Putus koneksi Wi-Fi pada ESP32 hingga Serial Monitor menampilkan status `[OFFLINE]`.
- [x] Masukkan sampel sampah saat offline.
- [x] Verifikasi dan dokumentasikan (screenshot Serial Monitor) bahwa ESP32 **tetap mendeteksi (`9.7 cm`), menyalakan LED Hijau 1 detik, membaca rainmeter 4 detik, dan menggerakkan servo secara lokal** meski internet putus (`[OFFLINE] Tidak terhubung ke internet - pemilahan lokal tetap berhasil.`).
- [x] Kembalikan SSID Wi-Fi asli (`LK02 LT2`) dan upload ulang agar kembali online ke ThingsBoard.

---

### Tahap 5 — Simulasi Wokwi & Repositori Kode
- [x] **Simulasi Wokwi** (`https://wokwi.com/projects/483400920837647361`):
  - Buat proyek simulasi ESP32 di Wokwi dengan komponen: ESP32, Breadboard Half (tanpa rel `+/-`), HC-SR04, Servo, LED Hijau & Merah (`220 Ω`), serta Potensiometer (simulasi Rainmeter AO di `GPIO 34`).
  - Tinggal jalankan uji alur deteksi → pembacaan → gerak servo dan ambil screenshot bukti untuk laporan.
- [ ] **Repositori Kode (GitHub / GitLab)**:
  - Buat file `.gitignore` yang mengecualikan `secrets.h` agar kredensial Wi-Fi dan token tidak bocor ke publik.
  - Tambahkan file `secrets.example.h` (berisi placeholder kosong) sebagai panduan konfigurasi.
  - Tambahkan `README.md` singkat (deskripsi proyek, wiring pin, cara upload, link Wokwi).
  - Push seluruh kode ke repositori Git.

---

### Tahap 6 — Diagram Arsitektur 6 Lapisan & Analisis Ancaman (Laporan Akhir)
- [ ] **Diagram Enam Lapisan (*6-Layer IoT Architecture*)** mencakup:
  1. *Perception / Physical Layer*: HC-SR04, Rainmeter, Servo.
  2. *Edge / Device Processing Layer*: ESP32 (kalibrasi, keputusan basah/kering lokal, kontrol servo).
  3. *Network / Transport Layer*: Wi-Fi STA, MQTT over TLS (Port 8883).
  4. *Middleware / Cloud Platform Layer*: ThingsBoard Cloud (MQTT Broker, Rule Engine, TTL Time-Series DB).
  5. *Application Layer*: Dashboard monitoring, Alarm kapasitas, Akses Customer.
  6. *Security & Management Layer*: TLS + Root CA (`ISRG Root X1`), Token unik di `secrets.h`, RBAC Customer.
- [ ] **Analisis Ancaman Keamanan (*Threat Analysis*)**:
  - Identifikasi minimal 4–5 ancaman beserta mitigasinya (misal: penyadapan data → TLS 8883; kebocoran token → `secrets.h` + `.gitignore`; akses tidak sah ke dashboard → akun Customer/RBAC; gangguan koneksi internet → pemrosesan lokal/edge; manipulasi fisik sensor → kalibrasi baseline & batas threshold).
- [ ] Susun seluruh bukti screenshot, diagram, link Wokwi, dan link repositori ke dokumen laporan akhir.

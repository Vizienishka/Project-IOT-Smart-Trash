# Panduan Langkah-Langkah Konfigurasi ThingsBoard Cloud

Dokumen ini mencatat seluruh langkah yang telah dikerjakan di **ThingsBoard Cloud** (`https://thingsboard.cloud` — v4.4.2.1PAAS) dari awal sampai selesai (Tahap 2 & Tahap 3), lengkap dengan alasan teknis setiap langkah agar mudah dipelajari ulang.

---

## Tahap 2 — Pembuatan Device & Koneksi MQTT over TLS (Port 8883)

### Langkah 1: Verifikasi Server & Akun Login
- **Halaman:** `https://thingsboard.cloud/home`
- **Apa yang dicek:**
  - Memastikan domain server adalah `thingsboard.cloud`, sehingga alamat broker MQTT di kode ESP32 menggunakan `mqtt.thingsboard.cloud` port `8883` (TLS).
  - Memastikan akun berstatus **Tenant administrator** (memiliki hak penuh membuat *Device*, *Device Profile*, *Rule Chain*, *Dashboard*, dan *Customer*).

### Langkah 2: Menambahkan Device Baru (`SmartTrash_ESP32`)
1. Di sidebar kiri, klik **`Devices & assets`** → **`Devices`** (`https://thingsboard.cloud/entities/devices/all`).
2. Klik tombol **`+ Add device`** di kanan atas → pilih **`Add new device`**.
3. Pada form **1. Device details**:
   - **`Name*`**: `SmartTrash_ESP32`
   - **`Device profile*`**: `default`
4. Klik **`Add`**, lalu klik **`Close`** pada popup *Check connectivity*.
- **Fungsi:** Mendaftarkan ESP32 sebagai entitas perangkat resmi di ThingsBoard agar memiliki identitas, telemetri, dan alarm tersendiri.

### Langkah 3: Mengambil Access Token & Sertifikat Resmi MQTTS (`tb-cloud-root-ca.pem`)
1. Klik baris **`SmartTrash_ESP32`** di tabel *Devices* untuk membuka panel **`Device details`**.
2. Klik **`Manage credentials`** → pastikan tipe **`Access token`** terpilih → salin nilai token unik perangkat (`l8Ux...wlYI`).
3. Masih di panel **`Device details`**, klik **`Check connectivity`** → pilih tab **`MQTT`** dan aktifkan **`MQTTs`** (TLS port `8883`).
4. Unduh file sertifikat resmi **`tb-cloud-root-ca.pem`** dari URL resmi yang ditampilkan (`https://thingsboard.cloud/api/device-connectivity/mqtts/certificate/download`).
   - File ini berisi 7 Root CA (*Comodo AAA*, *USERTrust ECC*, *Sectigo E46*, serta *ISRG Root X1/X2/YR/YE*) yang digunakan server MQTTS ThingsBoard Cloud.
5. Masukkan token ke `TB_TOKEN` dan sertifikat ke `TB_ROOT_CA` di `Kode ArduinoUno/smart_trash_esp32/secrets.h`, serta aktifkan sinkronisasi jam **NTP** (`configTime`) di `smart_trash_esp32.ino`.
- **Mengapa penting:**
  - Koneksi **TLS port 8883** mengenkripsi seluruh paket MQTT agar tidak bisa disadap (*sniffing*).
  - Sinkronisasi jam NTP memastikan ESP32 mengetahui tanggal saat ini ketika mengecek masa berlaku sertifikat TLS (mencegah gagal konek `rc=-2`).
  - Menyimpan kredensial di `secrets.h` memudahkan pemisahan file rahasia (lewat `.gitignore`) saat kode diunggah ke GitHub.

### Langkah 4: Verifikasi Data Masuk (*Latest Telemetry*)
1. Setelah ESP32 di-upload dan mendeteksi sampah, buka **`Devices & assets` → `Devices` → `SmartTrash_ESP32`**.
2. Status perangkat berubah menjadi **`Active`**.
3. Buka tab **`Latest telemetry`** dan pastikan ke-5 data masuk secara *real-time*:
   - `distance_cm` (jarak deteksi HC-SR04 dalam cm)
   - `jenis_sampah` (`"basah"` atau `"kering"`)
   - `rain_value` (nilai ADC sensor rainmeter `0–4095`)
   - `total_basah` (akumulasi jumlah sampah basah)
   - `total_kering` (akumulasi jumlah sampah kering)

---

## Tahap 3 — Alarm Rules, Retensi Time-Series (TTL), Dashboard Agregasi, & Akses Customer

### Bagian A: Membuat Aturan Alarm Kapasitas Penuh (`Alarm Rules`)
- **Navigasi:** Sidebar kiri **`Devices & assets`** → **`Device profiles`** → klik profil **`default`** → buka tab **`Alarm rules`**.
- **Langkah yang dilakukan:**
  1. Klik tombol **`+`** (*Add alarm rule*) → **`Create new alarm rule`**.
  2. **Aturan 1 — `Wadah Sampah Basah Penuh`**:
     - **Alarm type:** `Wadah Sampah Basah Penuh`
     - **Arguments:** `Add argument` → *Entity type* = `Current entity`, *Argument type* = `Latest telemetry`, *Time series key* = `total_basah`, *Argument name* = `total_basah`.
     - **Trigger conditions:** Severity = **`Critical`**, *Simple condition* → Argument `total_basah` (*Numeric*) **`greater or equal` (`>=`) `15`**.
     - **Clear condition:** Argument `total_basah` (*Numeric*) **`less than` (`<`) `15`**.
  3. **Aturan 2 — `Wadah Sampah Kering Penuh`**:
     - Dibuat terpisah dengan cara yang sama menggunakan key `total_kering`: Trigger **`>= 15`** (Severity `Critical`) dan Clear **`< 15`**.
- **Mengapa dibuat 2 aturan terpisah + Clear condition?**
  - Jika digabung dalam satu filter kondisi `AND`, alarm baru berbunyi kalau *kedua* wadah sama-sama mencapai 15. Dengan 2 aturan terpisah, salah satu wadah saja penuh (`15`) langsung memicu alarm!
  - Dengan adanya *Clear condition* (`< 15`), saat kamu menahan tombol **`BOOT`** di ESP32 untuk mereset hitungan kembali ke `0`, alarm di ThingsBoard **otomatis berstatus Cleared**!

---

### Bagian B: Mengatur Retensi Penyimpanan Data Time-Series (`TTL`)
- **Navigasi:** Sidebar kiri **`Data processing`** → **`Rule chains`** → klik **`Root Rule Chain`**.
- **Langkah yang dilakukan:**
  1. Pada kanvas *Rule Chain*, klik dua kali node berwarna hijau/biru **`save time series` (`Save Timeseries`)**.
  2. Di bagian **`Processing settings`**, buka **`Advanced settings`**.
  3. Ubah **`Default TTL*`** dari `0` menjadi **`2592000`** (*Units*: `Seconds` = **30 hari**, yaitu `30 × 24 × 3600` detik).
  4. Klik tombol centang **`Save`** di panel kanan atas, tutup panel node, lalu klik tombol oranye **`Apply changes` (ikon centang)** di kanan bawah kanvas *Rule Chain*.
- **Fungsi Teknis:** *Time-To-Live (TTL)* membatasi umur penyimpanan data historis time-series di database cloud selama 30 hari agar penyimpanan tetap efisien dan data lama otomatis dibersihkan sesuai kebijakan retensi data.

---

### Bagian C: Membangun Dashboard & Agregasi Time-Series
- **Navigasi:** Sidebar kiri **`Monitor`** → **`Dashboards`** → klik **`+ Add dashboard`** → **`Create new dashboard`**.
- **Judul Dashboard:** `Dashboard Smart Trash Bin IoT`
- **Langkah yang dilakukan di Mode Edit Dashboard:**
  1. **Membuat Entity Alias (`SmartTrash`)**:
     - Klik ikon **Entity aliases** di toolbar atas → **`Add alias`**.
     - *Alias name*: `SmartTrash` | *Filter type*: `Single entity` | *Type*: `Device` | *Device*: `SmartTrash_ESP32` → klik **`Add`** → **`Save`**.
     - *Fungsi:* Menghubungkan semua widget ke perangkat `SmartTrash_ESP32` secara terpusat.
  2. **Mengatur Agregasi Time-Series pada Timewindow Dashboard**:
     - Klik kontrol **Timewindow** di toolbar atas (`Realtime - last 1 hour`).
     - Pilih mode **`Realtime`** → **`Last 1 hour`**.
     - Ubah **`Aggregation`** dari `None` menjadi **`Average` (`AVG`)** dengan **`Grouping interval`** = **`1 minute`** → klik **`Update`**.
     - *Fungsi:* Menerapkan agregasi data time-series per 1 menit pada grafik sehingga tren pembacaan lebih bersih dan mudah dianalisis.
  3. **Menambahkan 4 Widget Kartu Nilai (*Value Card*)** (`+ Add new widget` → `Cards` → `Value card`, Datasource: *Entity alias* `SmartTrash`, satuan default `°C` dihapus lewat *Unit settings → Clear*):
     - `total_basah` → Label: **`Total Sampah Basah`**
     - `total_kering` → Label: **`Total Sampah Kering`**
     - `jenis_sampah` → Label: **`Jenis Sampah Terakhir`**
     - `rain_value` → Label: **`Nilai ADC Rainmeter`**
  4. **Membuat 2 Grafik Time-Series Terpisah (*Time series chart*)** (`+` → `Charts` → `Time series chart`):
     - *Mengapa dipisah menjadi 2 grafik?* Karena rentang nilai `rain_value` (`0–4095`) jauh lebih besar daripada jumlah sampah (`0–15`). Dengan dipisah, skala sumbu-Y masing-masing grafik menjadi proporsional dan mudah dibaca.
     - **Grafik 1 — `Grafik Sampah Basah & Kering`** (kiri, memakai *Dashboard time window* dengan Agregasi `Average` per `1 minute`): menampilkan `total_basah` dan `total_kering` (skala sumbu-Y otomatis `0–15`).
     - **Grafik 2 — `Grafik Nilai ADC Rainmeter`** (kanan, memakai *Dashboard time window* dengan Agregasi `Average` per `1 minute`): khusus menampilkan `rain_value` saja.
  5. **Menambahkan Tabel Alarm (*Alarms table*)** (`+` → `Alarm widgets` → `Alarms table`):
     - *Alarm source*: Entity alias `SmartTrash`.
     - Pada pengaturan **Table buttons**, dipastikan **`Allow alarms acknowledgment`** dan **`Allow alarms clear`** aktif (tercentang), sehingga setiap baris alarm (`Wadah Sampah Basah Penuh` atau `Wadah Sampah Kering Penuh`) juga bisa di-*Acknowledge* atau di-*Clear* manual lewat tombol menu (`⋮`) di baris alarmnya.
  6. **Menambahkan 2 Tombol Reset Alarm & Wadah via MQTT RPC (*Command button*)** (`+` → `Buttons` → `Command button`):
     - **Tombol 1 — `Reset Alarm & Wadah Basah`**: *Target device* = Entity alias `SmartTrash`, *On click* = `Execute RPC`, *Method* = **`resetBasah`**, *Timeout* = `5000` ms.
     - **Tombol 2 — `Reset Alarm & Wadah Kering`**: *Target device* = Entity alias `SmartTrash`, *On click* = `Execute RPC`, *Method* = **`resetKering`**, *Timeout* = `5000` ms.
     - *Cara kerja end-to-end:* Saat tombol ini diklik di Dashboard, ThingsBoard mengirim perintah RPC lewat MQTT TLS 8883 (`v1/devices/me/rpc/request/+`) ke ESP32. Fungsi `onMqttMessage()` di `smart_trash_esp32.ino` me-reset `totalBasah = 0` (atau `totalKering = 0`), memperbarui status LED Merah di rangkaian fisik, lalu mengirim telemetri `0` kembali ke ThingsBoard. Begitu nilai `0` (`< 15`) masuk, *Clear condition* pada Alarm Rule ThingsBoard otomatis mengubah status alarm terkait menjadi **Cleared**!
  7. Merapikan tata letak (*grid* 24 kolom: baris 1 = 4 Value Card, baris 2 = 2 Grafik berdampingan, baris 3 = Tabel Alarms penuh, baris 4 = 2 Tombol Reset berdampingan), lalu klik tombol centang **`Save`**.

---

### Bagian D: Konfigurasi Keamanan Akses Customer (*Role-Based Access Control / RBAC*)
- **Mengapa diperlukan:** Dalam sistem IoT produksi, pengguna operasional (misalnya petugas kebersihan) **tidak boleh** login memakai akun *Tenant Administrator* karena berisiko menghapus device, mengubah Rule Chain, atau melihat token rahasia. Mereka diberi akun **Customer** yang hanya bisa memantau dashboard miliknya (*read-only monitoring*).
- **Langkah yang dilakukan:**
  1. **Membuat Entitas Customer**:
     - Buka **`Customers & users`** → **`Customers`** → klik **`+ Add customer`**.
     - Isi **`Title*`**: `Pengelola Tempat Sampah` → klik **`Add`**.
  2. **Menugaskan (*Assign*) Device & Dashboard ke Customer**:
     - Buka **`Devices & assets` → `Devices`** → klik `SmartTrash_ESP32` → klik **`Manage owner and groups`** → ubah *Owner* menjadi **`Pengelola Tempat Sampah`** → klik **`Update`**.
     - Buka **`Monitor` → `Dashboards`** → klik ikon titik tiga (`⋮`) pada `Dashboard Smart Trash Bin IoT` → **`Dashboard details`** → **`Manage owner and groups`** → ubah *Owner* menjadi **`Pengelola Tempat Sampah`** → klik **`Update`**.
  3. **Membuat Akun Login Pengguna Customer**:
     - Buka **`Customers & users` → `Customers`** → klik **`Pengelola Tempat Sampah`** → klik **`Manage users`** → **`+ Add user`**.
     - Isi *Email*: `petugas.smarttrash@example.com`, *First name*: `Petugas`, *Last name*: `Kebersihan`, *Activation method*: `Display activation link` → klik **`Add`**.
  4. **Cara Mengaktifkan & Menguji Login Customer (Untuk Bukti Screenshot Laporan)**:
     - Buka jendela **Incognito / Private Window** di browser kamu (supaya sesi Tenant Admin utama tidak ter-logout).
     - Buka tautan aktivasi user Customer (bisa dilihat kembali kapan saja lewat menu `Customers → Pengelola Tempat Sampah → Manage users → klik user → Display activation link`), lalu buat password untuk akun `petugas.smarttrash@example.com`.
     - Setelah masuk sebagai `petugas.smarttrash@example.com`, buka menu **Dashboards** → **`Dashboard Smart Trash Bin IoT`** dan ambil screenshot sebagai bukti bahwa akun Customer hanya memiliki akses terbatas (tanpa menu *Rule chains* / *Device profiles* admin).

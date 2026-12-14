# Panduan Menjalankan Simulasi Wokwi — Smart Trash Bin ESP32

Karena Wokwi belum memiliki komponen sensor *Raindrop/Rainmeter* bawaan, sinyal analog **`AO` (`GPIO 34`)** disimulasikan menggunakan **Potensiometer (`0 – 3.3V` / ADC `0 – 4095`)** yang perilakunya 100% identik dengan sensor Rainmeter fisik:
- **Posisi kanan penuh (`ADC = 4095`)** = Pelat kering / **Sampah Kering**
- **Diputar ke kiri (`ADC < 3750`)** = Pelat terkena air / **Sampah Basah**

Seluruh pin lainnya sama persis dengan rangkaian fisik kamu:
- **HC-SR04**: `TRIG = GPIO 5`, `ECHO = GPIO 18`
- **Rainmeter (Potensiometer)**: `SIG/AO = GPIO 34`
- **Servo Pemilah**: `PWM = GPIO 2`
- **LED Hijau (Deteksi 1 dtk)**: `GPIO 26` + Resistor `220 Ω`
- **LED Merah (Penuh 15 sampah)**: `GPIO 27` + Resistor `220 Ω`
- **Tombol Biru Reset Wadah**: `GPIO 0` (mewakili tombol `BOOT` ESP32)

---

## Langkah Memasang di Website Wokwi (1 Menit)

1. Buka [https://wokwi.com/projects/new/esp32](https://wokwi.com/projects/new/esp32) (login dulu dengan akun Google/GitHub agar nanti bisa klik **Save** & **Share**).
2. **Tab `sketch.ino`**: hapus semua isinya, lalu *copy-paste* seluruh isi file `Simulasi Wokwi/sketch.ino`.
3. **Tab `diagram.json`**: klik tab `diagram.json`, hapus semua isinya, lalu *copy-paste* seluruh isi file `Simulasi Wokwi/diagram.json` → gambar rangkaian lengkap akan langsung muncul otomatis!
4. **Tab `libraries.txt`**:
   - Jika tab `libraries.txt` belum ada, klik tombol panah kecil **`v`** (atau `+`) di samping tab → pilih **`Library Manager`** → klik **`+`** lalu tambahkan **`ESP32Servo`** dan **`PubSubClient`** *(atau buat file baru bernama `libraries.txt` dan tempel isi `Simulasi Wokwi/libraries.txt`)*.
5. Klik tombol hijau **Play (`Start the simulation`)**!

---

## Cara Menguji Skenario di Wokwi

1. **Kondisi Standby Awal**:
   - Jarak awal HC-SR04 sudah disetel di **`25 cm`** (`> 15 cm`) dan potensiometer di **`4095` (Kering)**.
2. **Uji Sampah Kering**:
   - Klik komponen **HC-SR04**, geser slider jarak ke **`< 15 cm`** (misalnya **`8 cm`**), lalu kembalikan ke `25 cm`.
   - **LED Hijau** langsung menyala selama **1 detik**, lalu mati.
   - Biarkan **Potensiometer** tetap di kanan (`ADC = 4095`) selama 4 detik → **Servo** miring ke **KANAN (`155°`)** selama 3 detik, lalu kembali ke tengah (`90°`).
3. **Uji Sampah Basah**:
   - Klik **HC-SR04**, geser jarak ke **`< 15 cm`** sebentar.
   - Saat **LED Hijau** menyala / selama pembacaan 4 detik, putar **Potensiometer** ke kiri (agar nilai ADC turun `< 3750`).
   - **Servo** akan miring ke **KIRI (`25°`)** untuk membuang ke wadah basah, lalu kembali ke tengah (`90°`). *(Setelah itu putar potensiometer kembali ke kanan untuk simulasi pelat kering kembali).*
4. **Uji Wadah Penuh & Tombol Reset**:
   - Saat salah satu wadah mencapai **`15`** sampah, **LED Merah** akan menyala terus.
   - Klik tombol biru **`RESET WADAH`** (`GPIO 0`) → hitungan kembali `0` dan **LED Merah** langsung mati!
5. **Simpan Link untuk Laporan**:
   - Klik tombol **`Save`** di kiri atas Wokwi → klik **`Share`** → salin *Public/Unlisted Link*-nya untuk dimasukkan ke laporan akhir dan `README.md` GitHub!

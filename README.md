# Sistem Monitoring Ketinggian Air Tandon Hemat Daya (ESP32 & HC-SR04)

Sistem pengukuran ketinggian air tandon berbasis **ESP32** dan sensor ultrasonik **HC-SR04** yang dilengkapi dashboard web lokal melalui WiFi SoftAP serta manajemen daya menggunakan *CPU Frequency Scaling* (80 MHz), *Light-Sleep* antar-ping, dan *Deep-Sleep* antar-siklus.

---

## 1. Identitas Kelompok

| Nama | NRP |
| :--- | :--- |
| Anisa Hasna Mufida | 5024241071 |
| Rayyan Fathanza | 5024241056 |

---

## 2. Deskripsi Proyek

Proyek ini merupakan implementasi sistem monitoring ketinggian air tandon berbasis mikrokontroler **ESP32** yang berfokus pada efisiensi konsumsi daya dan kemudahan pemantauan lokal melalui antarmuka web. Pada setiap siklus bangun, ESP32 melakukan 5 kali pembacaan jarak ke permukaan air menggunakan sensor ultrasonik **HC-SR04**, menghitung rata-rata jarak yang valid, lalu mengonversinya menjadi ketinggian air (cm) dan persentase isi tandon (%).

Hasil pengukuran disimpan ke dalam memori RTC hingga 30 siklus terakhir sehingga tetap tersimpan saat ESP32 memasuki mode *Deep-Sleep*. ESP32 kemudian mengaktifkan WiFi Access Point lokal (`TandonAir-ESP32`) untuk menampilkan dashboard web pemantauan, riwayat pengukuran, tombol kontrol siklus otomatis, dan kalkulator estimasi umur baterai 2000 mAh.

Fitur utama sistem:

- **CPU Frequency Scaling**: Menurunkan clock CPU ke **80 MHz** saat fase aktif untuk menekan arus kerja.
- **Multi-Sample Averaging**: Mengambil **5 sampel** (`SAMPLE_COUNT = 5`) per siklus bangun untuk meredam *noise* pembacaan.
- **Light-Sleep Antar-Ping**: ESP32 masuk ke mode *Light-Sleep* selama **60 ms** di antara setiap ping ultrasonik.
- **Deep-Sleep Antar-Siklus**: Ketika siklus otomatis aktif, setelah jendela WiFi AP **45 detik** selesai, ESP32 mematikan WiFi lalu masuk ke mode *Deep-Sleep* selama **120 detik (2 menit)**.
- **Wake-up Ganda**: ESP32 dapat bangun dari *Deep-Sleep* melalui timer internal 2 menit atau dengan menekan tombol `BOOT` (`GPIO 0`, EXT0 wake-up).
- **Retensi Data di RTC Memory**: Penghitung siklus (`bootCount`), status mode siklus otomatis (`autoCycle`), hasil ping terakhir, serta riwayat hingga **30 pengukuran** (`MAX_DATA = 30`) disimpan menggunakan atribut `RTC_DATA_ATTR`.
- **Dashboard Web Lokal**: Menyediakan server HTTP pada `http://192.168.4.1` dengan endpoint `/api/data`, `/api/start`, dan `/api/stop`.

### Tampilan Web Dashboard

![Tampilan Web Dashboard](assets/web_ui.png)

---

## 3. Komponen yang Dibutuhkan

| No | Komponen | Jumlah | Fungsi |
| :---: | :--- | :---: | :--- |
| 1 | ESP32 DevKit (`esp32dev`) | 1 | Mikrokontroler utama, server web lokal, dan pengatur mode *sleep* |
| 2 | Sensor Ultrasonik HC-SR04 | 1 | Mengukur jarak dari sensor ke permukaan air |
| 3 | Resistor 1 kΩ (R1) | 1 | Pembagi tegangan (*voltage divider*) jalur `ECHO` |
| 4 | Resistor 2 kΩ (R2) | 1 | Pembagi tegangan (*voltage divider*) jalur `ECHO` |
| 5 | Breadboard | 1 | Media perakitan rangkaian |
| 6 | Kabel Jumper (Male-Male / Male-Female) | Secukupnya | Penghubung antar komponen |
| 7 | Kabel Data Micro-USB / USB-C | 1 | Upload firmware dan pembacaan Serial Monitor |

---

## 4. Skema Rangkaian

### Pemetaan Pin (Pinout)

| Pin HC-SR04 | Pin ESP32 | Keterangan |
| :--- | :--- | :--- |
| `VCC` | `VIN` / `5V` | Catu daya sensor 5 V |
| `GND` | `GND` | Ground bersama |
| `TRIG` | `GPIO 26` | Sinyal pemicu 10 µs dari ESP32 (`OUTPUT`) |
| `ECHO` | `GPIO 25` | Melalui pembagi tegangan R1 = 1 kΩ & R2 = 2 kΩ (`INPUT`) |

Peringatan: Pin `ECHO` pada HC-SR04 mengeluarkan logika 5 V, sedangkan pin GPIO ESP32 hanya toleran hingga 3,3 V. Wajib gunakan rangkaian pembagi tegangan (R1 = 1 kΩ dan R2 = 2 kΩ) agar `GPIO 25` tetap aman dan tidak rusak.

### Diagram Rangkaian

```text
+---------------+                                  +---------------+
|    ESP32      |                                  |    HC-SR04    |
|               |                                  |               |
|      VIN (5V) +----------------------------------+ VCC           |
|               |                                  |               |
|       GPIO 26 +----------------------------------+ TRIG          |
|               |                                  |               |
|               |          R1 (1 kOhm)             |               |
|       GPIO 25 +----+---[===========]-------------+ ECHO          |
|               |    |                             |               |
|               |   [ ] R2 (2 kOhm)                |               |
|               |    |                             |               |
|           GND +----+-----------------------------+ GND           |
+---------------+                                  +---------------+
```

---

## 5. Teori Dasar

### 5.1 Sensor Ultrasonik HC-SR04

HC-SR04 bekerja berdasarkan prinsip waktu tempuh pantulan gelombang suara ultrasonik (*Time of Flight*) pada frekuensi 40 kHz:

1. Mikrokontroler mengirim pulsa `HIGH` selama **10 µs** ke pin `TRIG`.
2. Sensor memancarkan *burst* gelombang ultrasonik 40 kHz dan menaikkan pin `ECHO` ke `HIGH` hingga pantulan kembali diterima.
3. Firmware mengukur durasi pulsa `HIGH` menggunakan timer mikrodetik ESP32 (`esp_timer_get_time()`), dengan batas timeout `ECHO_TIMEOUT_US = 30000` µs (setara jarak ±5 meter).

Karena gelombang menempuh jarak bolak-balik (sensor ke permukaan air lalu kembali ke sensor), jarak satu arah dihitung dengan rumus:

$$\text{Jarak (cm)} = \frac{t_{\text{echo}}(\mu\text{s}) \times v_{\text{suara}}}{2} = \frac{t_{\text{echo}} \times 0.0343}{2}$$

dengan kecepatan suara di udara $v_{\text{suara}} \approx 343\text{ m/s} = 0.0343\text{ cm/}\mu\text{s}$.

### 5.2 Konversi ke Ketinggian dan Persentase Air

Sensor dipasang di bagian atas tandon menghadap ke bawah. Jika tinggi total tandon adalah `TANK_HEIGHT` (bawaan: `100.0 cm`), maka tinggi air dan persentase pengisian dihitung dari rata-rata jarak valid ($\bar{d}$):

$$\text{Tinggi Air (cm)} = \text{constrain}(\text{TANK\_HEIGHT} - \bar{d},\ 0,\ \text{TANK\_HEIGHT})$$

$$\text{Persentase Air (\%)} = \left(\frac{\text{Tinggi Air}}{\text{TANK\_HEIGHT}}\right) \times 100\%$$

### 5.3 Pembagi Tegangan (*Voltage Divider*)

Untuk menurunkan tegangan keluaran `ECHO` dari 5 V menjadi level logika yang aman bagi ESP32 (maksimum 3,3 V), digunakan dua buah resistor seri $R_1 = 1\text{ k}\Omega$ dan $R_2 = 2\text{ k}\Omega$:

$$V_{\text{out}} = V_{\text{in}} \times \frac{R_2}{R_1 + R_2} = 5\text{ V} \times \frac{2\text{ k}\Omega}{1\text{ k}\Omega + 2\text{ k}\Omega} \approx 3.33\text{ V}$$

### 5.4 Strategi Hemat Daya dan Estimasi Umur Baterai

| Teknik | Implementasi di Kode | Manfaat |
| :--- | :--- | :--- |
| **CPU Clock Scaling** | `setCpuFrequencyMhz(80)` | Menurunkan arus dinamis CPU selama fase aktif dibandingkan default 240 MHz. |
| **Light-Sleep** | `esp_light_sleep_start()` (60 ms) | Menghentikan clock CPU di sela-sela 5 ping ultrasonik sambil mempertahankan isi RAM dan status GPIO. |
| **Deep-Sleep** | `esp_deep_sleep_start()` (120 s) | Mematikan WiFi, CPU, RAM utama, dan periferal digital antar-siklus; hanya RTC domain yang aktif. |
| **Wake-up Tombol BOOT** | `esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0)` | Memungkinkan ESP32 dibangunkan lebih cepat secara manual tanpa menunggu timer 120 detik. |
| **RTC Memory** | `RTC_DATA_ATTR` (`bootCount`, `riwayat`, `autoCycle`) | Mempertahankan data pengukuran dan status siklus melintasi *Deep-Sleep* tanpa menulis ke flash. |

Pada dashboard web juga tersedia kalkulator estimasi umur baterai (bawaan **2000 mAh**) menggunakan arus rata-rata berbobot waktu dari keempat fase kerja:

$$I_{\text{avg}} = \frac{I_{\text{act}} \cdot t_{\text{act}} + I_{\text{light}} \cdot t_{\text{light}} + I_{\text{wifi}} \cdot t_{\text{wifi}} + I_{\text{deep}} \cdot t_{\text{deep}}}{t_{\text{act}} + t_{\text{light}} + t_{\text{wifi}} + t_{\text{deep}}}$$

$$\text{Estimasi Umur (jam)} = \frac{C_{\text{baterai (mAh)}}}{I_{\text{avg (mA)}}}$$

### 5.5 Alur Kerja Sistem

```text
  [Bangun: Power-On / Timer 120s / Tombol BOOT]
                       |
                       v
        Set CPU 80 MHz & Serial 115200 bps
                       |
                       v
            bootCount++ (RTC Memory)
                       |
                       v
  +---> Ping ultrasonik (TRIG 10 us, ukur ECHO)
  |               |
  |         Belum ping ke-5?
  |          |-- Ya  --> Serial.flush() -> Light-Sleep 60 ms --+
  |          |-- Tidak                                         |
  |              |                                             |
  +<-------------+                                             |
                       |                                       |
                       v                                       |
   Hitung rata-rata jarak, tinggi air, & simpan ke RTC Memory
                       |
                       v
      Nyalakan WiFi SoftAP (TandonAir-ESP32) & Web Server
                       |
                       v
       Layani HTTP (/, /api/data, /api/start, /api/stop)
                       |
                       v
      autoCycle aktif & waktu AP >= 45 detik?
          |-- Tidak --> Tetap standby melayani Web Dashboard
          |-- Ya
              |
              v
    Matikan WiFi, aktifkan wake-up Timer 120s & tombol BOOT
                       |
                       v
                 Deep-Sleep 120 detik
```

---

## 6. Cara Menggunakan

### 6.1 Prasyarat

1. **Visual Studio Code** dengan ekstensi **PlatformIO IDE** terinstal.
2. Driver USB-to-UART sesuai modul ESP32 yang digunakan (umumnya **CP210x** atau **CH340**).
3. Kabel data USB yang mendukung transfer data (bukan hanya pengisian daya).

### 6.2 Struktur Direktori Proyek

```text
FP Embed Alt C/
├── assets/
│   └── web_ui.png        # Screenshot tampilan dashboard web
├── include/
│   └── web_ui.h          # Kode HTML, CSS, dan JS dashboard web (PROGMEM)
├── lib/
├── src/
│   └── main.cpp          # Kode utama firmware ESP32
├── test/
├── platformio.ini        # Konfigurasi PlatformIO (board, platform, baud rate)
└── README.md             # Dokumentasi proyek
```

### 6.3 Konfigurasi dan Kalibrasi

Sesuaikan konstanta di bagian atas [src/main.cpp](src/main.cpp) sesuai perangkat keras dan wadah pengujian:

| Konstanta | Nilai Bawaan | Keterangan |
| :--- | :--- | :--- |
| `TRIG_PIN` | `26` | Pin GPIO untuk sinyal `TRIG` HC-SR04 |
| `ECHO_PIN` | `25` | Pin GPIO untuk sinyal `ECHO` (via pembagi tegangan) |
| `BOOT_BTN_PIN` | `GPIO_NUM_0` | Pin tombol `BOOT` untuk wake-up manual dari *Deep-Sleep* |
| `TANK_HEIGHT` | `100.0f` | Tinggi fisik tandon dari dasar hingga posisi sensor (cm) |
| `SAMPLE_COUNT` | `5` | Jumlah sampel ping per siklus bangun |
| `LIGHT_SLEEP_US` | `60 ms` | Jeda *Light-Sleep* antar-ping |
| `AP_TIME_SEC` | `45` | Durasi WiFi AP aktif sebelum masuk *Deep-Sleep* saat siklus otomatis aktif (detik) |
| `DEEP_SLEEP_SEC` | `120` | Jeda *Deep-Sleep* antar-siklus (detik) |
| `ECHO_TIMEOUT_US` | `30000` | Batas waktu tunggu pantulan echo (~5 meter) |
| `MAX_DATA` | `30` | Jumlah maksimum riwayat pengukuran di memori RTC |
| `WIFI_SSID` | `TandonAir-ESP32` | Nama jaringan WiFi Access Point ESP32 |
| `WIFI_PASS` | `12345678` | Kata sandi jaringan WiFi Access Point ESP32 |

### 6.4 Build, Upload, dan Monitoring

#### Menggunakan GUI PlatformIO di VS Code
1. Buka folder proyek `FP Embed Alt C` di VS Code.
2. Hubungkan ESP32 ke komputer melalui kabel USB.
3. Pada *toolbar* bawah PlatformIO:
   - Klik ikon **✓ (Build)** untuk mengompilasi firmware.
   - Klik ikon **→ (Upload)** untuk mengunggah firmware ke ESP32.
   - Klik ikon **🔌 (Serial Monitor)** untuk melihat hasil pembacaan pada baud rate `115200`.

#### Menggunakan CLI PlatformIO

```powershell
# Build firmware
pio run

# Upload ke ESP32 (port terdeteksi otomatis)
pio run -t upload

# Atau tentukan port secara manual (contoh: COM6)
pio run -t upload --upload-port COM6

# Buka Serial Monitor
pio device monitor -b 115200
```

Catatan: Jika perintah `pio` belum terdaftar di `PATH` Windows, gunakan jalur lengkap `C:\Users\<USER>\.platformio\penv\Scripts\pio.exe`.

### 6.5 Mengakses Dashboard Web

1. Pastikan ESP32 sudah menyala setelah proses upload selesai.
2. Hubungkan laptop atau ponsel ke jaringan WiFi `TandonAir-ESP32` dengan kata sandi `12345678`.
3. Buka browser lalu akses alamat `http://192.168.4.1`.
4. Klik tombol **Mulai Siklus** untuk mengaktifkan siklus otomatis (WiFi AP aktif selama 45 detik lalu masuk *Deep-Sleep* selama 120 detik), atau klik **Matikan Siklus** agar ESP32 tetap standby di mode WiFi AP.
5. Saat ESP32 sedang *Deep-Sleep*, tekan tombol `BOOT` pada board ESP32 untuk membangunkannya secara manual sebelum timer 120 detik berakhir.

### 6.6 Contoh Output Serial Monitor

```text
Siklus 1 (Power-On)
Ping 1: 42.35 cm
Ping 2: 42.18 cm
Ping 3: 42.40 cm
Ping 4: 42.25 cm
Ping 5: 42.30 cm
Tinggi air: 57.70 cm (57.7%)
192.168.4.1
Masuk Deep-Sleep 120 detik
```

Catatan: Baris `Masuk Deep-Sleep 120 detik` hanya muncul ketika mode siklus otomatis aktif dan durasi WiFi AP selama 45 detik telah selesai.

### 6.7 Troubleshooting

| Masalah | Penyebab Umum & Solusi |
| :--- | :--- |
| `WindowsLongPathError` saat mengunduh platform | Terjadi jika memakai `pioarduino` Arduino-ESP32 4.0.0 saat `LongPathsEnabled = 0` di Windows. Solusi sudah diterapkan pada [platformio.ini](platformio.ini) dengan menggunakan `platform = platformio/espressif32@8.0.0`. |
| Upload gagal (`Timed out waiting for packet header` / `Wrong boot mode`) | Tutup Serial Monitor lain yang mungkin mengunci port COM, lalu tahan tombol `BOOT` pada ESP32 saat proses `Connecting...` muncul. |
| Output `Timeout` pada ping | Periksa sambungan kabel `VCC` (5 V), `GND`, `TRIG` (`GPIO 26`), dan pembagi tegangan `ECHO` (`GPIO 25`). Pastikan objek berada dalam rentang kerja sensor (2 cm – 400 cm). |
| Dashboard web tidak bisa dibuka | Pastikan perangkat sudah terhubung ke WiFi `TandonAir-ESP32` dan ESP32 tidak sedang berada dalam fase *Deep-Sleep* (tekan tombol `BOOT` untuk membangunkan). |
| Garis merah pada `#include <Arduino.h>` padahal Build sukses | Masalah *cache* IntelliSense di VS Code. Jalankan `Ctrl + Shift + P`, pilih `PlatformIO: Rebuild IntelliSense Index`, lalu `Developer: Reload Window`. |

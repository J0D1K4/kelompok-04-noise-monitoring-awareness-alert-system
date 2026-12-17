# Firmware – Noise Monitoring and Awareness Alert System

Folder ini berisi source code dan konfigurasi firmware untuk **Noise Monitoring and Awareness Alert System** berbasis ESP32 DevKit V1 (ESP32-WROOM-32).

Firmware dikembangkan menggunakan PlatformIO dengan Arduino Framework dan memanfaatkan FreeRTOS untuk menjalankan beberapa proses secara paralel. Sistem juga dilengkapi konektivitas Wi-Fi dan MQTT untuk mendukung pemantauan serta pengaturan sistem secara jarak jauh melalui MQTTX.

## 1. Fitur Firmware

Firmware memiliki beberapa fungsi utama:

- Membaca sinyal analog dari sensor suara secara berkala.
- Mengklasifikasikan kondisi kebisingan menjadi NORMAL, WARNING, dan ALERT.
- Mengatur indikator LED dan buzzer berdasarkan kondisi kebisingan.
- Menampilkan informasi pemantauan melalui LCD 16x2.
- Mengubah sensitivitas pemantauan melalui push button.
- Mengirimkan data pemantauan melalui MQTT.
- Menerima perintah untuk mengatur sensitivitas dan buzzer melalui MQTTX.
- Menjalankan proses sistem menggunakan lima task FreeRTOS.

## 2. Struktur Task FreeRTOS

Firmware menggunakan lima task dengan pembagian tanggung jawab sebagai berikut:

| Task | Prioritas | Fungsi |
|---|---:|---|
| Sensor Task | 3 | Membaca sensor suara dan menghitung nilai peak-to-peak. |
| Processing Task | 2 | Mengolah data sensor, menjalankan klasifikasi kondisi, serta mengatur LED dan buzzer. |
| Button Task | 2 | Membaca push button dan mengatur sensitivitas pemantauan. |
| Display Task | 1 | Memperbarui informasi pada LCD. |
| MQTT Task | 1 | Mengelola koneksi Wi-Fi, koneksi MQTT, pengiriman data, dan penerimaan perintah. |

Pembagian task tersebut bertujuan agar proses pembacaan sensor, pemrosesan data, antarmuka lokal, dan komunikasi IoT dapat berjalan secara terpisah.

## 3. Komunikasi Antar-Task

Komunikasi dan pertukaran data antar-task menggunakan enam FreeRTOS Queue:

| Queue | Fungsi |
|---|---|
| `sensorQueue` | Mengirimkan hasil pembacaan sensor ke Processing Task. |
| `displayQueue` | Mengirimkan data kondisi sistem ke Display Task. |
| `sensitivityQueue` | Mengirimkan perubahan sensitivitas ke Processing Task. |
| `buttonSyncQueue` | Menyinkronkan pengaturan sensitivitas dengan Button Task. |
| `buzzerQueue` | Mengirimkan pengaturan buzzer ke Processing Task. |
| `mqttDataQueue` | Menyediakan data pemantauan untuk MQTT Task. |

Queue menggunakan panjang satu elemen karena sistem memprioritaskan penggunaan data terbaru.

## 4. Sistem Pemantauan Kebisingan

Pembacaan sensor dilakukan dengan mengambil 40 sampel untuk memperoleh nilai minimum dan maksimum. Selisih keduanya digunakan sebagai nilai peak-to-peak:

`Noise Level = Maximum Sample - Minimum Sample`

Nilai tersebut digunakan untuk menentukan kondisi kebisingan berdasarkan tingkat sensitivitas yang dipilih.

| Sensitivitas | Ambang ALERT |
|---|---:|
| LOW | 30 |
| MEDIUM | 20 |
| HIGH | 10 |

Ambang WARNING ditentukan sebesar 60% dari ambang ALERT. Klasifikasi kondisi sistem terdiri dari:

- **NORMAL:** Nilai pembacaan berada di bawah ambang WARNING.
- **WARNING:** Nilai pembacaan mencapai ambang WARNING.
- **ALERT:** Nilai pembacaan mencapai atau melebihi ambang ALERT.

Nilai yang ditampilkan merupakan pembacaan relatif dari sinyal analog sensor suara, bukan hasil pengukuran tingkat tekanan suara terkalibrasi dalam satuan dB SPL.

## 5. Integrasi Wi-Fi dan MQTT

Komunikasi IoT menggunakan Wi-Fi dan protokol MQTT. Firmware menggunakan dua topic utama:

| Topic | Arah Komunikasi | Fungsi |
|---|---|---|
| `noise/monitor` | ESP32 → MQTT Broker | Mengirimkan data pemantauan sistem. |
| `noise/control` | MQTTX → ESP32 | Menerima perintah pengaturan sistem. |

### 5.1 Data Pemantauan

ESP32 mengirimkan data dalam format JSON melalui topic `noise/monitor` setiap satu detik.

Contoh payload:

```json
{
  "noise_level": 15,
  "status": "WARNING",
  "sensitivity": "MEDIUM",
  "buzzer_enabled": true
}
```

### 5.2 Perintah Kendali Jarak Jauh

Pengaturan sensitivitas dapat dilakukan dengan mengirimkan payload berikut melalui topic `noise/control`:

```json
{
  "command": "sensitivity",
  "value": "HIGH"
}
```

Pengaturan buzzer dapat dilakukan dengan mengirimkan:

```json
{
  "command": "buzzer",
  "value": false
}
```

Perintah tersebut memungkinkan pengguna mengubah sensitivitas pemantauan dan mengaktifkan atau menonaktifkan buzzer melalui MQTTX.

## 6. Konfigurasi dan Penggunaan Firmware

### 6.1 Persiapan

Perangkat lunak dan konfigurasi yang diperlukan:

- Visual Studio Code.
- PlatformIO IDE.
- ESP32 DevKit V1.
- Koneksi Wi-Fi.
- MQTT Broker.
- MQTTX untuk pengujian komunikasi MQTT.

### 6.2 Konfigurasi Kredensial

Firmware memerlukan file `secrets.h` untuk menyimpan informasi Wi-Fi dan MQTT Broker.

Buat file `secrets.h` di dalam folder `firmware/include/`, kemudian isi dengan konfigurasi berikut:

```cpp
#pragma once

#define WIFI_SSID "nama_wifi"
#define WIFI_PASSWORD "password_wifi"

#define MQTT_BROKER "alamat_broker"
#define MQTT_PORT 1883
```

Sesuaikan konfigurasi dengan jaringan Wi-Fi dan MQTT Broker yang digunakan.

**Catatan:** File `secrets.h` tidak disertakan dalam repository karena berisi kredensial pribadi. File tersebut juga telah dimasukkan ke dalam `.gitignore`.

### 6.3 Mengunggah Firmware

1. Buka folder `firmware` menggunakan Visual Studio Code.
2. Pastikan PlatformIO telah terpasang.
3. Buat dan sesuaikan file `include/secrets.h`.
4. Hubungkan ESP32 ke komputer.
5. Pilih environment `esp32dev`.
6. Lakukan proses Build dan Upload melalui PlatformIO.
7. Buka Serial Monitor dengan baud rate 115200 untuk melihat informasi sistem.

## 7. Catatan Pengujian

Pengujian firmware mencakup fungsi pembacaan sensor, klasifikasi kondisi kebisingan, indikator LED, buzzer, LCD, push button, serta implementasi task FreeRTOS.

Pengujian integrasi IoT dilakukan melalui MQTTX untuk memastikan pengiriman data pemantauan dan penerimaan perintah kendali jarak jauh melalui MQTT.

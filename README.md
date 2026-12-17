# Noise Monitoring and Awareness Alert System

Sistem pemantauan kebisingan lingkungan berbasis ESP32 yang dirancang untuk membaca perubahan tingkat suara, mengklasifikasikan kondisi kebisingan, serta memberikan peringatan kepada pengguna melalui indikator visual dan audio.

Proyek ini dikembangkan sebagai penerapan sistem embedded dengan memanfaatkan sensor suara, FreeRTOS, dan komunikasi Wi-Fi serta MQTT. Sistem mendukung pemantauan kondisi kebisingan secara lokal maupun melalui MQTTX, serta pengaturan beberapa konfigurasi sistem dari jarak jauh.

## 1. Project Overview

Noise Monitoring and Awareness Alert System merupakan sistem pemantauan kebisingan lingkungan yang menggunakan microphone analog sebagai masukan. Data pembacaan sensor diproses oleh ESP32 untuk menentukan kondisi kebisingan berdasarkan tiga kategori, yaitu NORMAL, WARNING, dan ALERT.

Informasi kondisi sistem ditampilkan melalui LCD 1602 I2C dan indikator LED. Buzzer digunakan sebagai peringatan audio ketika kondisi mencapai kategori ALERT. Pengguna dapat mengubah sensitivitas pemantauan melalui push button maupun perintah MQTT.

Sistem menggunakan FreeRTOS untuk mengelola beberapa proses secara multitasking. Konektivitas Wi-Fi dan protokol MQTT digunakan untuk mengirimkan informasi pemantauan serta menerima perintah konfigurasi melalui MQTTX.

## 2. Project Objectives

- Memantau perubahan tingkat suara lingkungan secara berkala.
- Mengolah hasil pembacaan sensor suara menggunakan ESP32.
- Mengklasifikasikan kondisi kebisingan menjadi NORMAL, WARNING, dan ALERT.
- Memberikan informasi melalui LCD dan indikator LED.
- Memberikan peringatan audio menggunakan buzzer.
- Menyediakan pengaturan sensitivitas melalui push button.
- Menerapkan FreeRTOS untuk pengelolaan proses secara multitasking.
- Mengimplementasikan komunikasi Wi-Fi dan MQTT untuk pemantauan serta konfigurasi jarak jauh.

## 3. System Features

| Fitur | Deskripsi |
|---|---|
| Sound Monitoring | Membaca sinyal suara lingkungan melalui microphone analog. |
| Noise Classification | Mengklasifikasikan kondisi menjadi NORMAL, WARNING, dan ALERT. |
| Sensitivity Control | Mengatur sensitivitas melalui push button maupun MQTT. |
| Local Display | Menampilkan nilai pembacaan dan status melalui LCD 1602 I2C. |
| Visual Alert | Memberikan indikasi kondisi menggunakan LED merah, kuning, dan hijau. |
| Audio Alert | Memberikan peringatan menggunakan active buzzer. |
| FreeRTOS Task Management | Memisahkan proses sistem menggunakan lima task FreeRTOS. |
| MQTT Monitoring | Mengirimkan informasi kondisi sistem melalui MQTT. |
| Remote Configuration | Menerima perintah pengaturan sensitivitas dan buzzer melalui MQTT. |

## 4. Hardware Components

| Komponen | Fungsi |
|---|---|
| ESP32 DevKit V1 (ESP32-WROOM-32) | Mikrokontroler utama. |
| Analog Microphone Sensor | Mendeteksi perubahan suara lingkungan. |
| LCD 1602 I2C | Menampilkan nilai pembacaan dan status sistem. |
| Red LED | Indikator kondisi ALERT. |
| Yellow LED | Indikator kondisi WARNING. |
| Green LED | Indikator kondisi NORMAL. |
| Active Buzzer | Memberikan peringatan audio. |
| Push Button | Mengubah tingkat sensitivitas pemantauan. |

## 5. System Block Diagram

Diagram blok sistem menggambarkan hubungan antara microphone analog, ESP32, antarmuka pengguna, indikator, aktuator, serta konektivitas Wi-Fi dan MQTT.

Diagram akan disertakan pada folder `gambar/`.

## 6. Pin Configuration and Wiring

Konfigurasi pin perangkat keras yang digunakan dalam firmware:

| Komponen | Pin ESP32 |
|---|---|
| Microphone Analog | GPIO 34 |
| Red LED | GPIO 25 |
| Yellow LED | GPIO 26 |
| Green LED | GPIO 27 |
| Active Buzzer | GPIO 32 |
| Push Button | GPIO 33 |
| LCD SDA | GPIO 21 |
| LCD SCL | GPIO 22 |

Push button menggunakan konfigurasi `INPUT_PULLUP`. Diagram wiring akan disertakan pada folder `gambar/`.

## 7. Software and Dependencies

Perangkat lunak dan library yang digunakan:

- Visual Studio Code
- PlatformIO
- Arduino Framework
- FreeRTOS
- hd44780 untuk LCD 1602 I2C
- PubSubClient untuk komunikasi MQTT
- ArduinoJson untuk pemrosesan data JSON
- MQTTX sebagai aplikasi klien MQTT

## 8. Installation and How to Run

Pengembangan firmware dilakukan menggunakan PlatformIO dengan board ESP32 DevKit V1 dan framework Arduino.

Langkah umum menjalankan firmware:

1. Buka folder `firmware/` menggunakan Visual Studio Code dengan ekstensi PlatformIO.
2. Siapkan file `secrets.h` pada folder `firmware/include/`.
3. Isi konfigurasi Wi-Fi dan MQTT sesuai jaringan serta broker yang digunakan.
4. Pastikan seluruh library pada `platformio.ini` telah terpasang.
5. Hubungkan ESP32 ke komputer.
6. Lakukan proses Build dan Upload melalui PlatformIO.
7. Buka Serial Monitor dengan baud rate 115200 untuk melihat informasi sistem.

File `secrets.h` tidak disertakan dalam repository karena berisi informasi kredensial. Pengguna perlu membuat file tersebut secara lokal dengan konfigurasi berikut:

```cpp
#pragma once

#define WIFI_SSID "nama_wifi"
#define WIFI_PASSWORD "password_wifi"

#define MQTT_BROKER "alamat_broker"
#define MQTT_PORT 1883
```

Sesuaikan alamat broker dan port dengan layanan MQTT yang digunakan. Jangan mengunggah kredensial pribadi ke repository publik.

## 9. Testing and Results

Pengujian sistem mencakup beberapa bagian, yaitu:

- Pengujian pembacaan sensor suara.
- Pengujian klasifikasi NORMAL, WARNING, dan ALERT.
- Pengujian respons LCD, LED, dan buzzer.
- Pengujian perubahan sensitivitas melalui push button.
- Pengujian multitasking FreeRTOS.
- Pengujian komunikasi Wi-Fi dan MQTT.
- Pengujian pemantauan dan konfigurasi melalui MQTTX.
- Pengujian sistem pada kondisi jaringan normal dan gangguan jaringan.

Dokumentasi hasil pengujian disertakan melalui laporan dan video demonstrasi proyek.

## 10. Project Development Status

| Komponen/Fitur | Status Implementasi |
|---|---|
| ESP32 DevKit V1 | Digunakan sebagai mikrokontroler utama. |
| Microphone | Pembacaan analog dan pengolahan nilai tersedia dalam firmware. |
| Noise Classification | Klasifikasi NORMAL, WARNING, dan ALERT tersedia dalam firmware. |
| FreeRTOS | Lima task telah diimplementasikan. |
| Queue Communication | Enam queue digunakan untuk komunikasi antartask. |
| LCD 1602 I2C | Implementasi tersedia dalam firmware. |
| LED Indicator | Logika pengendalian tersedia dalam firmware. |
| Active Buzzer | Logika peringatan tersedia dalam firmware. |
| Push Button | Pengaturan sensitivitas tersedia dalam firmware. |
| Wi-Fi | Implementasi koneksi dan reconnect tersedia dalam firmware. |
| MQTT | Implementasi publish dan subscribe tersedia dalam firmware. |
| MQTTX | Digunakan sebagai klien untuk pemantauan dan konfigurasi. |
| Remote Monitoring | Mekanisme pengiriman data melalui MQTT tersedia. |
| Remote Configuration | Mekanisme penerimaan perintah sensitivitas dan buzzer tersedia. |

Status implementasi dalam tabel menunjukkan ketersediaan fitur pada firmware. Validasi setiap fitur tetap mengacu pada hasil pengujian sistem.

## 11. Project Team

**Kelompok 04**

- Muhammad Jodika - 2409076001
- Ahmad Fikri Tri Utomo - 2409076030
- Bima Angga Pratama - 2409076043

**Note:** Nilai yang dihasilkan sistem merupakan indikator relatif berdasarkan pengolahan sinyal analog microphone, bukan pengukuran langsung dalam satuan dB SPL. Pengukuran dB SPL memerlukan kalibrasi dan validasi menggunakan alat ukur referensi.

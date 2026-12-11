# Noise Monitoring and Awareness Alert System

Sistem monitoring tingkat kebisingan lingkungan berbasis ESP32-S3 yang memberikan informasi dan peringatan kepada pengguna melalui indikator visual dan audio.

## 1. Project Overview

Noise Monitoring and Awareness Alert System merupakan proyek Embedded System yang dirancang untuk memantau tingkat suara lingkungan secara berkala.

Sistem mengolah sinyal dari microphone untuk mengidentifikasi kondisi kebisingan dan memberikan umpan balik melalui OLED, LED, serta buzzer.

Sistem juga direncanakan menggunakan Wi-Fi dan MQTT untuk mengirimkan data pemantauan sehingga dapat diamati melalui MQTTX.

## 2. Project Objectives

- Memantau perubahan tingkat suara lingkungan.
- Mengklasifikasikan kondisi menjadi NORMAL, WARNING, dan ALERT.
- Memberikan peringatan visual dan audio.
- Menyediakan pemantauan data melalui MQTT.
- Menerapkan FreeRTOS untuk pengelolaan proses sistem.

## 3. System Features

| Fitur | Deskripsi |
|---|---|
| Sound Monitoring | Membaca sinyal suara dari microphone |
| Noise Classification | Mengklasifikasikan kondisi kebisingan |
| Visual Alert | Menampilkan status melalui OLED dan LED |
| Audio Alert | Memberikan peringatan menggunakan buzzer |
| IoT Monitoring | Mengirimkan data menggunakan MQTT |
| Task Management | Mengelola proses menggunakan FreeRTOS |

## 4. Hardware Components

| Komponen | Fungsi |
|---|---|
| ESP32-S3 N16R8 | Mikrokontroler utama |
| Microphone Sound Sensor | Input suara lingkungan |
| OLED 0.96" I2C | Tampilan informasi |
| RGB LED | Indikator status |
| Active Buzzer | Peringatan audio |

## 5. System Block Diagram

*Diagram sistem akan ditambahkan setelah rancangan perangkat keras ditetapkan.*

## 6. Pin Configuration and Wiring

*Tabel sambungan akan diperbarui setelah seluruh komponen selesai diuji dan diintegrasikan.*

## 7. Software and Dependencies

- Visual Studio Code
- PlatformIO
- Arduino Framework
- FreeRTOS
- MQTT
- MQTTX

## 8. Installation and How to Run

Petunjuk instalasi, konfigurasi, dan pengunggahan firmware akan ditambahkan setelah implementasi program utama selesai.

## 9. Testing and Results

Hasil pengujian setiap komponen dan pengujian sistem terintegrasi akan didokumentasikan pada bagian ini.

## 10. Project Development Status

| Komponen/Fitur | Status |
|---|---|
| ESP32-S3 | Pengujian awal berhasil |
| Microphone | Pembacaan analog awal berhasil |
| OLED | Belum diuji |
| RGB LED | Belum diuji |
| Active Buzzer | Belum diuji |
| FreeRTOS | Belum diimplementasikan |
| MQTT | Belum diimplementasikan |
| System Integration | Belum dilaksanakan |

## 11. Project Team

- Kelompok 04
- Anggota kelompok:
- Muhammad Jodika - 2409076001
- Ahmad Fikri Tri Utomo - 2409076030
- Bima Angga Pratama - 2409076043

**Note:** Sistem menggunakan indikator tingkat suara relatif. Pengukuran dB SPL memerlukan kalibrasi dan validasi menggunakan alat ukur referensi.

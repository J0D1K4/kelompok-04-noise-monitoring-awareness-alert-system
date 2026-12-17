# Noise Monitoring and Awareness Alert System

Sistem pemantauan kebisingan lingkungan berbasis ESP32 yang dirancang untuk membaca perubahan tingkat suara, mengklasifikasikan kondisi kebisingan, serta memberikan peringatan kepada pengguna melalui indikator visual dan audio.

Proyek ini dikembangkan sebagai penerapan sistem embedded dengan memanfaatkan sensor suara, FreeRTOS, dan antarmuka pemantauan lokal. Pengembangan selanjutnya diarahkan pada integrasi Wi-Fi dan MQTT untuk mendukung pemantauan serta konfigurasi sistem dari jarak jauh.

## 1. Project Overview

Noise Monitoring and Awareness Alert System merupakan proyek Embedded System yang dirancang untuk memantau perubahan tingkat suara lingkungan secara berkala.

Sistem menggunakan microphone analog sebagai masukan. Data hasil pembacaan diproses oleh ESP32 untuk menentukan kondisi kebisingan berdasarkan tiga kategori, yaitu NORMAL, WARNING, dan ALERT.

Informasi kondisi sistem disampaikan melalui LCD 1602 I2C dan indikator LED, sedangkan buzzer digunakan sebagai peringatan audio. Pengguna juga dapat mengubah tingkat sensitivitas pemantauan melalui push button.

Pada rancangan pengembangan selanjutnya, sistem akan dilengkapi konektivitas Wi-Fi dan komunikasi MQTT agar data pemantauan dapat diakses melalui MQTTX serta konfigurasi sistem dapat dilakukan dari jarak jauh.

## 2. Project Objectives

- Memantau perubahan tingkat suara lingkungan secara berkala.
- Mengolah hasil pembacaan sensor suara menggunakan ESP32.
- Mengklasifikasikan kondisi kebisingan menjadi NORMAL, WARNING, dan ALERT.
- Memberikan informasi melalui tampilan LCD dan indikator LED.
- Memberikan peringatan audio menggunakan buzzer.
- Menyediakan pengaturan tingkat sensitivitas melalui push button.
- Menerapkan FreeRTOS untuk pengelolaan proses secara multitasking.
- Mengembangkan pemantauan dan konfigurasi jarak jauh menggunakan Wi-Fi dan MQTT.

## 3. System Features

| Fitur | Deskripsi |
|---|---|
| Sound Monitoring | Membaca sinyal suara lingkungan melalui microphone analog |
| Noise Classification | Mengklasifikasikan kondisi menjadi NORMAL, WARNING, dan ALERT |
| Sensitivity Control | Mengatur sensitivitas pemantauan melalui push button |
| Local Display | Menampilkan informasi melalui LCD 1602 I2C |
| Visual Alert | Memberikan indikasi kondisi melalui LED merah, kuning, dan hijau |
| Audio Alert | Memberikan peringatan menggunakan active buzzer |
| Task Management | Memisahkan proses sistem menggunakan FreeRTOS |
| IoT Monitoring | Mengirimkan data pemantauan melalui MQTT (direncanakan) |
| Remote Configuration | Mengubah konfigurasi sistem dari jarak jauh melalui MQTT (direncanakan) |

## 4. Hardware Components

| Komponen | Fungsi |
|---|---|
| ESP32 DevKit V1 (ESP32-WROOM-32) | Mikrokontroler utama |
| Analog Microphone Sensor | Mendeteksi perubahan suara lingkungan |
| LCD 1602 I2C | Menampilkan nilai pembacaan dan status sistem |
| Red LED | Indikator kondisi ALERT |
| Yellow LED | Indikator kondisi WARNING |
| Green LED | Indikator kondisi NORMAL |
| Active Buzzer | Memberikan peringatan audio |
| Push Button | Mengubah tingkat sensitivitas pemantauan |

## 5. System Block Diagram

Diagram blok sistem akan ditambahkan untuk menggambarkan hubungan antara sensor suara, mikrokontroler, antarmuka pengguna, indikator, dan aktuator.

## 6. Pin Configuration and Wiring

Konfigurasi pin dan hubungan antar-komponen akan didokumentasikan berdasarkan rangkaian perangkat keras yang digunakan.

## 7. Software and Dependencies

- Visual Studio Code
- PlatformIO
- Arduino Framework
- FreeRTOS
- Library hd44780 untuk LCD 1602 I2C
- MQTT dan MQTTX (untuk tahap pengembangan IoT)

## 8. Installation and How to Run

Pengembangan firmware dilakukan melalui PlatformIO menggunakan board ESP32 DevKit V1 dengan framework Arduino.

Petunjuk konfigurasi, instalasi dependensi, proses build, dan upload firmware dapat dilihat pada dokumentasi di folder `firmware/`.

## 9. Testing and Results

Pengujian awal firmware telah dilakukan dengan mengunggah program ke ESP32 dan mengamati keluaran melalui Serial Monitor.

Hasil pengujian awal menunjukkan bahwa sistem berhasil melakukan inisialisasi, menjalankan task FreeRTOS, membaca nilai sensor suara secara berkala, serta menampilkan hasil klasifikasi dan tingkat sensitivitas.

Pengujian masing-masing komponen, pengujian transisi kondisi, dan pengujian sistem secara menyeluruh akan didokumentasikan seiring perkembangan implementasi.

## 10. Project Development Status

| Komponen/Fitur | Status |
|---|---|
| ESP32 DevKit V1 | Implementasi dan pengujian awal berhasil |
| Microphone | Pembacaan analog dan pemrosesan nilai awal berjalan |
| Noise Classification | Klasifikasi NORMAL, WARNING, dan ALERT tersedia dalam firmware |
| FreeRTOS | Implementasi multitasking dengan empat task |
| LCD 1602 I2C | Implementasi pada firmware |
| LED Indicator | Logika pengendalian tersedia dalam firmware |
| Active Buzzer | Logika peringatan tersedia dalam firmware |
| Push Button | Logika pengaturan sensitivitas tersedia dalam firmware |
| Wi-Fi | Belum diimplementasikan |
| MQTT | Belum diimplementasikan |
| MQTTX | Belum diuji |
| Remote Monitoring | Belum diimplementasikan |
| Remote Configuration | Belum diimplementasikan |

Status implementasi firmware tidak selalu menunjukkan bahwa setiap komponen telah selesai diuji secara fisik.

## 11. Project Team

**Kelompok 04**

- Muhammad Jodika - 2409076001
- Ahmad Fikri Tri Utomo - 2409076030
- Bima Angga Pratama - 2409076043

**Note:** Nilai yang dihasilkan sistem merupakan indikator relatif berdasarkan pengolahan sinyal analog microphone, bukan pengukuran langsung dalam satuan dB SPL. Pengukuran dB SPL memerlukan kalibrasi dan validasi menggunakan alat ukur referensi.

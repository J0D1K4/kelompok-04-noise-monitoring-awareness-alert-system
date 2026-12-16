# Firmware

Folder ini berisi source code dan konfigurasi firmware untuk **ESP32 DevKit V1 (ESP32-WROOM-32)**.

Pengembangan menggunakan PlatformIO dengan framework Arduino.


## Implementasi Awal Firmware

Pada tahap ini, pengembangan firmware dilakukan menggunakan ESP32 DevKit V1 dengan PlatformIO dan Arduino Framework. Program mulai dikembangkan dengan menerapkan FreeRTOS untuk membagi proses sistem ke dalam beberapa task.

Pengujian awal dilakukan dengan mengunggah firmware ke ESP32 dan mengamati keluaran melalui Serial Monitor. Hasil pengujian menunjukkan bahwa sistem berhasil melakukan proses inisialisasi, menjalankan task, dan memasuki kondisi siap beroperasi (*System Ready*).

Firmware juga telah menghasilkan pembacaan nilai tingkat kebisingan secara berkala. Nilai tersebut kemudian digunakan untuk menentukan kondisi lingkungan berdasarkan klasifikasi NORMAL, WARNING, dan ALERT. Informasi tingkat sensitivitas pemantauan juga ditampilkan melalui Serial Monitor.

Hasil ini menunjukkan bahwa implementasi awal pembacaan sensor, pemrosesan data, dan klasifikasi kondisi telah berjalan. Pengujian terhadap seluruh komponen fisik serta integrasi fitur komunikasi IoT masih perlu dilanjutkan.
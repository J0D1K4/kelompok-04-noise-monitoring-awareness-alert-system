# Dokumentasi Pengujian IoT

Folder ini berisi dokumentasi hasil pengujian fitur Internet of Things (IoT) pada *Noise Monitoring and Awareness Alert System* menggunakan komunikasi Wi-Fi dan protokol MQTT.

Dokumentasi difokuskan pada dua skenario pengujian:

1. **Pengujian Skenario Jaringan Normal**

   Dokumentasi hasil pengujian ketika ESP32 berhasil terhubung ke jaringan Wi-Fi dan MQTT Broker. Pengujian mencakup pengiriman data pemantauan suara ke MQTT Broker serta penerimaan perintah kendali dari MQTTX.

2. **Pengujian Skenario Kehilangan Jaringan**

   Dokumentasi hasil pengujian ketika koneksi Wi-Fi atau komunikasi jaringan terputus. Pengujian dilakukan untuk mengamati respons sistem terhadap kehilangan koneksi, proses koneksi ulang (*reconnection*), serta keberlanjutan fungsi lokal perangkat.

Folder ini juga memuat tangkapan layar MQTTX dan Serial Monitor sebagai bukti proses komunikasi dan hasil pengujian sistem.

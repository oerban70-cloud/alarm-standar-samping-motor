# Alarm Standar Samping Motor — ESP32 + Reed Switch + Buzzer

Standar samping lupa dinaikkan, motormu bisa oleng saat belok. Alat kecil
ini mengingatkanmu sebelum motor jalan: begitu mesin menyala tapi standar
masih turun, buzzer berbunyi dan LED merah menyala.

Alarm berbunyi HANYA bila dua kondisi terpenuhi sekaligus — standar turun
DAN mesin hidup. Saat motor parkir (mesin mati) alarm diam, dan saat standar
sudah naik alarm juga diam. Tidak ada bunyi palsu.

Video penjelasan (60 detik):
https://www.youtube.com/shorts/ss7xih-fJS0

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| Reed switch | Di rangka, dekat posisi standar saat turun |
| Magnet kecil | Ditempel di standar samping |
| Buzzer aktif 5V | Bunyi saat alarm (HIGH = bunyi) |
| LED merah + resistor 220 Ω | Menyala ikut buzzer |
| Pembagi tegangan 100k / 27k | Sense tegangan sistem 12V ke ADC |
| Step-down 12V ke 5V (buck) | Catu ESP32 dari aki motor |

## Wiring

| Dari | Ke |
|---|---|
| Reed switch SIG | ESP32 GPIO33 (INPUT_PULLUP, aktif LOW = standar turun) |
| Reed switch sisi lain | GND |
| Jalur 12V kunci kontak | Pembagi 100k/27k -> ESP32 GPIO34 (ADC) |
| Aki 12V | Step-down 12V ke 5V -> ESP32 VIN 5V |
| Buzzer aktif + | ESP32 GPIO25 |
| Buzzer aktif - | GND |
| LED merah anoda | ESP32 GPIO26 (seri 220 Ω ke GND) |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. Magnet di standar samping mendekati reed switch di rangka saat standar
   turun, kontak reed switch tertutup (GPIO33 LOW).
2. ESP32 membaca tegangan sistem lewat pembagi 100k/27k di GPIO34
   (ADC 12-bit). Kunci ON tapi mesin mati: aki sekitar 12,6 V.
   Mesin hidup: alternator menaikkan sistem ke 13,8-14,4 V.
3. Ambang 13,2 V membedakan keduanya: di atas ambang = mesin hidup.
4. Standar turun DAN mesin hidup bertahan 500 ms (toleransi guncangan)
   -> buzzer bip 200 ms / jeda 200 ms + LED merah menyala.
5. Standar dinaikkan atau mesin dimatikan -> alarm berhenti langsung.
6. Status (posisi standar, tegangan, mesin, alarm) dikirim ke Serial
   Monitor tiap 1 detik untuk debug.

## PERINGATAN KESELAMATAN

12V JANGAN PERNAH langsung ke pin ESP32. Sinyal mesin SELALU lewat
pembagi tegangan 100k/27k: pin ADC menerima maks sekitar 3,06 V saat
sistem 14,4 V — masih di bawah 3,3 V, aman. Pembagi 100k/33k JANGAN
dipakai (pin ADC bisa kena sekitar 3,57 V).

## Konfigurasi (di awal sketch)

- `PIN_REED_SWITCH` (33) — reed switch, INPUT_PULLUP.
- `PIN_SENSE_MESIN` (34) — ADC tegangan sistem via pembagi.
- `PIN_BUZZER` (25) — buzzer aktif, HIGH = bunyi.
- `PIN_LED_MERAH` (26) — LED merah + resistor 220 ohm ke GND.
- `PEMBAGI_R1_OHM` (100000) / `PEMBAGI_R2_OHM` (27000) — pembagi tegangan.
- `AMBANG_MESIN_HIDUP_VOLT` (13,2) — di atas ambang = mesin hidup.
- `INTERVAL_BACA_MS` (100) — baca sensor tiap 100 ms.
- `TOLERANSI_ALARM_MS` (500) — kondisi harus bertahan 500 ms sebelum alarm.
- `DURASI_BIP_MS` (200) / `DURASI_JEDA_BIP_MS` (200) — pola bip putus-putus.

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 AlarmStandarSampingMotor
```

Terverifikasi 10 Des 2026: sketch 300.633 byte (22% flash),
RAM 23.320 byte (7%), ESP32 core 4.0.0. Tanpa library eksternal.

## Lisensi

MIT — lihat [LICENSE](LICENSE).

// AlarmStandarSampingMotor.ino
// Alarm pengingat standar samping motor — ESP32 + reed switch + buzzer.
// Masalah: standar samping lupa dinaikkan, motor bisa oleng saat belok.
// Alat ini berbunyi HANYA bila dua kondisi terpenuhi sekaligus:
//   1. standar samping MASIH TURUN, dan
//   2. mesin SUDAH HIDUP.
// Jadi saat motor parkir (mesin mati) alarm diam, dan saat standar sudah
// naik alarm juga diam — tidak ada bunyi palsu.
//
// Cara pasang:
//   - Magnet kecil ditempel di standar samping, reed switch di rangka
//     dekat posisi standar saat turun. Standar turun -> magnet dekat
//     reed switch -> kontak reed switch TERTUTUP.
//   - Sinyal mesin diambil dari jalur 12V yang ikut kunci kontak /
//     sistem pengisian, LEWAT PEMBAGI TEGANGAN (bukan langsung ke GPIO!):
//     saat mesin hidup, alternator menaikkan tegangan sistem ke
//     sekitar 13,8-14,4 V; saat kunci ON tapi mesin mati, aki sekitar
//     12,6 V. Ambang 13,2 V membedakan keduanya.
//
// PERINGATAN KESELAMATAN: 12V JANGAN PERNAH langsung ke pin ESP32.
// Selalu lewat pembagi tegangan 100k/27k di bawah: pin ADC menerima
// maks ~3,06 V saat sistem 14,4 V — masih di bawah 3,3 V, aman.
// Pembagi 100k/33k JANGAN dipakai: pin ADC bisa kena ~3,57 V.

// ---------------- Konfigurasi pin ----------------
const uint8_t PIN_REED_SWITCH = 33;   // reed switch -> GND (INPUT_PULLUP)
const uint8_t PIN_SENSE_MESIN  = 34;  // ADC: tegangan sistem via pembagi
const uint8_t PIN_BUZZER       = 25;  // buzzer aktif, HIGH = bunyi
const uint8_t PIN_LED_MERAH    = 26;  // LED merah + resistor 220 ohm ke GND

// ---------------- Pembagi tegangan sense mesin ----------------
// R1 = 100k (ke jalur 12V), R2 = 27k (ke GND).
// Vpin = Vsistem * R2 / (R1 + R2) = Vsistem * 27 / 127 = Vsistem * 0,2126.
//   Vsistem 12,6 V -> Vpin 2,68 V (kunci ON, mesin mati)
//   Vsistem 13,2 V -> Vpin 2,81 V (AMBANG mesin hidup)
//   Vsistem 14,4 V -> Vpin 3,06 V (mesin hidup, pengisian jalan)
// Semua di bawah 3,3 V — aman untuk pin ADC ESP32.
const float PEMBAGI_R1_OHM = 100000.0f;  // resistor atas 100k
const float PEMBAGI_R2_OHM = 27000.0f;   // resistor bawah 27k
const float TEGANGAN_REF_ADC = 3.3f;     // referensi ADC ESP32
const int   RESOLUSI_ADC = 4095;         // ADC 12-bit

// Ambang tegangan sistem yang berarti "mesin hidup" (pengisian jalan).
const float AMBANG_MESIN_HIDUP_VOLT = 13.2f;

// ---------------- Pewaktu ----------------
// Baca sensor tiap 100 ms; kondisi alarm harus bertahan selama
// toleransi ini sebelum buzzer bunyi (menahan guncangan sesaat).
const unsigned long INTERVAL_BACA_MS = 100;
const unsigned long TOLERANSI_ALARM_MS = 500;
// Pola bunyi: bip 200 ms, jeda 200 ms (tidak meraung terus-menerus).
const unsigned long DURASI_BIP_MS = 200;
const unsigned long DURASI_JEDA_BIP_MS = 200;

// ---------------- State ----------------
unsigned long waktuBacaTerakhir = 0;
unsigned long waktuKondisiMulai = 0;
bool kondisiAlarmAktif = false;
bool buzzerMenyala = false;
unsigned long waktuBipTerakhir = 0;

// ---------------- Fungsi baca sensor ----------------

// Reed switch tertutup (LOW) saat magnet di standar dekat = standar TURUN.
bool standarMasihTurun() {
  return digitalRead(PIN_REED_SWITCH) == LOW;
}

// Baca tegangan sistem 12V lewat pembagi, dalam volt.
float bacaTeganganSistemVolt() {
  int nilaiAdc = analogRead(PIN_SENSE_MESIN);
  float teganganPin = (float)nilaiAdc / RESOLUSI_ADC * TEGANGAN_REF_ADC;
  float faktorPembagi = (PEMBAGI_R1_OHM + PEMBAGI_R2_OHM) / PEMBAGI_R2_OHM;
  return teganganPin * faktorPembagi;
}

// Mesin dianggap hidup bila tegangan sistem di atas ambang pengisian.
bool mesinSudahHidup() {
  return bacaTeganganSistemVolt() >= AMBANG_MESIN_HIDUP_VOLT;
}

// Alarm hanya bila standar turun DAN mesin hidup.
bool kondisiAlarm() {
  return standarMasihTurun() && mesinSudahHidup();
}

// ---------------- Fungsi output ----------------

// Pola bip putus-putus (non-blocking, pakai millis).
void aturAlarm(bool bunyi) {
  unsigned long sekarang = millis();
  if (!bunyi) {
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_LED_MERAH, LOW);
    buzzerMenyala = false;
    return;
  }
  unsigned long durasiFase =
      buzzerMenyala ? DURASI_BIP_MS : DURASI_JEDA_BIP_MS;
  if (sekarang - waktuBipTerakhir >= durasiFase) {
    buzzerMenyala = !buzzerMenyala;
    waktuBipTerakhir = sekarang;
    digitalWrite(PIN_BUZZER, buzzerMenyala ? HIGH : LOW);
    digitalWrite(PIN_LED_MERAH, buzzerMenyala ? HIGH : LOW);
  }
}

// Tulis status ke Serial Monitor untuk debug (tiap 1 detik).
void cetakStatus(float teganganSistem) {
  static unsigned long waktuCetakTerakhir = 0;
  unsigned long sekarang = millis();
  if (sekarang - waktuCetakTerakhir < 1000) return;
  waktuCetakTerakhir = sekarang;
  Serial.print("Standar: ");
  Serial.print(standarMasihTurun() ? "TURUN " : "naik  ");
  Serial.print("| Tegangan: ");
  Serial.print(teganganSistem, 1);
  Serial.print(" V | Mesin: ");
  Serial.print(mesinSudahHidup() ? "HIDUP " : "mati  ");
  Serial.print("| Alarm: ");
  Serial.println(kondisiAlarmAktif ? "BUNYI" : "diam");
}

// ---------------- Setup & loop ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_REED_SWITCH, INPUT_PULLUP);
  pinMode(PIN_SENSE_MESIN, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_MERAH, LOW);
  analogReadResolution(12);
  Serial.println("Alarm standar samping motor siap.");
}

void loop() {
  unsigned long sekarang = millis();
  if (sekarang - waktuBacaTerakhir < INTERVAL_BACA_MS) return;
  waktuBacaTerakhir = sekarang;

  float teganganSistem = bacaTeganganSistemVolt();
  bool kondisi = standarMasihTurun() &&
                 (teganganSistem >= AMBANG_MESIN_HIDUP_VOLT);

  // Toleransi: kondisi harus bertahan terus selama TOLERANSI_ALARM_MS
  // sebelum alarm dianggap aktif (menahan guncangan / lonjakan sesaat).
  if (kondisi) {
    if (waktuKondisiMulai == 0) waktuKondisiMulai = sekarang;
    if (sekarang - waktuKondisiMulai >= TOLERANSI_ALARM_MS) {
      kondisiAlarmAktif = true;
    }
  } else {
    waktuKondisiMulai = 0;
    kondisiAlarmAktif = false;
  }

  aturAlarm(kondisiAlarmAktif);
  cetakStatus(teganganSistem);
}

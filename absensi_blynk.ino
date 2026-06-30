#define BLYNK_TEMPLATE_ID "TMPL6DavHgMFC"
#define BLYNK_TEMPLATE_NAME "AbsensiMahasiswa"
#define BLYNK_AUTH_TOKEN "mTd65RVoxsl0vsJ4ob6fKMITlFwJ_REs"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// ---- Pin Definition ----
#define SS_PIN    5
#define RST_PIN   27
#define SERVO_PIN 13
#define LED_HIJAU 26
#define LED_MERAH 25
#define BUZZER    33

// ---- Objek ----
MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servoPintu;

// ---- WiFi ----
char ssid[] = "Wokwi-GUEST";
char pass[] = "";

// ---- Waktu Simulasi (diubah dari Blynk) ----
int jamSim   = 7;
int menitSim = 0;
int batasJam   = 8;
int batasMenit = 0;

// ---- Database RFID (UID → Nama) ----
struct Mahasiswa {
  String uid;
  String nama;
  String nim;
};

Mahasiswa database[] = {
  {"01 02 03 04", "Alya",  "23552011340"},
  {"11 22 33 44", "Budi",  "23552011341"},
  {"AA BB CC DD", "Citra", "23552011342"}
};
int jumlahMhs = 3;

// ---- Blynk: Terima Jam Simulasi ----
BLYNK_WRITE(V5) { jamSim = param.asInt(); }
BLYNK_WRITE(V6) { menitSim = param.asInt(); }

// ---- Blynk: Terima Batas Toleransi ----
BLYNK_WRITE(V7) { batasJam = param.asInt(); }
BLYNK_WRITE(V8) { batasMenit = param.asInt(); }

// ---- Blynk: Tombol Override Buka Pintu Manual ----
BLYNK_WRITE(V9) {
  if (param.asInt() == 1) {
    servoPintu.write(90);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Override Manual");
    lcd.setCursor(0, 1);
    lcd.print("Pintu Terbuka");
  } else {
    servoPintu.write(0);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Tap Kartu RFID");
  }
}

// ---- Fungsi: Dapatkan UID dari kartu ----
String getUID() {
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
    if (i < rfid.uid.size - 1) uid += " ";
  }
  uid.toUpperCase();
  return uid;
}

// ---- Fungsi: Cek status waktu ----
String cekWaktu() {
  int totalSim   = jamSim * 60 + menitSim;
  int totalBatas = batasJam * 60 + batasMenit;
  return (totalSim <= totalBatas) ? "Tepat Waktu" : "Terlambat";
}

// ---- Fungsi: Format waktu jadi string ----
String formatWaktu() {
  String j = (jamSim < 10)   ? "0" + String(jamSim)   : String(jamSim);
  String m = (menitSim < 10) ? "0" + String(menitSim) : String(menitSim);
  return j + ":" + m;
}

// ---- Fungsi: Akses Diterima ----
void aksesOke(String nama, String nim) {
  String status = cekWaktu();
  String waktu  = formatWaktu();

  // LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Hai, " + nama.substring(0, 10) + "!");
  lcd.setCursor(0, 1);
  lcd.print(status + " " + waktu);

  // LED & Buzzer
  digitalWrite(LED_HIJAU, HIGH);
  digitalWrite(LED_MERAH, LOW);
  tone(BUZZER, 1000, 200);

  // Servo buka
  servoPintu.write(90);

  // Kirim ke Blynk
  Blynk.virtualWrite(V1, nama);
  Blynk.virtualWrite(V2, status);
  Blynk.virtualWrite(V3, waktu);
  Blynk.virtualWrite(V10, nama + " | " + waktu + " | " + status + "\n");

  delay(3000);

  // Reset
  servoPintu.write(0);
  digitalWrite(LED_HIJAU, LOW);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tap Kartu RFID");
}

// ---- Fungsi: Akses Ditolak ----
void aksesDitolak() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Akses Ditolak!");
  lcd.setCursor(0, 1);
  lcd.print("Kartu Tidak Sah");

  digitalWrite(LED_MERAH, HIGH);
  digitalWrite(LED_HIJAU, LOW);
  tone(BUZZER, 300, 500);

  delay(2000);

  digitalWrite(LED_MERAH, LOW);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tap Kartu RFID");
}

// ---- Setup ----
void setup() {
  Serial.begin(115200);
  SPI.begin();
  rfid.PCD_Init();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Sistem Absensi");
  lcd.setCursor(0, 1);
  lcd.print("Menghubungkan...");

  pinMode(LED_HIJAU, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  servoPintu.attach(SERVO_PIN);
  servoPintu.write(0);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tap Kartu RFID");
}

// ---- Loop ----
void loop() {
  Blynk.run();

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  String uid = getUID();
  Serial.println("UID: " + uid);

  bool ditemukan = false;
  for (int i = 0; i < jumlahMhs; i++) {
    if (database[i].uid == uid) {
      aksesOke(database[i].nama, database[i].nim);
      ditemukan = true;
      break;
    }
  }

  if (!ditemukan) aksesDitolak();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

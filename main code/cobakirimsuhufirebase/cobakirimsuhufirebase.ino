#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <time.h>
#include "DHT.h"


// --- Pengaturan WiFi & Firebase ---
#define WIFI_SSID "Ayam Kate"
#define WIFI_PASSWORD "supangat10"
#define API_KEY "AIzaSyAsrJP-AYYfuiVJ1XRxuPhQ72Cb31of-mM"
#define DATABASE_URL "projectiot1-65c40-default-rtdb.asia-southeast1.firebasedatabase.app"

// --- Pengaturan DHT11 & Deep Sleep ---
#define DHTPIN 25
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
#define uS_TO_S_FACTOR 1000000ULL 
#define TIME_TO_SLEEP  180 // Tidur 3 Menit

// Objek Firebase
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {
  Serial.begin(115200);
  dht.begin();
  delay(2000); // Tunggu sensor stabil

  // 1. Baca Sensor
  float suhu = dht.readTemperature();
  float kelembapan = dht.readHumidity();
  Serial.printf("Suhu: %.2f, Kelembapan: %.2f\n", suhu, kelembapan);

  // 2. Konek WiFi
  Serial.print("Konek WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nWiFi Konek!");
  // Sinkronisasi waktu dari internet (NTP)
configTime(7 * 3600, 0, "pool.ntp.org");

Serial.print("Mengambil waktu");

struct tm timeinfo;

while (!getLocalTime(&timeinfo)) {
    Serial.print(".");
    delay(500);
}

Serial.println("\nWaktu berhasil diperoleh");
char waktu[30];

strftime(
    waktu,
    sizeof(waktu),
    "%d-%m-%Y %H:%M:%S",
    &timeinfo
);

Serial.print("Waktu sekarang : ");
Serial.println(waktu);

  // 3. Konek Firebase
config.api_key = API_KEY;
config.database_url = DATABASE_URL;

if (Firebase.signUp(&config, &auth, "", "")) {
  Serial.println("Signup berhasil");
} else {
  Serial.print("Signup gagal: ");
  Serial.println(config.signer.signupError.message.c_str());
}

Firebase.begin(&config, &auth);
while (auth.token.uid == "") {
    Serial.print(".");
    delay(200);
}
Serial.println("\nToken siap");
Firebase.reconnectWiFi(true);

while (!Firebase.ready()) {
  delay(100);
}

Serial.println("Firebase Ready");

  // 4. Kirim Data ke Firebase
// ===============================
// Kirim semua data sekaligus
// ===============================

FirebaseJson json;

json.set("suhu", suhu);
json.set("kelembapan", kelembapan);
json.set("timestamp", waktu);

if (Firebase.RTDB.setJSON(&fbdo, "/sensor", &json))
{
    Serial.println("Semua data berhasil dikirim");
}
else
{
    Serial.println("Gagal mengirim data");
    Serial.println(fbdo.errorReason());
}

  // 5. Matikan WiFi & Tidur (Deep Sleep)
  Serial.println("Masuk mode tidur 3 menit...");
  WiFi.disconnect(true); // Matikan WiFi agar baterai hemat
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  esp_deep_sleep_start();
}

void loop() {}
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int trigPin = 9;
const int echoPin = 10;
const int buzzerPin = 11;

// Kecepatan suara dalam cm/us
const float KECEPATAN_SUARA = 0.0343;

int TINGGI_KUSEN = 0;
int tebalBuku = 3;

bool sudahBunyi = false;

// ===== Moving Average =====
const int jumlahData = 5;
int antreanJarak[jumlahData];
int indexAntrean = 0;
int totalJarak = 0;

void setup() {
  Serial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);

  // Isi array awal dengan nol
  for (int i = 0; i < jumlahData; i++) {
    antreanJarak[i] = 0;
  }

  // Inisialisasi OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED gagal load");
    for (;;);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);

  // ===== Kalibrasi Tinggi Kusen =====
  delay(1000);

  long sumDistance = 0;

  for (int i = 0; i < 5; i++) {

    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);

    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);

    digitalWrite(trigPin, LOW);

    long duration = pulseIn(echoPin, HIGH, 30000);

    if (duration > 0) {
      sumDistance += (duration * KECEPATAN_SUARA / 2);
    }

    delay(100);
  }

  TINGGI_KUSEN = sumDistance / 5;
}

void loop() {

  // ===== Baca Sensor =====
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  // Jika sensor gagal membaca pantulan
  if (duration == 0) {

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Sensor Error");
    display.display();

    return;
  }

  int distance = duration * KECEPATAN_SUARA / 2;

  // ===== Moving Average =====

  totalJarak = totalJarak - antreanJarak[indexAntrean];

  antreanJarak[indexAntrean] = distance;

  totalJarak = totalJarak + antreanJarak[indexAntrean];

  indexAntrean++;

  if (indexAntrean >= jumlahData) {
    indexAntrean = 0;
  }

  int jarakRataRata = totalJarak / jumlahData;

  // ===== Hitung Tinggi Badan =====

  int tinggiBadan =
      TINGGI_KUSEN - jarakRataRata - tebalBuku;

  display.clearDisplay();

  if (tinggiBadan > 50) {

    display.setCursor(0, 0);
    display.print("Tinggi: ");
    display.print(tinggiBadan);
    display.println(" cm");

    if (tinggiBadan >= 165) {

      display.setCursor(0, 20);
      display.println("Status: LOLOS!");

    } else {

      display.setCursor(0, 20);
      display.println("Status: GA LOLOS");
    }

    display.display();

    // Buzzer hanya bunyi sekali
    if (sudahBunyi == false) {

      tone(buzzerPin, 1000);
      delay(150);
      noTone(buzzerPin);

      sudahBunyi = true;

      // Kasih waktu pengguna baca hasil scan
      delay(5000);
    }

  } else {

    display.setCursor(0, 0);
    display.println("Menunggu orang...");
    display.display();

    sudahBunyi = false;
  }

  delay(100);
}

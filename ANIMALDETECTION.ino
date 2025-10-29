#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <SoftwareSerial.h>

// ===== Pin Configuration =====
#define TRIG_PIN 9
#define ECHO_PIN 10
#define ONE_WIRE_BUS 7   // DS18B20 data pin
#define GSM_TX 2         // Arduino TX -> GSM RX
#define GSM_RX 3         // Arduino RX <- GSM TX

// ===== LCD Setup =====
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Adjust address if needed (0x27 or 0x3F)

// ===== DS18B20 Setup =====
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// ===== GSM Setup =====
SoftwareSerial gsm(GSM_TX, GSM_RX);

// ===== Variables =====
float temperatureC;
long duration;
int distance;

const int DISTANCE_THRESHOLD = 100; // cm, object within 1 meter
const float TEMP_THRESHOLD = 45.0;  // Celsius, fire risk

// ===== Function to Send SMS =====
void sendSMS(String message) {
  gsm.println("AT+CMGF=1");  // Set SMS mode to text
  delay(1000);
  gsm.println("AT+CMGS=\"+91XXXXXXXXXX\""); // Enter your phone number here
  delay(1000);
  gsm.print(message);
  delay(1000);
  gsm.write(26); // CTRL+Z to send
  delay(5000);
}

void setup() {
  Serial.begin(9600);
  gsm.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  sensors.begin();

  lcd.setCursor(0, 0);
  lcd.print("Forest Warning");
  lcd.setCursor(0, 1);
  lcd.print("System Init...");
  delay(2000);
  lcd.clear();

  // Optional: GSM init check
  gsm.println("AT");
  delay(1000);
  gsm.println("AT+CSQ");
  delay(1000);
  gsm.println("AT+CMGF=1");
  delay(1000);
}

void loop() {
  // ===== Read Ultrasonic Sensor =====
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH);
  distance = duration * 0.034 / 2;

  // ===== Read Temperature =====
  sensors.requestTemperatures();
  temperatureC = sensors.getTempCByIndex(0);

  // ===== Display on LCD =====
  lcd.setCursor(0, 0);
  lcd.print("Temp:");
  lcd.print(temperatureC);
  lcd.print("C  ");
  lcd.setCursor(0, 1);
  lcd.print("Dist:");
  lcd.print(distance);
  lcd.print("cm   ");

  // ===== Warning Logic =====
  if (distance < DISTANCE_THRESHOLD && distance > 0) {
    Serial.println("⚠️ Animal detected!");
    lcd.clear();
    lcd.print("Animal Detected!");
    sendSMS("ALERT: Animal detected nearby in forest area!");
    delay(10000);
  }

  if (temperatureC >= TEMP_THRESHOLD) {
    Serial.println("🔥 High temperature detected!");
    lcd.clear();
    lcd.print("Fire Warning!");
    sendSMS("ALERT: High temperature detected! Possible fire risk!");
    delay(10000);
  }

  delay(2000);
}

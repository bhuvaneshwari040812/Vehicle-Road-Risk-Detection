
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <TinyGPSPlus.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

Adafruit_MPU6050 mpu;
TinyGPSPlus gps;
LiquidCrystal_I2C lcd(0x27, 16, 2);

#define GPS_RX 16
#define GPS_TX 17
#define BUZZER 25
#define LED 26

float vibration = 0;
float filteredVibration = 0;
float threshold = 3.0;

unsigned long lastAlertTime = 0;
unsigned long alertCooldown = 3000;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  pinMode(BUZZER, OUTPUT);
  pinMode(LED, OUTPUT);

  digitalWrite(BUZZER, LOW);
  digitalWrite(LED, LOW);

  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Vehicle Safety");
  lcd.setCursor(0, 1);
  lcd.print("System Starting");

  if (!mpu.begin()) {
    lcd.clear();
    lcd.print("MPU6050 Error");
    while (1);
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  delay(2000);
  lcd.clear();
}

void loop() {
  while (Serial2.available()) {
    gps.encode(Serial2.read());
  }

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float totalAcceleration = sqrt(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );

  vibration = fabs(totalAcceleration - 9.81);

  filteredVibration = (0.7 * filteredVibration) + (0.3 * vibration);

  Serial.print("Vibration: ");
  Serial.println(filteredVibration);

  if (filteredVibration > threshold &&
      millis() - lastAlertTime > alertCooldown) {

    lastAlertTime = millis();

    digitalWrite(BUZZER, HIGH);
    digitalWrite(LED, HIGH);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ROAD HAZARD!");

    Serial.println("High Risk Road Detected");

    if (gps.location.isValid()) {
      Serial.print("Latitude: ");
      Serial.println(gps.location.lat(), 6);

      Serial.print("Longitude: ");
      Serial.println(gps.location.lng(), 6);

      lcd.setCursor(0, 1);
      lcd.print(gps.location.lat(), 2);
      lcd.print(",");
      lcd.print(gps.location.lng(), 2);
    } else {
      lcd.setCursor(0, 1);
      lcd.print("GPS Searching");
    }

    delay(700);

    digitalWrite(BUZZER, LOW);
    digitalWrite(LED, LOW);

  } else {
    lcd.setCursor(0, 0);
    lcd.print("Road: NORMAL   ");

    lcd.setCursor(0, 1);

    if (gps.location.isValid()) {
      lcd.print(gps.location.lat(), 2);
      lcd.print(",");
      lcd.print(gps.location.lng(), 2);
    } else {
      lcd.print("GPS Searching  ");
    }
  }

  delay(100);
}


// int soilPin = 34;
// int tdsPin  = 35;
// // #include "DHT.h"

// #define DHTPIN 32      // your pin
// #define DHTTYPE DHT11  // or DHT22

// // DHT dht(DHTPIN, DHTTYPE);
// int relayPin = 25;

// int dryThreshold = 3000;
// int wetThreshold = 1500;

// bool pumpState = false;

// // smoothing variables
// float tdsFiltered = 0;
// float tempFiltered = 0;

// void setup() {
//   Serial.begin(9600);
//   pinMode(relayPin, OUTPUT);
//   digitalWrite(relayPin, LOW);
// }

// // -------- TDS FUNCTION --------
// float readTDS() {
//   float sum = 0;

//   for (int i = 0; i < 30; i++) {
//     sum += analogRead(tdsPin);
//     delay(10);
//   }

//   float avgADC = sum / 10.0;
//   float voltage = avgADC * (3.3 / 4095.0);

//   float tds = (133.42 * voltage * voltage * voltage
//               - 255.86 * voltage * voltage
//               + 857.39 * voltage) * 0.5;

//   return tds;
// }

// // -------- TEMPERATURE FUNCTION --------
// // float readTemperature() {
// //   float sum = 0;

// //   for (int i = 0; i < 10; i++) {
// //     sum += analogRead(tempPin);
// //     delay(10);
// //   }

// //   float avgADC = sum / 10.0;
// //   float voltage = avgADC * (3.3 / 4095.0);

// //   // LM35: 10mV per °C → 0.01V per °C
// //   float temperature = voltage * 100.0;

// //   return temperature;
// // }

// void loop() {

//   // -------- SOIL SENSOR --------
//   // int soilValue = analogRead(soilPin);

//   // Serial.print("Soil: ");
//   // Serial.print(soilValue);

//   // // -------- PUMP CONTROL --------
//   // if (soilValue > dryThreshold && pumpState == false) {
//   //   digitalWrite(relayPin, HIGH);
//   //   pumpState = true;
//   //   Serial.print(" | Pump: ON");

//   //   delay(5000);
//   // }

//   // if (soilValue < wetThreshold && pumpState == true) {
//   //   digitalWrite(relayPin, LOW);
//   //   pumpState = false;
//   //   Serial.print(" | Pump: OFF");
//   // }

//   // -------- TDS --------
//   float newTDS = readTDS();
//   float alpha = 0.1;
//   tdsFiltered = alpha * newTDS + (1 - alpha) * tdsFiltered;

//   // -------- TEMPERATURE --------
//   // float newTemp = readTemperature();
//   // tempFiltered = alpha * newTemp + (1 - alpha) * tempFiltered;

//   // -------- PRINT ALL --------
//   Serial.print(" | TDS: ");
//   Serial.print(tdsFiltered);
//   Serial.print(" ppm");

//   Serial.print(" | Temp: ");
//   Serial.print(tempFiltered);
//   Serial.println(" °C");

//   Serial.println("----------------------");

//   delay(1000);
// }

// temperature
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// try 0x27 first, if not working use 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);

#define DHTPIN 32      // your pin
#define DHTTYPE DHT11  // or DHT22
#define TRIG_PIN 5
#define ECHO_PIN 18

DHT dht(DHTPIN, DHTTYPE);

int waterLevel=0;

int soilPin = 34;
int dryThreshold = 3500;
int wetThreshold = 2500;

int ldrPin = 33;
int relayPin_ldr = 27;

int ldrValue = 0;

// Scaled thresholds
int onThreshold =600;   // 600 × 4
int offThreshold = 400;  // 400 × 4


int tdsPin = 35;
int relayPin = 25;
int relayPump = 26;

float distanceFiltered = 0;
float alphaDist = 0.2;
bool firstRunDist = true;


// -------- SETTINGS --------
float targetTDS = 600;
float lowerLimit = 580;
float upperLimit = 620;

float alpha = 0.1;  // smoothing factor

// dosing control
unsigned long doseTime = 2000;   // pump ON time (ms)
unsigned long mixDelay = 10000;  // wait after dosing

bool pumpState = false;
float tdsFiltered = 0;
bool firstRun = true;
float tempFiltered = 25.0;
float alpha_temp = 0.1;
unsigned long lastActionTime = 0;



int screen = 0;
unsigned long lastScreenChange = 0;


// -------- TDS FUNCTION --------
float readTDS() {
  float sum = 0;

  for (int i = 0; i < 30; i++) {
    sum += analogRead(tdsPin);
    delay(20);
  }

  float avgADC = sum / 30.0;
  float voltage = avgADC * (3.3 / 4095.0);

  // temperature compensation (assume 25°C)
  float temperature = 25.0;
  float compensationCoefficient = 1.0 + 0.02 * (temperature - 25.0);
  float compensatedVoltage = voltage / compensationCoefficient;

  float tds = (133.42 * compensatedVoltage * compensatedVoltage * compensatedVoltage
               - 255.86 * compensatedVoltage * compensatedVoltage
               + 857.39 * compensatedVoltage)
              * 0.5;

  return tds;
}

//  -------- TEMPERATURE FUNCTION --------
float readTemperature() {
  float temp = dht.readTemperature();

  if (isnan(temp)) {
    Serial.println("DHT read failed!");
    return temp;  // keep previous value
  }

  return temp;
}

// float readDistanceRaw() {
//   float sum = 0;

//   for (int i = 0; i < 5; i++) {
//     digitalWrite(TRIG_PIN, LOW);
//     delayMicroseconds(2);

//     digitalWrite(TRIG_PIN, HIGH);
//     delayMicroseconds(10);
//     digitalWrite(TRIG_PIN, LOW);

//     long duration = pulseIn(ECHO_PIN, HIGH, 30000);  // timeout

//     float distance = duration * 0.034 / 2;  // cm

//     sum += distance;
//     delay(20);
//   }

//   return sum / 5.0;
// }

// float getStableDistance() {
//   float newDist = readDistanceRaw();

//   if (firstRunDist) {
//     distanceFiltered = newDist;
//     firstRunDist = false;
//   } else {
//     distanceFiltered = alphaDist * newDist + (1 - alphaDist) * distanceFiltered;
//   }

//   return distanceFiltered;
// }

// -------- SETUP --------
void setup() {
  Serial.begin(9600);

  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);
  pinMode(relayPin_ldr, OUTPUT);
    digitalWrite(relayPin_ldr, LOW);

  pinMode(relayPump, OUTPUT);
  digitalWrite(relayPump, LOW);
  // analogReadResolution(12);
  // analogSetAttenuation(ADC_11db);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Hydroponics");

  lcd.setCursor(0, 1);
  lcd.print("System Ready");
}

// -------- LOOP --------
void loop() {
  //tds
  float newTDS = readTDS();

  // smoothing
  if (firstRun) {
    tdsFiltered = newTDS;
    firstRun = false;
  } else {
    tdsFiltered = alpha * newTDS + (1 - alpha) * tdsFiltered;
  }

  // -------- PRINT --------
  Serial.print("TDS: ");
  Serial.print(tdsFiltered);
  Serial.println(" ppm");

  // -------- CONTROL LOGIC --------
  unsigned long currentTime = millis();

  // wait for mixing before next action
  if (currentTime - lastActionTime > mixDelay) {

    // LOW TDS → ADD NUTRIENT
    if (tdsFiltered < lowerLimit) {

      Serial.println("Action: Adding Nutrients (Pump ON)");

      digitalWrite(relayPin, HIGH);
      delay(doseTime);
      digitalWrite(relayPin, LOW);

      lastActionTime = millis();
    }

    // HIGH TDS → (optional dilution)
    else if (tdsFiltered > upperLimit) {

      Serial.println("Warning: TDS too high!");
      // You can add water pump here later

      lastActionTime = millis();
    }

    else {
      Serial.println("TDS OK ✅");
    }
  }

  Serial.println("----------------------");

  delay(1000);

  //soil
  int soilValue = analogRead(soilPin);

  Serial.print("Soil: ");
  Serial.println(soilValue);

  // -------- PUMP CONTROL --------
  if (soilValue > dryThreshold) {
    digitalWrite(relayPump, LOW);
    // pumpState = true;
    Serial.println("main pump on due to dry soil |Pump: ON");

    delay(5000);
  }

  if (soilValue < wetThreshold) {
    digitalWrite(relayPump, HIGH);
    // pumpState = false;
    Serial.println(" main pump on due to wet soil| Pump: OFF");
  }

  // -------- TEMPERATURE --------
  float newTemp = readTemperature();
  // tempFiltered = alpha * newTemp + (1 - alpha) * tempFiltered;
  // Serial.println(newTemp);


  double t = dht.readTemperature();

  if (isnan(t)) {
    Serial.println("Failed!");
  } else {
    tempFiltered = alpha * t + (1 - alpha) * tempFiltered;

    Serial.print("Temp: ");
    Serial.println(tempFiltered);
  }
  delay(1000);


  //waterlevel ultrasonic sensor
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  float distance = duration * 0.034 / 2;
  
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
  
  delay(500);
  waterLevel= distance;
  Serial.print("Water Distance: ");
  Serial.print(waterLevel);
  Serial.println(" cm");


  //artificial lightning
  ldrValue = analogRead(ldrPin);

  Serial.print("LDR: ");
  Serial.println(ldrValue);

  if (ldrValue > onThreshold) {
    digitalWrite(relayPin_ldr, HIGH);  // Light ON
  } 
  else if (ldrValue < offThreshold) {
    digitalWrite(relayPin_ldr, LOW);   // Light OFF
  }

  delay(500);

  //lcd display 
  lcd.clear();

if (screen == 0) {
  lcd.setCursor(0, 0);
  lcd.print("Temp:");
  lcd.print(tempFiltered,1);

  lcd.setCursor(0, 1);
  lcd.print("Soil:");
  lcd.print(soilValue);
}

else if (screen == 1) {
  lcd.setCursor(0, 0);
  lcd.print("Water:");
  lcd.print(waterLevel,0);

  lcd.setCursor(0, 1);
  lcd.print("LDR:");
  lcd.print(ldrValue);
}

else if (screen == 2) {
  lcd.setCursor(0, 0);
  lcd.print("TDS:");
  lcd.print(tdsFiltered,1);

  lcd.setCursor(0, 1);
  lcd.print("System OK");
}

// screen change without blocking
if (millis() - lastScreenChange > 2000) {
  screen = (screen + 1) % 3;
  lastScreenChange = millis();
}
}
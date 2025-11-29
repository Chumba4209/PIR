#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// -------- WiFi Credentials --------
const char* ssid = "Lukrasta";
const char* password = "Cycy12345";

// -------- Flask API Endpoint --------
String serverURL = "http://192.168.100.11:5000/api/pir";

// -------- OLED Settings --------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// -------- PIR Sensor --------
#define PIR_PIN 7   // PIR output pin
int PIRState = 0;

void setup() {
  Serial.begin(115200);

  // PIR pin + LED
  pinMode(PIR_PIN, INPUT);
  pinMode(BUILTIN_LED, OUTPUT);
  digitalWrite(BUILTIN_LED, HIGH); // LED OFF initially

  // ----- Connect WiFi -----
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");

  // ----- Initialize OLED -----
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("OLED init failed!");
    while (1);
  }

  display.clearDisplay();
  display.display();
  delay(1000);
}

void loop() {

  // ----- Read PIR Sensor -----
  PIRState = digitalRead(PIR_PIN);

  // LED indicator
  if (PIRState == HIGH) {
    digitalWrite(BUILTIN_LED, LOW);   // LED ON
    Serial.println("Motion: YES");
  } else {
    digitalWrite(BUILTIN_LED, HIGH);  // LED OFF
    Serial.println("Motion: NO");
  }

  // ----- Update OLED -----
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("PIR Motion Sensor");

  display.setCursor(0, 25);
  if (PIRState == HIGH) {
    display.println("Motion: YES");
  } else {
    display.println("Motion: NO");
  }

  display.display();

  // ----- Send to MongoDB via Flask -----
  if (WiFi.status() == WL_CONNECTED) {

    HTTPClient http;
    http.begin(serverURL);
    http.addHeader("Content-Type", "application/json");

    // Create JSON: motion = 1 or 0
    String jsonData = "{\"motion\":" + String(PIRState) + "}";

    int httpResponseCode = http.POST(jsonData);

    Serial.print("Server Response: ");
    Serial.println(httpResponseCode);

    if (httpResponseCode > 0) {
      Serial.println(http.getString());
    } else {
      Serial.println("Error sending POST request");
    }

    http.end();
  }

  delay(1000); // 1 second update
}

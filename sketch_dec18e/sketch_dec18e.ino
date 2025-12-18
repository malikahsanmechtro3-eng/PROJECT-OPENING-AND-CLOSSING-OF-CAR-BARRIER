#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define TRIG_PIN 5
#define ECHO_PIN 19
#define SERVO_PIN 18

Servo barrier;

long duration;
float distance;

int openAngle  = 90;
int closeAngle = 0;
int threshold  = 15;

bool barrierOpen = false;

// WiFi and ThingSpeak
const char* ssid = "Waylink Ahsan";
const char* password = "anasmalik69";
String apiKey = "5WHS3YN6IEVJNNZ8";

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  barrier.setPeriodHertz(50);
  barrier.attach(SERVO_PIN, 500, 2400);
  barrier.write(closeAngle);

  // Connect to Wi-Fi
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  int retryCount = 0;
  while (WiFi.status() != WL_CONNECTED && retryCount < 20) {
    delay(500);
    Serial.print(".");
    retryCount++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nFailed to connect to Wi-Fi");
  }

  delay(2000);
}

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;

  return (duration * 0.034) / 2;
}

void sendToThingSpeak(float dist, int status) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi not connected, cannot send data");
    return;
  }

  String url = "http://api.thingspeak.com/update?api_key=" + apiKey +
               "&field1=" + String(dist) +
               "&field2=" + String(status);

  HTTPClient http;
  http.begin(url);
  int httpResponseCode = http.GET();
  if (httpResponseCode > 0) {
    Serial.print("ThingSpeak Response code: ");
    Serial.println(httpResponseCode);
  } else {
    Serial.print("Error on sending: ");
    Serial.println(httpResponseCode);
  }
  http.end();
}

void loop() {
  distance = readDistance();

  if (distance > 0) {
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");
  }

  if (distance > 0 && distance <= threshold && !barrierOpen) {
    Serial.println("Car detected → OPENING barrier");
    barrier.write(openAngle);
    barrierOpen = true;
    delay(5000);
  }

  if (barrierOpen && (distance == -1 || distance > threshold)) {
    Serial.println("No car → CLOSING barrier");
    barrier.write(closeAngle);
    barrierOpen = false;
  }

  // Send data to ThingSpeak (every 15 seconds)
  sendToThingSpeak(distance, barrierOpen ? 1 : 0);
  delay(15000);
}


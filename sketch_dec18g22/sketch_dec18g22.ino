#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define TRIG_PIN 5
#define ECHO_PIN 19
#define SERVO_PIN 18

Servo barrier;

long duration;
float distance;

int openAngle  = 90;   // barrier open position
int closeAngle = 0;    // barrier closed position
int threshold  = 15;   // detection distance in cm

bool barrierOpen = false;
int currentAngle = 0;

// Timing variables
unsigned long barrierOpenTime = 0;
unsigned long lastThingSpeak = 0;
const unsigned long barrierDelay = 5000;      // time barrier stays open
const unsigned long thingspeakDelay = 15000;  // ThingSpeak upload interval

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
  currentAngle = closeAngle;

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
}

// Read ultrasonic distance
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

// Smooth servo movement with adjustable step
void moveServoSmooth(int targetAngle, int step) {
  if (currentAngle < targetAngle) {
    currentAngle += step;
    if (currentAngle > targetAngle) currentAngle = targetAngle;
    barrier.write(currentAngle);
  } else if (currentAngle > targetAngle) {
    currentAngle -= step;
    if (currentAngle < targetAngle) currentAngle = targetAngle;
    barrier.write(currentAngle);
  }
}

// Send data to ThingSpeak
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
  unsigned long currentMillis = millis();
  distance = readDistance();

  if (distance > 0) {
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");
  }

  // Barrier logic
  if (distance > 0 && distance <= threshold) {
    barrierOpen = true;
    barrierOpenTime = currentMillis;
  }

  // Close barrier after delay
  if (barrierOpen && (currentMillis - barrierOpenTime >= barrierDelay)) {
    barrierOpen = false;
  }

  // Move servo smoothly with different speed
  if (barrierOpen) {
    moveServoSmooth(openAngle, 2);   // slow open
  } else {
    moveServoSmooth(closeAngle, 6);  // faster close
  }

  // Send data to ThingSpeak every 15 seconds
  if (currentMillis - lastThingSpeak >= thingspeakDelay) {
    sendToThingSpeak(distance, barrierOpen ? 1 : 0);
    lastThingSpeak = currentMillis;
  }

  delay(20); // small delay for smooth movement
}


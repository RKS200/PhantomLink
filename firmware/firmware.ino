#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// WiFi credentials
const char* ssid = "<YOUR_WIFI_SSID>";
const char* password = "<YOUR_WIFI_PASSWORD>";

// Firebase configuration
const char* firebaseHost = "https://<YOUR_PROJECT_ID>-default-rtdb.firebaseio.com";
const String firebasePath = "/meet-addon/controls.json";

// Motor Pins - Single PWM for all motors
#define MOTOR_PWM 15

#define FR_IN1 33
#define FR_IN2 32

#define FL_IN1 14
#define FL_IN2 27

#define BR_IN1 26
#define BR_IN2 25

#define BL_IN1 13
#define BL_IN2 12

#define LED_PIN 2

// --- Globals ---
int speedFactor = 200;
bool wifiConnected = false;

// Current motor control values
int currentX = 0, currentY = 0, currentRotation = 0;

// HTTP client for Firebase stream
HTTPClient http;
WiFiClient* stream; // Pointer to the underlying TCP stream

// --- Function Prototypes ---
void connectToWiFi();
void setupFirebaseStream();
void handleFirebaseStream();
void drive(int x, int y, int rot);
void stopMotors();
void setMotorFast(int in1, int in2, int val);

void setup() {
  Serial.begin(115200);
  
  // Initialize GPIO pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(MOTOR_PWM, OUTPUT);
  pinMode(FL_IN1, OUTPUT); pinMode(FL_IN2, OUTPUT);
  pinMode(FR_IN1, OUTPUT);
  pinMode(FR_IN2, OUTPUT);
  pinMode(BL_IN1, OUTPUT); pinMode(BL_IN2, OUTPUT);
  pinMode(BR_IN1, OUTPUT); pinMode(BR_IN2, OUTPUT);
  
  // Attempt to connect to WiFi
  connectToWiFi();
  
  if (wifiConnected) {
    // WiFi optimizations for lower latency
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    
    // Establish the persistent stream to Firebase
    setupFirebaseStream();
  }
}

void connectToWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  // Wait for connection, with a timeout
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(250);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("\nWiFi connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    digitalWrite(LED_PIN, HIGH);
  } else {
    wifiConnected = false;
    Serial.println("\nWiFi connection failed!");
    digitalWrite(LED_PIN, LOW);
  }
}

/**
 * @brief Establishes a persistent streaming connection to Firebase.
 * This function sends a GET request with a special header to ask Firebase
 * to keep the connection open and send updates as they happen (Server-Sent Events).
 */
void setupFirebaseStream() {
  Serial.println("Setting up Firebase stream...");
  
  http.begin(String(firebaseHost) + firebasePath);
  // This header tells Firebase we want a streaming connection
  http.addHeader("Accept", "text/event-stream");
  
  // Send the GET request
  int httpCode = http.GET();
  
  if (httpCode == HTTP_CODE_OK) {
    // If successful, get a pointer to the underlying TCP stream
    stream = http.getStreamPtr();
    Serial.println("Firebase stream connected successfully.");
  } else {
    Serial.printf("Failed to connect to Firebase stream, HTTP code: %d\n", httpCode);
  }
}

/**
 * @brief Reads and processes incoming data from the Firebase stream.
 * This function should be called repeatedly in the main loop. It checks for
 * new data and parses it to update motor controls.
 */
void handleFirebaseStream() {
  // Ensure the stream is valid, connected, and has data available
  if (stream == nullptr || !stream->connected() || stream->available() == 0) {
    return;
  }

  // Read a line of data from the stream (events are newline-separated)
  String line = stream->readStringUntil('\n');
  
  // Firebase streaming sends different event types. We only care about "data" events.
  if (line.startsWith("data: ")) {
    // Extract the JSON payload from the "data: " line
    String jsonData = line.substring(6);
    
    // Use ArduinoJson for safe and reliable parsing
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, jsonData);
    
    if (error) {
      Serial.print("JSON Deserialization Failed: ");
      Serial.println(error.c_str());
      return;
    }
    
    // In the SSE payload, the actual controls are nested inside a "data" object.
    JsonObject data = doc["data"];
    
    // This can be null on the initial connection event, so we check for it.
    if (data.isNull()) {
      return;
    }

    int newX = data["x"];
    int newY = data["y"];
    int newRot = data["rotation"];
    newY = 0-newY;
    newRot = 0.8*newRot;
    
    // To save processing, only update the motors if the control values have actually changed.
    if (newX != currentX || newY != currentY || newRot != currentRotation) {
      currentX = newX;
      currentY = newY;
      currentRotation = newRot;
      
      drive(currentX, currentY, currentRotation);
      
      Serial.printf("Stream Update Received: X=%d, Y=%d, Rot=%d\n", currentX, currentY, currentRotation);
    }
  }
}

// Optimized motor direction control
void setMotorFast(int in1, int in2, int val) {
  if (val > 0) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else if (val < 0) {
    digitalWrite(in1, LOW); 
    digitalWrite(in2, HIGH);
  } else {
    digitalWrite(in1, LOW); 
    digitalWrite(in2, LOW);
  }
}

// Mecanum wheel drive logic
void drive(int x, int y, int rot) {
  // Scale inputs by the global speed factor
  x = (x * speedFactor) / 255;
  y = (y * speedFactor) / 255;
  rot = (rot * speedFactor) / 255;
  
  // Mecanum wheel kinematics
  int fl = y - x + rot;
  int fr = y + x - rot;
  int bl = y + x + rot;
  int br = y - x - rot;
  
  // Find the maximum calculated speed to scale the PWM duty cycle
  int maxVal = max(max(abs(fl), abs(fr)), max(abs(bl), abs(br)));
  
  // Set PWM duty cycle to the max required speed, capped at 255
  if (maxVal > 0) {
    analogWrite(MOTOR_PWM, min(maxVal, 255));
  } else {
    analogWrite(MOTOR_PWM, 0);
  }
  
  // Set the direction for each motor
  setMotorFast(FL_IN1, FL_IN2, fl);
  setMotorFast(FR_IN1, FR_IN2, fr);
  setMotorFast(BL_IN1, BL_IN2, bl);
  setMotorFast(BR_IN1, BR_IN2, br);
}

void stopMotors() {
  analogWrite(MOTOR_PWM, 0);
  setMotorFast(FL_IN1, FL_IN2, 0);
  setMotorFast(FR_IN1, FR_IN2, 0);
  setMotorFast(BL_IN1, BL_IN2, 0);
  setMotorFast(BR_IN1, BR_IN2, 0);
}

void loop() {
  unsigned long now = millis();
  
  // --- WiFi Reconnection Logic ---
  static unsigned long lastWiFiCheck = 0;
  if (now - lastWiFiCheck > 5000) { // Check connection every 5 seconds
    if (WiFi.status() != WL_CONNECTED) {
      if (wifiConnected) {
        Serial.println("WiFi disconnected, attempting to reconnect...");
        wifiConnected = false;
        digitalWrite(LED_PIN, LOW);
        http.end(); // Important: close the old connection
      }
      connectToWiFi();
      if (wifiConnected) {
        // If reconnected, we must re-establish the stream
        setupFirebaseStream();
      }
    }
    lastWiFiCheck = now;
  }
  
  // If we are connected, process any incoming stream data
  if (wifiConnected) {
    handleFirebaseStream();
  }
  
  // --- Failsafe ---
  // If the robot is moving, record the time of the last command.
  static unsigned long lastActivity = 0;
  if (currentX != 0 || currentY != 0 || currentRotation != 0) {
    lastActivity = now;
  }
  
  // If 500ms have passed since the last movement command, stop the motors.
  // This prevents the robot from running away if the connection is lost.
  if (now - lastActivity > 500) {
    if (currentX != 0 || currentY != 0 || currentRotation != 0) {
      currentX = 0;
      currentY = 0;
      currentRotation = 0;
      stopMotors();
      Serial.println("Failsafe Triggered: Motors stopped due to inactivity.");
    }
  }
}

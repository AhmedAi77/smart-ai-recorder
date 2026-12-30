#include <WiFi.h>
#include <HTTPClient.h>
// =====================================
// 1. Hardware Configuration
// =====================================
const int RED_LED = 4;
const int GREEN_LED = 6;
const int BLUE_LED = 7;
const int BUTTON_PIN = 5;
const int APPROVAL_BUTTON = 15;
// Defines the device workflow states
// Ready, Recording, Pending Approval, and Uploading
enum class DeviceState {
    READY,
    RECORDING,
    PENDING_APPROVAL,
    UPLOADING,
    SLEEPING
};
DeviceState currentState = DeviceState::READY;
// =====================================
// 2. Network Configuration
// =====================================
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* TEST_URL = "http://example.com/";
// =====================================
// 3. Device State
// =====================================
bool isRecording = false;
bool wifiConnected = false;
int lastButtonReading = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 30;
// =====================================
// 4. Hardware Initialization
// =====================================
void initializeHardware() {
  pinMode(APPROVAL_BUTTON, INPUT_PULLUP);;
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(BLUE_LED, LOW);
}
// =====================================
// 5. Wi-Fi Initialization
// =====================================
void connectWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
}
// =====================================
// 6. Internet Connectivity Test (NEW)
// =====================================
void testInternet() {
  Serial.println("Testing Internet...");
  WiFiClient client;
  HTTPClient http;
  if (!http.begin(client, TEST_URL)) {
    Serial.println("HTTP initialization failed!");
    return;
  }
  http.setConnectTimeout(5000);
  http.setTimeout(5000);
  int statusCode = http.GET();
  Serial.print("HTTP Status: ");
  Serial.println(statusCode);
  if (statusCode == 200) {
    Serial.println("Internet test successful!");
  } else if (statusCode > 0) {
    Serial.println("Server responded.");
  } else {
    Serial.println("Internet request failed!");
    Serial.println(http.errorToString(statusCode));
  }
  http.end();
}
// =====================================
// 7. Wi-Fi Status
// =====================================
void handleWiFi() {
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected) {
    digitalWrite(BLUE_LED, HIGH);
    if (!wifiConnected) {
      Serial.println("WiFi connected!");
      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
      // Test Internet after connection
      testInternet();
    }
  } else {
    digitalWrite(BLUE_LED, (millis() / 500) % 2);
    if (wifiConnected) {
      Serial.println("WiFi disconnected!");
    }
  }
  wifiConnected = connected;
}
// =====================================
// 8. Recording Indicators
// =====================================
void updateIndicators() {
    // Red LED: recording
    digitalWrite(RED_LED,
        currentState == DeviceState::RECORDING);
    // Green LED: ready or pending approval
    bool greenOn =
        currentState == DeviceState::READY ||
        (currentState == DeviceState::PENDING_APPROVAL &&
         (millis() / 500) % 2);
    digitalWrite(GREEN_LED, greenOn);
}
// =====================================
// 9. Recording Control
// =====================================
void startRecording() {
  // Prevent starting a new recording unless the device is ready
if (currentState != DeviceState::READY) {
    Serial.println("Cannot start recording: device is not ready.");
    return;
}
  currentState = DeviceState::RECORDING;
  isRecording = true;
  updateIndicators();
  Serial.println("Recording started (simulation)");
}
void stopRecording() {
  currentState = DeviceState::PENDING_APPROVAL;
  isRecording = false;
  updateIndicators();
  Serial.println("Recording stopped (simulation)");
  Serial.println("Recording pending approval");
}
// =====================================
// 10. Button Control
// =====================================
void handleButton() {
    static bool lastReading = HIGH;
    static bool stableState = HIGH;
    static unsigned long lastChange = 0;
    static unsigned long pressTime = 0;
    bool reading = digitalRead(BUTTON_PIN);
    unsigned long now = millis();
    // Button debounce
    if (reading != lastReading) {
        lastChange = now;
        lastReading = reading;
    }
    if (now - lastChange < 30 || reading == stableState) {
        return;
    }
    stableState = reading;
    // Button pressed
    if (stableState == LOW) {
        pressTime = now;
        return;
    }
    unsigned long duration = now - pressTime;
    // Long press: Sleep or wake up
    if (duration >= 5000) {
        if (currentState == DeviceState::READY) {
            currentState = DeviceState::SLEEPING;
            Serial.println("Device sleeping (simulation)");
        } else if (currentState == DeviceState::SLEEPING) {
            currentState = DeviceState::READY;
            Serial.println("Device awake");
        } else {
            Serial.println("Cannot sleep: device is busy");
        }
        return;
    }
    // Short press: Start or stop recording
    if (currentState == DeviceState::RECORDING) {
        stopRecording();
    } else if (currentState == DeviceState::SLEEPING) {
        Serial.println("Hold button to wake device");
    } else {
        startRecording();
    }
}
// =====================================
// 11. Handle approve button
// =====================================
void handleApprovalButton() {
    static bool lastReading = HIGH;
    static bool stableState = HIGH;
    static unsigned long lastChange = 0;
    static unsigned long pressTime = 0;
    bool reading = digitalRead(APPROVAL_BUTTON);
    unsigned long now = millis();
    // Button debounce
    if (reading != lastReading) {
        lastChange = now;
        lastReading = reading;
    }
    if (now - lastChange < 30 || reading == stableState) {
        return;
    }
    stableState = reading;
    // Button pressed
    if (stableState == LOW) {
        pressTime = now;
        return;
    }
    // Button released
    unsigned long duration = now - pressTime;
    if (currentState != DeviceState::PENDING_APPROVAL) {
        Serial.println("No recording pending approval");
        return;
    }
    if (duration >= 2000) {
        // Long press: cancel recording
        currentState = DeviceState::READY;
        Serial.println("Recording cancelled (simulation)");
    } else {
        // Short press: approve and upload
        currentState = DeviceState::UPLOADING;
        Serial.println("Simulated upload started");
        delay(1000);
        currentState = DeviceState::READY;
        Serial.println("Simulated upload completed");
    }
}
// =====================================
// 11. Main Setup
// =====================================
void setup() {
  Serial.begin(115200);
  Serial.println("====================");
  Serial.println("Smart AI Recorder V1.1");
  Serial.println("====================");
  initializeHardware();
  connectWiFi();
  Serial.println("Device ready");
}
// =====================================
// 12. Main Loop
// =====================================
void loop() {
  handleButton();
  handleWiFi();
  handleApprovalButton();
  updateIndicators();
}

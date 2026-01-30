#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WebSocketsServer.h>
#include <WiFi.h>


// WiFi credentials
const char *ssid = "YOUR_WIFI_SSID";
const char *password = "YOUR_WIFI_PASSWORD";

// WebSocket server on port 81
WebSocketsServer webSocket = WebSocketsServer(81);

// Laser and LDR pins
const int laserPin = 26; // Laser module control
const int ldrPin = 34;   // LDR analog input

// Use Serial1 for communication with Mega (pins 16 and 17)
#define MEGA_SERIAL Serial1

// Dispensing parameters
const int LDR_THRESHOLD = 100;

// Structure for dispensing queue items
struct DispenseItem {
  String medId;
  int qty;
};
DispenseItem dispenseQueue[6];
int queueSize = 0;
bool dispensingInProgress = false;

unsigned long lastBlinkTime = 0;

void setup() {
  Serial.begin(115200);

  // Initialize Serial1 for communication with Mega using pins 16 & 17 at 115200
  // baud
  MEGA_SERIAL.begin(115200, SERIAL_8N1, 16, 17);

  // Turn on the laser
  pinMode(laserPin, OUTPUT);
  digitalWrite(laserPin, HIGH);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi: ");
  Serial.println(WiFi.localIP());

  // Start mDNS responder
  if (!MDNS.begin("esp32")) {
    Serial.println("Error setting up mDNS responder!");
  } else {
    Serial.println("mDNS responder started");
  }

  // Start WebSocket server
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
}

void loop() {
  webSocket.loop();

  // Process dispensing if in progress
  if (dispensingInProgress && queueSize > 0) {
    processDispenseQueue();
  }

  // When not dispensing, send a BLINK test command every 2 seconds
  if (!dispensingInProgress && millis() - lastBlinkTime > 2000) {
    MEGA_SERIAL.println("BLINK");
    lastBlinkTime = millis();
  }

  // Read and print LDR value for debugging
  int ldrValue = analogRead(ldrPin);
  Serial.print("LDR Value: ");
  Serial.println(ldrValue);

  delay(100);
}

// WebSocket event handler
void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload,
                    size_t length) {
  if (type == WStype_TEXT) {
    Serial.printf("WebSocket received: %s\n", payload);
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, payload);
    if (error) {
      Serial.print("JSON parse error: ");
      Serial.println(error.c_str());
      return;
    }
    String cmd = doc["command"];
    if (cmd == "dispense") {
      JsonObject selections = doc["selections"];
      queueSize = 0;
      for (JsonPair kv : selections) {
        int qty = kv.value().as<int>();
        if (qty > 0) {
          dispenseQueue[queueSize].medId = String(kv.key().c_str());
          dispenseQueue[queueSize].qty = qty;
          queueSize++;
        }
      }
      // Sort dispensing queue by medId (lowest first)
      for (int i = 0; i < queueSize - 1; i++) {
        for (int j = i + 1; j < queueSize; j++) {
          if (dispenseQueue[i].medId.toInt() > dispenseQueue[j].medId.toInt()) {
            DispenseItem temp = dispenseQueue[i];
            dispenseQueue[i] = dispenseQueue[j];
            dispenseQueue[j] = temp;
          }
        }
      }
      dispensingInProgress = true;
    }
  }
}

// Process the dispensing queue sequentially
void processDispenseQueue() {
  for (int i = 0; i < queueSize; i++) {
    while (dispenseQueue[i].qty > 0) {
      String medId = dispenseQueue[i].medId;
      Serial.print("Dispensing medicine ");
      Serial.println(medId);

      // Send START command to Mega
      String startCmd = "START," + medId;
      MEGA_SERIAL.println(startCmd);
      Serial.print("Sent to Mega: ");
      Serial.println(startCmd);

      // Wait until LDR detects the pill falling (value falls below threshold)
      bool pillFallen = false;
      while (!pillFallen) {
        int ldrValue = analogRead(ldrPin);
        if (ldrValue < LDR_THRESHOLD) {
          pillFallen = true;
          // Send STOP command to Mega
          String stopCmd = "STOP," + medId;
          MEGA_SERIAL.println(stopCmd);
          Serial.print("Sent to Mega: ");
          Serial.println(stopCmd);
          delay(500);
          // Now wait until the laser beam is restored (LDR value rises above
          // threshold)
          while (analogRead(ldrPin) < LDR_THRESHOLD) {
            delay(20);
          }
        }
        delay(20);
      }
      dispenseQueue[i].qty--;
    }
  }
  dispensingInProgress = false;
  queueSize = 0;

  // Notify the client that dispensing is complete
  DynamicJsonDocument outDoc(256);
  outDoc["status"] = "dispenseComplete";
  String outMsg;
  serializeJson(outDoc, outMsg);
  webSocket.broadcastTXT(outMsg);
}

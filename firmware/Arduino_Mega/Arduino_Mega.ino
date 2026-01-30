// Define motor pins for six motors (NEMA 17 via A4988)
// Motor 1: STEP:2, DIR:8
// Motor 2: STEP:3, DIR:9
// Motor 3: STEP:4, DIR:10
// Motor 4: STEP:5, DIR:11
// Motor 5: STEP:6, DIR:12
// Motor 6: STEP:7, DIR:13

// Relay module control pin (active low) on digital pin 22
const int RELAY_PIN = 22;

struct Motor {
  int stepPin;
  int dirPin;
  bool running; // whether the motor is stepping
};

Motor motors[6] = {
  {2, 8, false},
  {3, 9, false},
  {4, 10, false},
  {5, 11, false},
  {6, 12, false},
  {7, 13, false}
};

String commandBuffer = "";

void setup() {
  Serial.begin(115200);  // Debug serial monitor
  Serial1.begin(115200); // Communication with ESP32
  
  // Initialize motor pins and set direction to LOW for anticlockwise rotation
  for (int i = 0; i < 6; i++) {
    pinMode(motors[i].stepPin, OUTPUT);
    pinMode(motors[i].dirPin, OUTPUT);
    digitalWrite(motors[i].dirPin, LOW); // LOW sets anticlockwise rotation
  }
  
  // Setup onboard LED (usually pin 13) for BLINK test
  pinMode(LED_BUILTIN, OUTPUT);
  
  // Initialize Relay pin as output for active low relay.
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);  // Start with relay off (HIGH for active low)
  
  // Wait 2 seconds after power on, then trigger the relay (active low)
  delay(2000);
  digitalWrite(RELAY_PIN, LOW);   // Trigger the relay by setting it LOW
  Serial.println("Relay triggered (active low) after 2 seconds.");
}

void loop() {
  // Read incoming commands from ESP32 via Serial1
  while (Serial1.available()) {
    char c = Serial1.read();
    if (c == '\n') {
      processCommand(commandBuffer);
      commandBuffer = "";
    } else {
      commandBuffer += c;
    }
  }
  
  // For any motor that is running, generate steps non-blockingly
  for (int i = 0; i < 6; i++) {
    if (motors[i].running) {
      digitalWrite(motors[i].stepPin, HIGH);
      delayMicroseconds(800);
      digitalWrite(motors[i].stepPin, LOW);
      delayMicroseconds(800);
    }
  }
}

// Process a command received from ESP32
// Expected formats: "START,<motorID>", "STOP,<motorID>", or "BLINK"
void processCommand(String cmd) {
  cmd.trim();
  Serial.print("Received command: ");
  Serial.println(cmd);
  
  if (cmd == "BLINK") {
    blinkLED();
    return;
  }
  
  int commaIndex = cmd.indexOf(',');
  if (commaIndex == -1) return;
  
  String action = cmd.substring(0, commaIndex);
  String motorStr = cmd.substring(commaIndex + 1);
  int motorId = motorStr.toInt();
  if (motorId < 1 || motorId > 6) return;
  
  int index = motorId - 1;
  if (action == "START") {
    motors[index].running = true;
    Serial.print("Motor ");
    Serial.print(motorId);
    Serial.println(" started.");
  } else if (action == "STOP") {
    motors[index].running = false;
    Serial.print("Motor ");
    Serial.print(motorId);
    Serial.println(" stopped.");
  }
}

void blinkLED() {
  digitalWrite(LED_BUILTIN, HIGH);
  delay(100);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println("LED blinked");
}

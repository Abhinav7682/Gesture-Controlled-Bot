#include <WiFi.h>
#include <WiFiUdp.h>

const char* ssid = "VIRUS";
const char* password = "@abhinav";

WiFiUDP udp;
const int udpPort = 8080;
char packetBuffer[255];

const int PWMA = 25;
const int AIN1 = 26;
const int AIN2 = 27;

const int PWMB = 14;
const int BIN1 = 12;
const int BIN2 = 13;

const int STBY = 33;

const int TRIG_PIN = 5;
const int ECHO_PIN = 34;

const int STOP_DISTANCE_CM = 25; 

char currentCmd = 'S'; 

void setup() {
  Serial.begin(115200);

  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(STBY, HIGH); 

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nConnected!");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  udp.begin(udpPort);
}

void moveMotors(int speedA, int dirA1, int dirA2, int speedB, int dirB1, int dirB2) {
  analogWrite(PWMA, speedA);
  digitalWrite(AIN1, dirA1);
  digitalWrite(AIN2, dirA2);

  analogWrite(PWMB, speedB);
  digitalWrite(BIN1, dirB1);
  digitalWrite(BIN2, dirB2);
}

long getDistance() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    
    long duration = pulseIn(ECHO_PIN, HIGH, 30000); 

    if (duration > 0) {
      return duration * 0.034 / 2; 
    }
    
    delay(5); 
  }

  return 999; 
}

void loop() {
  long distance = getDistance();

  // Serial.print("Current Distance: ");
  // Serial.println(distance);

  int packetSize = udp.parsePacket();
  if (packetSize) {
    int len = udp.read(packetBuffer, 255);
    if (len > 0) {
      packetBuffer[len] = 0;
    }
    currentCmd = packetBuffer[0]; 
  }

  char actionToTake = currentCmd;
  int speed = 200; 
  int turnSpeed = 100;

  if (actionToTake == 'F') {
    if (distance < STOP_DISTANCE_CM) {
      actionToTake = 'S'; 
      Serial.println("WALL DETECTED! Stopping.");
    } 

    else if (distance == 999) {
      actionToTake = 'S';
      Serial.println("SENSOR ERROR/NOISE! Auto-stopping for safety.");
    }
  }

  switch (actionToTake) {
    case 'F': moveMotors(speed, HIGH, LOW, speed, HIGH, LOW); break;
    case 'B': moveMotors(speed, LOW, HIGH, speed, LOW, HIGH); break;
    case 'L': moveMotors(turnSpeed, LOW, HIGH, speed, HIGH, LOW); break;
    case 'R': moveMotors(turnSpeed, HIGH, LOW, speed, LOW, HIGH); break;
    case 'S': moveMotors(0, LOW, LOW, 0, LOW, LOW); break;
  }
}
#include <WiFi.h>
#include <PubSubClient.h>

// --- 1. ตั้งค่า WiFi ---
const char* ssid = "Kennoi";         // ใส่ชื่อ WiFi
const char* password = "77778888"; // ใส่รหัสผ่าน WiFi

// --- 2. ตั้งค่า Local MQTT Broker ---
// สำคัญมาก: เปลี่ยนเป็น IP Address ของเครื่องคอมพิวเตอร์ที่เพื่อนรัน Node-RED อยู่
const char* mqtt_server = "172.20.10.4"; 
const int mqtt_port = 1883;

// --- 3. กำหนดขาสำหรับ Ultrasonic Sensor (HC-SR04) ---
const int trigPin = 5;
const int echoPin = 18;

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection to Local Broker...");
    // ตั้งชื่อ Client ID 
    String clientId = "ESP32-SmartBin-Node";
    
    // เชื่อมต่อแบบไม่ต้องใช้ Username/Password สำหรับ Local
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  // ตั้งค่าโหมดของขา Ultrasonic
  pinMode(trigPin, OUTPUT); 
  pinMode(echoPin, INPUT);  
  
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  static unsigned long lastMsg = 0;
  unsigned long now = millis();
  
  // ส่งข้อมูลทุกๆ 2000 มิลลิวินาที (2 วินาที)
  if (now - lastMsg > 2000) {
    lastMsg = now;

    // --- อ่านค่าจาก Ultrasonic ---
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    
    long duration = pulseIn(echoPin, HIGH);
    float distanceCm = duration * 0.034 / 2;

    Serial.print("Distance: "); 
    Serial.print(distanceCm); 
    Serial.println(" cm");

    // --- สั่ง Publish เข้า Local MQTT ---
    // สร้าง Payload จากค่าตัวเลข
    String payloadString = String(distanceCm);
    
    // ส่งไปที่ Topic ชื่อ "local_sensor/ultrasonic"
    if (client.publish("local_sensor/ultrasonic", payloadString.c_str())) {
      Serial.println("Publish to Local MQTT Success!");
    } else {
      Serial.println("Publish Failed.");
    }
    Serial.println("-----------------------");
  }
}
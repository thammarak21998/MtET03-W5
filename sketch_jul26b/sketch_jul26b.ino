#include <WiFi.h>
#include <PubSubClient.h>

// --- 1. ตั้งค่า WiFi ---
const char* ssid = "Kennoi";         // ใส่ชื่อ WiFi ของเพื่อน
const char* password = "77778888"; // ใส่รหัสผ่าน WiFi

// --- 2. ตั้งค่า ThingSpeak MQTT Broker ---
const char* mqtt_server = "mqtt3.thingspeak.com";
const int mqtt_port = 1883;

// ** สำคัญ: ต้องเอาข้อมูล 3 ค่านี้มาจากหน้า Account > My Devices > MQTT ในเว็บ ThingSpeak **
const char* mqtt_client_id = "OAEuCB8lOQ8uOiUsDCwsIRw"; 
const char* mqtt_username  = "OAEuCB8lOQ8uOiUsDCwsIRw";
const char* mqtt_password  = "9SS8lHIdJYmW7rkL/Wjymu9r";

// --- 3. ข้อมูล Channel ปลายทาง ---
const char* channel_id = "3429199";      // เลข Channel ID 
const char* write_api_key = "ABSDEFO0BC375KGM"; // Write API Key ของ Channel นั้นๆ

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
    Serial.print("Attempting MQTT connection to ThingSpeak...");
    // ฟังก์ชันเชื่อมต่อของ ThingSpeak บังคับให้ต้องใส่ Client ID, Username และ Password
    if (client.connect(mqtt_client_id, mqtt_username, mqtt_password)) {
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
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  
  // สร้าง Seed สำหรับการสุ่มค่าให้ไม่ซ้ำกันในแต่ละรอบที่เปิดเครื่อง
  randomSeed(analogRead(0)); 
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // ThingSpeak แบบฟรี จะจำกัดให้รับข้อมูลได้ 1 ครั้ง ทุกๆ 15 วินาที
  static unsigned long lastMsg = 0;
  unsigned long now = millis();
  
  if (now - lastMsg > 15000) {
    lastMsg = now;

    // --- ส่วนที่ 1: สร้างค่าสุ่ม 2 ค่า ---
    int randomValue1 = random(20, 40);  // สุ่มเลข 20-39 (จำลองอุณหภูมิ)
    int randomValue2 = random(50, 80);  // สุ่มเลข 50-79 (จำลองความชื้น)

    Serial.print("Random Value 1: "); Serial.println(randomValue1);
    Serial.print("Random Value 2: "); Serial.println(randomValue2);

    // --- ส่วนที่ 2: สร้าง Topic และ Payload ตามฟอร์แมตของ ThingSpeak ---
    
    // รูปแบบ Topic: channels/<channelID>/publish/<writeAPIKey>
    String topicString = "channels/" + String(channel_id) + "/publish/" + String(write_api_key);
    
    // รูปแบบ Payload (ข้อความ): field1=ค่าที่1&field2=ค่าที่2
    String payloadString = "field1=" + String(randomValue1) + "&field2=" + String(randomValue2);

    // --- ส่วนที่ 3: สั่ง Publish ---
    if (client.publish(topicString.c_str(), payloadString.c_str())) {
      Serial.println("Publish to ThingSpeak Success!");
    } else {
      Serial.println("Publish to ThingSpeak Failed.");
    }
    Serial.println("-----------------------");
  }
}
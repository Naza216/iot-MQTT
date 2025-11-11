#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char* mqttClientId = "26387953-2fb2-4edf-8967-9e28062e94b0"; 

const char* publishTopicTemp = "esp32/sensor/temperature";
const char* publishTopicLDR = "esp32/sensor/ldr"; 
const char* publishTopicHumidity = "esp32/sensor/humidity";   
const char* publishTopicLux = "esp32/sensor/lux";             
const char* publishTopicStandby = "esp32/status/standby";    

const char* subscribeTopicRelay = "esp32/cmd/relay";
const char* subscribeTopicLED = "esp32/cmd/led";

const int LDR_PIN = 34;
const int DHT_PIN = 4;
const int RELAY_PIN = 16;
const int LED_PIN = 17;
const int DHT_TYPE = DHT22;

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

bool isDeviceActive = true; 

long lastMsg = 0;
long interval = 5000;

void setup_wifi();
void callback(char* topic, byte* payload, unsigned int length);
void reconnect();
void publishSensorData();

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  dht.begin();
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  long now = millis();
  if (now - lastMsg > interval) {
    lastMsg = now;
    publishSensorData();
  }
}

void publishSensorData() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor! Setting status to STANDBY.");
    isDeviceActive = false;
    client.publish(publishTopicStandby, "STANDBY");
    return; 
  }
  
  isDeviceActive = true;

  int ldrValue = analogRead(LDR_PIN);
  
  float luxValue = map(ldrValue, 0, 4095, 0, 500); 

  char tempString[8];
  dtostrf(t, 4, 2, tempString);
  client.publish(publishTopicTemp, tempString);
  Serial.print("Published Temp: "); Serial.println(tempString);

  char humString[8];
  dtostrf(h, 4, 2, humString);
  client.publish(publishTopicHumidity, humString);
  Serial.print("Published Humidity: "); Serial.println(humString);
  
  char luxString[8];
  dtostrf(luxValue, 4, 2, luxString);
  client.publish(publishTopicLux, luxString);
  Serial.print("Published Lux: "); Serial.println(luxString);

  client.publish(publishTopicStandby, "ACTIVE");
  Serial.print("Published Status: ACTIVE"); 
}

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

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);

  if (String(topic) == subscribeTopicRelay) {
    if (message == "ON") {
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("Relay ON");
    } else if (message == "OFF") {
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("Relay OFF");
    }
  } else if (String(topic) == subscribeTopicLED) {
    if (message == "ON") {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("LED ON");
    } else if (message == "OFF") {
      digitalWrite(LED_PIN, LOW);
      Serial.println("LED OFF");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect(mqttClientId)) {
      Serial.println("connected");
      client.subscribe(subscribeTopicRelay);
      client.subscribe(subscribeTopicLED);
      Serial.print("Subscribed to "); Serial.println(subscribeTopicRelay);
      Serial.print("Subscribed to "); Serial.println(subscribeTopicLED);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}
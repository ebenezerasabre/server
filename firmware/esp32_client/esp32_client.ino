#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <math.h>


// Wi-Fi and MQTT settings live in secrets.h (not in Git): copy secrets.example.h to secrets.h
#include "secrets.h"


//Defin Pins of peripherals
// Outputs switched from the dashboard (esp/cmd)
const int tempPin   =    32;
const int presPin   =    33;
const int airPin    =    12;
const int lightPin  =    14;

// Sensor inputs. Analog inputs must be ADC1 pins (GPIO 32-39): ADC2 cannot be read while Wi-Fi is on.
const int mq135Pin  =    34;   // MQ-135 analog out, through a voltage divider (the module runs on 5 V)
const int ldrPin    =    35;   // LDR divider: 3.3 V -- LDR -- pin -- 10 kOhm -- GND
// BMP280 (temperature + pressure) on I2C: SDA = GPIO 21, SCL = GPIO 22


Servo myServo; // create a servo object
int servoPin = 13;


// MQ-135 air-quality sensor
const float MQ135_SUPPLY_V   = 5.0;     // sensor supply
const float MQ135_LOAD_KOHM  = 10.0;    // load resistor on the module (RL)
const float MQ135_DIVIDER    = 1.5;     // pin voltage x this = sensor output (10 k / 20 k divider)
const float MQ135_R0_KOHM    = 76.63;   // sensor resistance in clean air: calibrate, see docs/SETUP.md

// LDR light sensor (GL5528 type)
const float LDR_FIXED_KOHM   = 10.0;    // fixed resistor to GND
const float LDR_KOHM_AT_10LX = 10.0;    // LDR resistance at 10 lux (datasheet)
const float LDR_GAMMA        = 0.7;     // slope of log(R) against log(lux) (datasheet)

const unsigned long PUBLISH_INTERVAL_MS = 5000; // Publish every 5 seconds


Adafruit_BMP280 bmp; // I2C
bool bmpReady = false;
unsigned long lastPublish = 0;


// Setup Wifi and MQTT Client
WiFiClient espClient;
PubSubClient client(espClient);


void setup_wifi(){
  delay(10);
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  Serial.print("");
  Serial.println("WiFi connected");

}



void reconnect(){
  // Loop until we're reconnected
  while(!client.connected()){
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if(client.connect("ESP32Client")){
      Serial.println("connected");

      // suscribe to the topic from the broker
      client.subscribe("esp/cmd");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000); // try to reconnect in 5 seconds
    }
  }
}



// callback function tohandle incoming messages
void callback(char * topic, byte * payload, unsigned int length){
  String message;
  for(unsigned int i=0; i < length; i++){
    message += (char)payload[i];
  }

  // Handle the received messages
  if (String(topic) == "esp/cmd"){
    Serial.println("Received message: " + message);
    parseStr(message);
  }
}


void parseStr(const String& str) {
  // Find the position of the comma
  int commaIndex = str.indexOf(',');
  if (commaIndex < 0) {
    return; // not "name,state"
  }

  // Extract the text and state parts
  String sensorName = str.substring(0, commaIndex);
  int pinState = str.substring(commaIndex + 1).toInt();
  Serial.println("sensorName-> " + sensorName + ", pinState-> " + pinState);

  if (sensorName == "temperature") {
    digitalWrite(tempPin, pinState);
  } else if (sensorName == "pressure") {
    digitalWrite(presPin, pinState);
  } else if (sensorName == "air") {
    run_servo(pinState);
  } else if (sensorName == "light") {
    digitalWrite(lightPin, pinState);
  } else {
    // Handle unknown sensor names if needed
  }
}



// Average of several readings, in millivolts (uses the ESP32's factory ADC calibration)
float read_millivolts(int pin){
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogReadMilliVolts(pin);
  }
  return sum / 16.0;
}


// MQ-135: sensor resistance from its output voltage, then the datasheet curve
// for CO2-equivalent gases, ppm = a * (Rs/R0)^b
float read_air_quality_ppm(){
  float vOut = read_millivolts(mq135Pin) / 1000.0 * MQ135_DIVIDER;
  if (vOut < 0.01) {
    return NAN; // nothing connected
  }
  float rs = MQ135_LOAD_KOHM * (MQ135_SUPPLY_V - vOut) / vOut;
  return 116.6020682 * pow(rs / MQ135_R0_KOHM, -2.769034857);
}


// LDR: its resistance from the divider voltage, then lux = 10 * (R10 / R)^(1 / gamma).
// Approximate (+/- 30 %), good for "dark / indoor / daylight".
float read_light_lux(){
  float vOut = read_millivolts(ldrPin) / 1000.0;
  if (vOut < 0.01) {
    return 0.0; // dark (or not connected)
  }
  float rLdr = LDR_FIXED_KOHM * (3.3 - vOut) / vOut;
  if (rLdr <= 0.0) {
    rLdr = 0.01;
  }
  return 10.0 * pow(LDR_KOHM_AT_10LX / rLdr, 1.0 / LDR_GAMMA);
}


void publish_readings(){
  if (!bmpReady) {
    bmpReady = bmp.begin(0x76) || bmp.begin(0x77); // the address depends on the board's SDO pin
    if (!bmpReady) {
      Serial.println("BMP280 not found, check the I2C wiring");
      return;
    }
  }

  float temperature = bmp.readTemperature();          // degC
  float pressure    = bmp.readPressure() / 100.0;     // Pa -> hPa
  float airQuality  = read_air_quality_ppm();         // ppm, CO2-equivalent
  float light       = read_light_lux();               // lux

  if (isnan(temperature) || isnan(pressure) || isnan(airQuality)) {
    Serial.println("Sensor read failed, skipping this sample");
    if (isnan(temperature)) {
      bmpReady = false; // try to find the BMP280 again next time
    }
    return;
  }

   // Combine all sensor values into a single comma-separated string using String()
  String payload = String(temperature) + "," +
                   String(pressure) + "," +
                   String(airQuality) + "," +
                   String(light);

  client.publish("home/sensors/data", payload.c_str());
  Serial.print("Sensor data sent: ");
  Serial.println(payload);
}



void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  Wire.begin(); // SDA 21, SCL 22
  analogSetPinAttenuation(mq135Pin, ADC_11db); // full 0-3.3 V range
  analogSetPinAttenuation(ldrPin, ADC_11db);

  setup_wifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);

  myServo.attach(servoPin); // attach servo
  // set the peripheral pins as outputs
  pinMode(tempPin, OUTPUT);
  pinMode(presPin, OUTPUT);
  pinMode(airPin, OUTPUT);
  pinMode(lightPin, OUTPUT);

}

void loop() {
  // put your main code here, to run repeatedly:
  if(!client.connected()){
    reconnect();
  }
  client.loop(); // handles esp/cmd straight away, between readings

  if (millis() - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = millis();
    publish_readings();
  }
}

void run_servo(int value){
  if (value == 0){
     myServo.write(0);
  } else {
    myServo.write(180);
  }

}

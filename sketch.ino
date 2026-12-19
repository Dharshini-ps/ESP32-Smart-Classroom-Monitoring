#include <WiFi.h>
#include <DHT.h>
#include <ThingSpeak.h>
#include <ESP32Servo.h>

// ---------------- PIN CONFIGURATION ----------------

#define DHTPIN 4
#define DHTTYPE DHT22

#define LDR_PIN 34
#define PIR_PIN 27
#define RELAY_PIN 26
#define SERVO_PIN 25

// ---------------- OBJECTS ----------------

DHT dht(DHTPIN, DHTTYPE);
WiFiClient client;
Servo ventilationServo;

// ---------------- WIFI SETTINGS ----------------

const char* ssid = "Wokwi-GUEST";
const char* password = "";

// ---------------- THINGSPEAK SETTINGS ----------------

unsigned long myChannelNumber = 3491742;
const char* myWriteAPIKey = "G45YO9IG1UBEB1N4";

// ---------------- THRESHOLD SETTINGS ----------------

const float TEMP_OPEN_THRESHOLD = 32.0;
const float TEMP_CLOSE_THRESHOLD = 28.0;

const int LIGHT_THRESHOLD = 200;

// ---------------- TIME INTERVALS ----------------

const unsigned long SENSOR_INTERVAL = 15;
const unsigned long OCCUPANCY_HOLD_TIME = 60000;
const unsigned long DHT_INTERVAL = 2000;
const unsigned long THINGSPEAK_INTERVAL = 15000;
const unsigned long PRINT_INTERVAL = 1000;

// ---------------- VARIABLES ----------------

unsigned long previousSensorTime = 0;
unsigned long previousDHTTime = 0;
unsigned long previousThingSpeakTime = 0;
unsigned long previousPrintTime = 0;

unsigned long lastMotionTime = 0;

bool hasDetectedMotion = false;
bool occupancy = false;

bool lightState = false;
bool servoOpen = false;
bool dhtValid = false;

float temperature = 0;
float humidity = 0;

int lightRaw = 0;
int lightLux = 0;

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  pinMode(LDR_PIN, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);

  // Initialize DHT22
  dht.begin();

  // Initialize Servo
  ventilationServo.setPeriodHertz(50);
  ventilationServo.attach(SERVO_PIN, 500, 2400);

  // Start with ventilation flap CLOSED
  ventilationServo.write(0);
  servoOpen = false;

  Serial.println();
  Serial.println("SMART CLASSROOM MONITORING");
  Serial.println("--------------------------");

  // Connect to WiFi
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  unsigned long wifiStartTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - wifiStartTime < 10000) {

    delay(250);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println();
    Serial.println("WiFi Connected!");

    ThingSpeak.begin(client);

  } else {

    Serial.println();
    Serial.println("WiFi connection failed.");
    Serial.println("Local automation will continue.");
  }

  Serial.println("System Ready!");
  Serial.println("--------------------------");
}

// ---------------- MAIN LOOP ----------------

void loop() {

  unsigned long currentTime = millis();

  // 1. PIR AND LDR CHECK EVERY 15 MILLISECONDS

  if (currentTime - previousSensorTime >= SENSOR_INTERVAL) {

    previousSensorTime = currentTime;

    // Read PIR sensor
    bool motionDetected = digitalRead(PIR_PIN);

    if (motionDetected) {

      lastMotionTime = currentTime;
      hasDetectedMotion = true;
    }

    // Occupancy hold for 60 seconds
    if (motionDetected ||
        (hasDetectedMotion &&
         currentTime - lastMotionTime < OCCUPANCY_HOLD_TIME)) {

      occupancy = true;

    } else {

      occupancy = false;
    }

    // Read LDR sensor
    lightRaw = analogRead(LDR_PIN);

    lightLux = map(lightRaw, 0, 4095, 1000, 0);
    lightLux = constrain(lightLux, 0, 1000);

    // Low light condition
    bool lowLight = (lightLux < LIGHT_THRESHOLD);

    // Automatic classroom lighting
    bool newLightState = occupancy && lowLight;

    if (newLightState != lightState) {

      lightState = newLightState;

      digitalWrite(RELAY_PIN,
                   lightState ? HIGH : LOW);

      if (lightState) {

        Serial.println("LIGHT ON");

      } else {

        Serial.println("LIGHT OFF");
      }
    }
  }

  // 2. READ DHT22 EVERY 2 SECONDS

  if (currentTime - previousDHTTime >= DHT_INTERVAL) {

    previousDHTTime = currentTime;

    float newTemperature = dht.readTemperature();
    float newHumidity = dht.readHumidity();

    if (!isnan(newTemperature) && !isnan(newHumidity)) {

      temperature = newTemperature;
      humidity = newHumidity;

      dhtValid = true;

    } else {

      dhtValid = false;

      Serial.println("DHT22 reading error!");
    }
  }

  // 3. AUTOMATIC SERVO VENTILATION CONTROL

  if (!occupancy) {

    // Room vacant: close ventilation flap
    if (servoOpen) {

      ventilationServo.write(0);
      servoOpen = false;

      Serial.println("VENTILATION CLOSED - ROOM VACANT");
    }

  } else if (dhtValid) {

    // Room occupied and temperature is high
    if (temperature >= TEMP_OPEN_THRESHOLD && !servoOpen) {

      ventilationServo.write(90);
      servoOpen = true;

      Serial.println("VENTILATION OPEN - HIGH TEMPERATURE");
    }

    // Room occupied and temperature is sufficiently cool
    else if (temperature <= TEMP_CLOSE_THRESHOLD && servoOpen) {

      ventilationServo.write(0);
      servoOpen = false;

      Serial.println("VENTILATION CLOSED - TEMPERATURE NORMAL");
    }
  }

  // 4. SERIAL MONITOR STATUS EVERY 1 SECOND

  if (currentTime - previousPrintTime >= PRINT_INTERVAL) {

    previousPrintTime = currentTime;

    Serial.println();
    Serial.println("----- CLASSROOM STATUS -----");

    if (dhtValid) {

      Serial.print("Temperature: ");
      Serial.print(temperature);
      Serial.println(" C");

      Serial.print("Humidity: ");
      Serial.print(humidity);
      Serial.println(" %");

    } else {

      Serial.println("Temperature/Humidity: Waiting for valid reading");
    }

    Serial.print("Light Level: ");
    Serial.print(lightLux);
    Serial.println(" lux");

    Serial.print("Motion Sensor: ");
    Serial.println(digitalRead(PIR_PIN) ? "DETECTED" : "NO MOTION");

    Serial.print("Occupancy: ");
    Serial.println(occupancy ? "OCCUPIED" : "VACANT");

    Serial.print("Classroom Light: ");
    Serial.println(lightState ? "ON" : "OFF");

    Serial.print("Ventilation: ");
    Serial.println(servoOpen ? "OPEN (90 degrees)" : "CLOSED (0 degrees)");

    Serial.println("----------------------------");
  }

  // 5. THINGSPEAK UPLOAD EVERY 15 SECONDS

  if (currentTime - previousThingSpeakTime >= THINGSPEAK_INTERVAL) {

    previousThingSpeakTime = currentTime;

    if (WiFi.status() == WL_CONNECTED &&
        myChannelNumber != 0 &&
        String(myWriteAPIKey) != "YOUR_API_KEY" &&
        dhtValid) {

      ThingSpeak.setField(1, temperature);
      ThingSpeak.setField(2, humidity);
      ThingSpeak.setField(3, lightLux);
      ThingSpeak.setField(4, occupancy ? 1 : 0);

      int response = ThingSpeak.writeFields(
        myChannelNumber,
        myWriteAPIKey
      );

      if (response == 200) {

        Serial.println("ThingSpeak Upload Successful!");

      } else {

        Serial.print("ThingSpeak Upload Failed. Code: ");
        Serial.println(response);
      }

    } else {

      Serial.println("ThingSpeak upload skipped.");
    }
  }

  // Small yield for ESP32 background tasks
  delay(1);
}
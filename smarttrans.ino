#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  64

#define ONE_WIRE_BUS   4
#define RELAY_MAIN     5
#define RELAY_BACKUP  18
#define FAULT_LED     23
#define CURRENT_PIN   34

// ✅ CONFIRMED active LOW relay
#define RELAY_ON  LOW
#define RELAY_OFF HIGH

#define TEMP_THRESHOLD     32.0f
#define ACS712_SENSITIVITY  0.185f
#define ACS712_OFFSET       2.5f
#define ADC_MAX          4095.0f
#define ADC_VREF            3.3f

// Fault timing variables
unsigned long faultStartTime = 0;
bool faultConfirmed = false;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
OneWire           oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

float readTemperature() {
  sensors.requestTemperatures();
  return sensors.getTempCByIndex(0);
}

float readCurrent() {
  int   adc     = analogRead(CURRENT_PIN);
  float voltage = (adc / ADC_MAX) * ADC_VREF;
  return (voltage - ACS712_OFFSET) / ACS712_SENSITIVITY;
}

// ✅ NORMAL: green ON, blue OFF, red OFF
void setNormal() {
  digitalWrite(RELAY_MAIN,   RELAY_ON);
  digitalWrite(RELAY_BACKUP, RELAY_OFF);
  digitalWrite(FAULT_LED,    LOW);
}

// ✅ FAULT CONFIRMED: green OFF, blue ON, red OFF
void setFault() {
  digitalWrite(RELAY_MAIN,   RELAY_OFF);
  digitalWrite(RELAY_BACKUP, RELAY_ON);
  digitalWrite(FAULT_LED,    LOW);   // ✅ red OFF
}

// ✅ WARNING: green ON, blue OFF, red ON
void setWarning() {
  digitalWrite(RELAY_MAIN,   RELAY_ON);
  digitalWrite(RELAY_BACKUP, RELAY_OFF);
  digitalWrite(FAULT_LED,    HIGH);  // ✅ red ON
}

void updateDisplay(float temp, float current, bool fault, bool warning) {
  display.clearDisplay();

  // Row 1 — Temperature
  display.setCursor(0, 0);
  display.print("Temp:    ");
  display.print(temp, 1);
  display.println(" C");

  // Row 2 — Current
  display.setCursor(0, 15);
  display.print("Current: ");
  display.print(current, 2);
  display.println(" A");

  // Row 3 — System status
  display.setCursor(0, 30);
  if (fault) {
    display.println("FAULT DETECTED");
    display.println("Backup ACTIVE");
  } else if (warning) {
    display.println("WARNING!");
    display.println("Switching soon...");
  } else {
    display.println("System NORMAL");
    display.println("Main   ACTIVE");
  }

  display.display();
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_MAIN,   OUTPUT);
  pinMode(RELAY_BACKUP, OUTPUT);
  pinMode(FAULT_LED,    OUTPUT);

  sensors.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED init failed"));
    while (true);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  // Boot into NORMAL state
  setNormal();
}

void loop() {
  float temp    = readTemperature();
  float current = readCurrent();
  bool  fault   = (temp > TEMP_THRESHOLD);

  if (fault) {
    if (faultStartTime == 0) {
      // Fault just detected — start timer, warning state
      faultStartTime = millis();
      faultConfirmed = false;
      setWarning();  // green ON, blue OFF, red ON
    }

    // After 2 seconds — switch to full fault
    if (!faultConfirmed && (millis() - faultStartTime >= 2000)) {
      faultConfirmed = true;
      setFault();    // green OFF, blue ON, red OFF
    }

  } else {
    // Temp back to normal — reset everything
    faultStartTime = 0;
    faultConfirmed = false;
    setNormal();     // green ON, blue OFF, red OFF
  }

  // Update display
  bool warning = (faultStartTime > 0 && !faultConfirmed);
  updateDisplay(temp, current, faultConfirmed, warning);

  // Serial monitor log
  Serial.printf("Temp: %.1f C | Current: %.2f A | State: %s\n",
                temp, current,
                faultConfirmed ? "FAULT" :
                (faultStartTime > 0 ? "WARNING" : "NORMAL"));

  delay(1000);
}
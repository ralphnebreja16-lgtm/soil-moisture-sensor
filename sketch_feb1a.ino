#include <SoftwareSerial.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// PIN CONNECTIONS - Match these to your wires!
#define RE 4 
#define DE 4
#define RX 2
#define TX 3

// Request for 7 parameters (19 bytes response)
const byte soilSensorRequest[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x07, 0x04, 0x08};
byte soilSensorResponse[19]; 
SoftwareSerial mod(RX, TX);

void setup() {
  Serial.begin(9600);
  mod.begin(4800); 
  pinMode(RE, OUTPUT);
  pinMode(DE, OUTPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for (;;);
  }
  display.clearDisplay();
  display.display();
}

void loop() {
  // 1. TRANSMIT
  digitalWrite(DE, HIGH);
  digitalWrite(RE, HIGH);
  delay(10);
  mod.write(soilSensorRequest, sizeof(soilSensorRequest));
  mod.flush(); // Ensure all bytes are sent
  
  // 2. RECEIVE
  digitalWrite(DE, LOW);
  digitalWrite(RE, LOW);
  delay(10); // Small silence for Modbus stability

  unsigned long startTime = millis();
  int index = 0;

  // Look for 19 bytes (for the 7-in-1 sensor)
  while (millis() - startTime < 1000 && index < 19) {
    if (mod.available()) {
      soilSensorResponse[index++] = mod.read();
    }
  }

  if (index >= 19) {
    // Math for Humidity (Bytes 3 & 4)
    float Humidity = (soilSensorResponse[3] << 8 | soilSensorResponse[4]) * 0.1;
    // Math for Temp (Bytes 5 & 6)
    int Temp_Int = (soilSensorResponse[5] << 8 | soilSensorResponse[6]);
    float Temperature = (Temp_Int > 32767 ? (Temp_Int - 65536) : Temp_Int) * 0.1;

    updateDisplay(Humidity, Temperature);
  } else {
    Serial.print("Timeout. Bytes rec'd: "); Serial.println(index);
    display.clearDisplay();
    display.setCursor(0,0);
    display.print("Sensor Error");
    display.display();
  }
  delay(2000);
}

void updateDisplay(float h, float t) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(20, 0);
  display.print("SOIL MONITOR");
  
  display.setCursor(0, 20);
  display.print("Hum: "); display.setTextSize(2); display.print(h); display.print("%");
  
  display.setTextSize(1);
  display.setCursor(0, 45);
  display.print("Tmp: "); display.setTextSize(2); display.print(t); display.print("C");
  display.display();
}
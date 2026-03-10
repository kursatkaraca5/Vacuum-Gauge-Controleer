#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>  // ADS1115 library

Adafruit_ADS1115 ads;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const unsigned char temp_icon[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x78, 0x00, 0x00, 0x03, 0xfc, 0x00, 0x00, 
	0x1f, 0xfe, 0x00, 0x00, 0x07, 0xff, 0x00, 0x00, 0x07, 0xff, 0xff, 0xf0, 0x07, 0xfc, 0xc1, 0x00, 
	0x07, 0xf8, 0xc1, 0x80, 0x07, 0xf9, 0x80, 0xc0, 0x07, 0xf1, 0x00, 0x40, 0x07, 0xe3, 0x00, 0x60, 
	0x03, 0xe6, 0x00, 0x20, 0x00, 0x7c, 0x00, 0x10, 0x00, 0x3c, 0x00, 0x38, 0x00, 0x10, 0x00, 0x20, 
	0x00, 0x18, 0x00, 0x64, 0x00, 0x0c, 0x00, 0xc0, 0x00, 0x04, 0x00, 0x80, 0x00, 0x06, 0x01, 0x80, 
	0x00, 0x03, 0x03, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Set measurement interval and initial mode
int measurementInterval = 1000;
int mode = 2;

// Pressure calculation constant
const float d = 11.33;

// Function to read voltage from ADC
float readADCVoltage() {
  int16_t adcValue = ads.readADC_SingleEnded(0); // Read from channel 0 (A0 pin)
  float voltage = ads.computeVolts(adcValue);    // Convert ADC value to voltage
  return voltage;
}

// Function to calculate pressure in mbar using the given formula
float calculatePKRPressure(float voltage) {
  // Formula: p_mbar = 10^(1.667 * voltage - d)
  float pressure = pow(10, (1.667 * voltage - d));
  return pressure;
}

float calculateEDWPressure(float voltage) {
  //Formula: p_mbar = 10^(1.5 * voltage - 12)
  float pressure = pow(10, (1.5 * voltage - 12));
}

void gaugeChange(){
  
}

// Function to convert a number into scientific notation (mantissa and exponent)
void displayScientific(float value) {
  if (value == 0) {
    display.print("0");
    return;
  }

  // Extract the exponent (e.g., 10^n)
  int exponent = floor(log10(abs(value)));
  
  // Calculate the mantissa
  float mantissa = value / pow(10, exponent);
  
  // Display the mantissa in a slightly larger size
  display.setTextSize(1);  // Make mantissa larger
  display.print(mantissa, 3);  // Display mantissa with 3 decimal places
  
  // Display the "x10^" in regular size
  display.setTextSize(2);
  display.print(" x 10^");

  // Display the exponent in a larger size
  display.setTextSize(2);
  display.print(exponent);  // Display the exponent
}

void setup() {
  Serial.begin(9600);
  Serial.println("Hello! KAHVELab!");

  Wire.begin();
  Wire.setClock(400000);  // Set I2C clock speed to 400kHz

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 initialization failed!"));
    while (1);  // Stop execution if OLED doesn't initialize
  }

  if (!ads.begin()) {
    Serial.println("ADS1115 initialization failed!");
    while (1);  // Stop execution if ADC doesn't initialize
  }

  display.clearDisplay();
  Serial.println("SSD1306 initialized!");
  Serial.println("ADS1115 initialized!");

  pinMode(8,OUTPUT);

  pinMode(2, INPUT);
  attachInterrupt(digitalPinToInterrupt(2), gaugeChange, RISING);
}

void loop() {
  // Read voltage from ADC
  float voltage = readADCVoltage();

  // Clear display
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);  // Set text color

  if (voltage < 0.5) {

    digitalWrite(8, HIGH);

    // Display "Sensor error" and the voltage if voltage is less than 0.5V
    display.setTextSize(1);  // Set text size for voltage
    display.setCursor(0, 0);  // Set cursor for voltage display
    display.print("Voltage: ");
    display.print(voltage);    // Print voltage with 3 decimal places
    display.print("V");

    display.setTextSize(2);  // Set larger text size for error message
    display.setCursor(0, 20);  // Set cursor position for "SENSOR ERROR"
    display.print("SENSOR");

    display.setTextSize(3);  // Set larger text size for error message
    display.setCursor(0, 40);  // Set cursor for "ERROR"
    display.print("ERROR");
  } else {

    digitalWrite(8, LOW);
    // Calculate pressure in mbar
    float pressure = calculatePKRPressure(voltage);

    display.setTextSize(1);       // Set text size for voltage
    display.setCursor(0, 0);      // Set cursor position

    // Display voltage
    display.print("Voltage: ");
    display.print(voltage, 2);    // Print voltage with 3 decimal places
    display.print("V");

    // Move cursor to the next line for pressure
    display.setCursor(0, 10);    // Set cursor for "Pressure" text

    // Display "Pressure" text (smaller)
    display.setTextSize(1);       
    display.print("Pressure: ");

    // Move cursor down for the pressure value
    display.setCursor(0, 30);    // Set cursor to next line for the pressure value
  
    // Display pressure in scientific notation with formatted mantissa and exponent
    displayScientific(pressure);

    display.setCursor(80, 50);    // Set cursor to next line for the pressure value
  
    // Display "mbar" after the pressure value
    display.setTextSize(1);  // Set text size for "mbar"
    display.print(" mbar");
  }

  display.drawBitmap(96, 0,temp_icon, 32, 32, WHITE);

  // Update OLED screen
  display.display();

  // Wait for the next update interval
  delay(measurementInterval);
}

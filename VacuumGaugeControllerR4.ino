#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>
#include <U8g2lib.h>
#include <math.h>

// Vacuum Gauge Controller v2
// Target: Arduino UNO R4 WiFi, ADS1115, SSD1306 + SSD1309 I2C OLEDs,
// one measurement-enable switch, two buttons and three status LEDs.
// Gauge signal: 0-10.5 V -> voltage divider -> ADS1115 A0 (max. about 5.25 V)
//
// IMPORTANT:
// - The main power switch is wired in series with the device power input and
//   therefore has no Arduino pin.
// - MEASUREMENT_ENABLE_PIN only tells the firmware whether measurement is
//   enabled. Physically isolating the gauge signal requires suitable external
//   switch/relay/analogue-switch hardware; never route an unsafe voltage to a
//   digital input.

// Set to true for testing without an ADS1115/gauge. The program will generate
// normal, underrange, overrange and sensor-error voltages automatically.
constexpr bool SIMULATION_MODE = true;

namespace Hardware {
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint8_t SSD1309_ADDRESS = 0x3D;
constexpr uint8_t ADC_ADDRESS = 0x48;
constexpr uint8_t ADC_CHANNEL = 0;

constexpr uint8_t GAUGE_BUTTON_PIN = 2;   // Cycles Edwards WRG / PKR251 / IKR251
constexpr uint8_t RATE_BUTTON_PIN = 3;    // Cycles 1 s / 10 s / 2 min
constexpr uint8_t GREEN_LED_PIN = 4;
constexpr uint8_t YELLOW_LED_PIN = 5;
constexpr uint8_t RED_LED_PIN = 6;
constexpr uint8_t MEASUREMENT_ENABLE_PIN = 7;  // ON connects D7 to GND

// Rtop is connected to the gauge output, Rbottom to GND.
// Gauge voltage = ADC voltage * (Rtop + Rbottom) / Rbottom.
// Change these values to the actual PCB resistor values.
constexpr float DIVIDER_R_TOP_OHM = 10000.0f;
constexpr float DIVIDER_R_BOTTOM_OHM = 10000.0f;
constexpr float DIVIDER_RATIO =
    (DIVIDER_R_TOP_OHM + DIVIDER_R_BOTTOM_OHM) / DIVIDER_R_BOTTOM_OHM;

// Calibration: U_gauge = (U_adc * DIVIDER_RATIO * VOLTAGE_GAIN) + VOLTAGE_OFFSET_V
constexpr float VOLTAGE_GAIN = 1.0000f;
constexpr float VOLTAGE_OFFSET_V = 0.0000f;
}  // namespace Hardware

constexpr uint8_t SCREEN_WIDTH = 128;
constexpr uint8_t SCREEN_HEIGHT = 64;
constexpr int8_t OLED_RESET = -1;
constexpr uint8_t GRAPH_X = 1;
constexpr uint8_t GRAPH_Y = 16;
constexpr uint8_t GRAPH_WIDTH = 126;
constexpr uint8_t GRAPH_HEIGHT = 47;
constexpr uint8_t ADC_AVERAGE_COUNT = 8;
constexpr unsigned long DISPLAY_INTERVAL_MS = 200;
constexpr unsigned long BUTTON_DEBOUNCE_MS = 35;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
U8G2_SSD1309_128X64_NONAME0_1_HW_I2C graphDisplay(
    U8G2_R0, U8X8_PIN_NONE);
Adafruit_ADS1115 ads;

enum class GaugeType : uint8_t { EDWARDS_WRG, PKR251, IKR251, COUNT };
enum class ReadingState : uint8_t {
  OK,
  UNDERRANGE,
  OVERRANGE,
  SENSOR_ERROR_LOW,
  SENSOR_ERROR_HIGH,
  ADC_DISABLED
};

struct Measurement {
  float adcVoltage;
  float gaugeVoltage;
  float pressureMbar;
  ReadingState state;
};

struct Button {
  uint8_t pin;
  bool stableState;
  bool lastRawState;
  unsigned long changedAt;
};

GaugeType gaugeType = GaugeType::EDWARDS_WRG;
const unsigned long sampleIntervalsMs[] = {1000UL, 10000UL, 120000UL};
uint8_t sampleRateIndex = 0;
bool measurementEnabled = false;

float logPressureHistory[GRAPH_WIDTH];
uint8_t historyHead = 0;
uint8_t historyCount = 0;

Measurement currentMeasurement = {0.0f, 0.0f, NAN, ReadingState::SENSOR_ERROR_LOW};
unsigned long lastSampleAt = 0;
unsigned long lastDisplayAt = 0;

Button gaugeButton = {Hardware::GAUGE_BUTTON_PIN, HIGH, HIGH, 0};
Button rateButton = {Hardware::RATE_BUTTON_PIN, HIGH, HIGH, 0};

void updateLeds(ReadingState state);
void drawDisplays();

const __FlashStringHelper* gaugeName(GaugeType type) {
  switch (type) {
    case GaugeType::PKR251: return F("PKR251");
    case GaugeType::IKR251: return F("IKR251");
    case GaugeType::EDWARDS_WRG: return F("EDW WRG");
    default: return F("UNKNOWN");
  }
}

const __FlashStringHelper* shortStateName(ReadingState state) {
  switch (state) {
    case ReadingState::OK: return F("OK");
    case ReadingState::UNDERRANGE: return F("UNDER");
    case ReadingState::OVERRANGE: return F("OVER");
    case ReadingState::SENSOR_ERROR_LOW: return F("ERR LOW");
    case ReadingState::SENSOR_ERROR_HIGH: return F("ERR HIGH");
    case ReadingState::ADC_DISABLED: return F("ADC OFF");
    default: return F("ERROR");
  }
}

float readGaugeVoltage() {
  if (SIMULATION_MODE) {
    // 28-second repeating scenario:
    // 0-18 s: valid triangular pressure sweep
    // 18-21 s: underrange, 21-24 s: overrange, 24-28 s: sensor error
    const unsigned long phaseMs = millis() % 28000UL;
    if (phaseMs >= 24000UL) {
      return gaugeType == GaugeType::EDWARDS_WRG ? 0.8f : 0.3f;
    }
    if (phaseMs >= 21000UL) {
      return gaugeType == GaugeType::EDWARDS_WRG ? 10.08f :
             gaugeType == GaugeType::PKR251 ? 9.0f : 10.3f;
    }
    if (phaseMs >= 18000UL) {
      return gaugeType == GaugeType::EDWARDS_WRG ? 1.8f : 1.0f;
    }

    float fraction = static_cast<float>(phaseMs % 9000UL) / 9000.0f;
    if (phaseMs >= 9000UL) fraction = 1.0f - fraction;
    if (gaugeType == GaugeType::PKR251) return 2.0f + 6.3f * fraction;
    if (gaugeType == GaugeType::IKR251) return 2.0f + 8.0f * fraction;
    return 2.1f + 7.7f * fraction;
  }

  int32_t sum = 0;
  for (uint8_t i = 0; i < ADC_AVERAGE_COUNT; ++i) {
    sum += ads.readADC_SingleEnded(Hardware::ADC_CHANNEL);
  }

  const int16_t averageCounts = static_cast<int16_t>(sum / ADC_AVERAGE_COUNT);
  const float adcVoltage = ads.computeVolts(averageCounts);
  return adcVoltage * Hardware::DIVIDER_RATIO * Hardware::VOLTAGE_GAIN +
         Hardware::VOLTAGE_OFFSET_V;
}

ReadingState classifyVoltage(float voltage, GaugeType type) {
  if (type == GaugeType::EDWARDS_WRG) {
    if (voltage < 1.5f) return ReadingState::SENSOR_ERROR_LOW;
    if (voltage < 2.0f) return ReadingState::UNDERRANGE;
    if (voltage <= 10.0f) return ReadingState::OK;
    if (voltage <= 10.15f) return ReadingState::OVERRANGE;
    return ReadingState::SENSOR_ERROR_HIGH;
  }

  if (voltage < 0.5f) return ReadingState::SENSOR_ERROR_LOW;

  if (type == GaugeType::PKR251) {
    if (voltage < 1.82f) return ReadingState::UNDERRANGE;
    if (voltage <= 8.6f) return ReadingState::OK;
    if (voltage <= 9.5f) return ReadingState::OVERRANGE;
    return ReadingState::SENSOR_ERROR_HIGH;
  }

  // Pfeiffer IKR251 manual: 1.8-8.5 V measurement, 8.5-10.5 V overrange.
  if (voltage < 1.8f) return ReadingState::UNDERRANGE;
  if (voltage <= 8.5f) return ReadingState::OK;
  if (voltage <= 10.5f) return ReadingState::OVERRANGE;
  return ReadingState::SENSOR_ERROR_HIGH;
}

float voltageToPressureMbar(float voltage, GaugeType type) {
  switch (type) {
    case GaugeType::PKR251:
      // Manual: p[hPa/mbar] = 10^(1.667*U - 11.33)
      return powf(10.0f, 1.667f * voltage - 11.33f);
    case GaugeType::IKR251:
      // Manual: p[hPa/mbar] = 10^(U - 10.5)
      return powf(10.0f, voltage - 10.5f);
    case GaugeType::EDWARDS_WRG:
      // Manual: p[mbar] = 10^(1.5*U - 12)
      return powf(10.0f, 1.5f * voltage - 12.0f);
    default:
      return NAN;
  }
}

Measurement takeMeasurement() {
  if (!measurementEnabled) {
    return {0.0f, 0.0f, NAN, ReadingState::ADC_DISABLED};
  }

  Measurement result;
  result.gaugeVoltage = readGaugeVoltage();
  result.adcVoltage = (result.gaugeVoltage - Hardware::VOLTAGE_OFFSET_V) /
                      (Hardware::DIVIDER_RATIO * Hardware::VOLTAGE_GAIN);
  result.state = classifyVoltage(result.gaugeVoltage, gaugeType);
  result.pressureMbar = voltageToPressureMbar(result.gaugeVoltage, gaugeType);
  return result;
}

void clearHistory() {
  historyHead = 0;
  historyCount = 0;
  for (uint8_t i = 0; i < GRAPH_WIDTH; ++i) logPressureHistory[i] = NAN;
}

void addHistory(float pressureMbar, ReadingState state) {
  logPressureHistory[historyHead] =
      (state == ReadingState::OK && pressureMbar > 0.0f) ? log10f(pressureMbar) : NAN;
  historyHead = (historyHead + 1) % GRAPH_WIDTH;
  if (historyCount < GRAPH_WIDTH) ++historyCount;
}

bool buttonPressed(Button& button, unsigned long now) {
  const bool raw = digitalRead(button.pin);
  if (raw != button.lastRawState) {
    button.lastRawState = raw;
    button.changedAt = now;
  }

  if ((now - button.changedAt) >= BUTTON_DEBOUNCE_MS && raw != button.stableState) {
    button.stableState = raw;
    return button.stableState == LOW;
  }
  return false;
}

void updateButtons(unsigned long now) {
  if (buttonPressed(gaugeButton, now)) {
    gaugeType = static_cast<GaugeType>(
        (static_cast<uint8_t>(gaugeType) + 1) % static_cast<uint8_t>(GaugeType::COUNT));
    clearHistory();
    currentMeasurement = takeMeasurement();
    if (measurementEnabled) {
      addHistory(currentMeasurement.pressureMbar, currentMeasurement.state);
    }
  }

  if (buttonPressed(rateButton, now)) {
    sampleRateIndex = (sampleRateIndex + 1) % 3;
  }
}

void updateMeasurementSwitch(unsigned long now) {
  (void)now;
  const bool enabledNow =
      digitalRead(Hardware::MEASUREMENT_ENABLE_PIN) == LOW;
  if (enabledNow == measurementEnabled) return;

  measurementEnabled = enabledNow;
  clearHistory();

  if (measurementEnabled) {
    currentMeasurement = takeMeasurement();
    addHistory(currentMeasurement.pressureMbar, currentMeasurement.state);
    lastSampleAt = millis();
    Serial.println(F("measurement=ON"));
  } else {
    currentMeasurement = {0.0f, 0.0f, NAN, ReadingState::ADC_DISABLED};
    Serial.println(F("measurement=OFF"));
  }

  updateLeds(currentMeasurement.state);
  drawDisplays();
}

void updateLeds(ReadingState state) {
  if (state == ReadingState::ADC_DISABLED) {
    digitalWrite(Hardware::GREEN_LED_PIN, LOW);
    digitalWrite(Hardware::YELLOW_LED_PIN, LOW);
    digitalWrite(Hardware::RED_LED_PIN, LOW);
    return;
  }

  const bool error = state == ReadingState::SENSOR_ERROR_LOW ||
                     state == ReadingState::SENSOR_ERROR_HIGH;
  const bool warning = state == ReadingState::UNDERRANGE ||
                       state == ReadingState::OVERRANGE;
  digitalWrite(Hardware::GREEN_LED_PIN, !error && !warning);
  digitalWrite(Hardware::YELLOW_LED_PIN, warning);
  digitalWrite(Hardware::RED_LED_PIN, error);
}

void printPressure(float pressure) {
  if (!isfinite(pressure) || pressure <= 0.0f) {
    display.print(F("---"));
    return;
  }
  const int exponent = static_cast<int>(floorf(log10f(pressure)));
  const float mantissa = pressure / powf(10.0f, exponent);
  display.print(mantissa, 2);
  display.print(F("E"));
  if (exponent >= 0) display.print(F("+"));
  display.print(exponent);
}

void drawGraphData() {
  graphDisplay.drawFrame(GRAPH_X, GRAPH_Y, GRAPH_WIDTH + 1, GRAPH_HEIGHT + 1);
  if (historyCount < 2) return;

  float minLog = INFINITY;
  float maxLog = -INFINITY;
  for (uint8_t i = 0; i < historyCount; ++i) {
    const uint8_t index = (historyHead + GRAPH_WIDTH - historyCount + i) % GRAPH_WIDTH;
    const float value = logPressureHistory[index];
    if (isfinite(value)) {
      if (value < minLog) minLog = value;
      if (value > maxLog) maxLog = value;
    }
  }
  if (!isfinite(minLog) || !isfinite(maxLog)) return;
  if ((maxLog - minLog) < 1.0f) {
    const float center = (minLog + maxLog) * 0.5f;
    minLog = center - 0.5f;
    maxLog = center + 0.5f;
  }

  bool havePrevious = false;
  int16_t previousX = 0;
  int16_t previousY = 0;
  for (uint8_t i = 0; i < historyCount; ++i) {
    const uint8_t index = (historyHead + GRAPH_WIDTH - historyCount + i) % GRAPH_WIDTH;
    const float value = logPressureHistory[index];
    const int16_t x = GRAPH_X + 1 +
        (static_cast<uint16_t>(i) * (GRAPH_WIDTH - 2)) / (GRAPH_WIDTH - 1);

    if (!isfinite(value)) {
      havePrevious = false;
      continue;
    }

    const float normalized = (value - minLog) / (maxLog - minLog);
    const int16_t y = GRAPH_Y + GRAPH_HEIGHT - 1 -
        static_cast<int16_t>(normalized * (GRAPH_HEIGHT - 2));
    if (havePrevious) graphDisplay.drawLine(previousX, previousY, x, y);
    previousX = x;
    previousY = y;
    havePrevious = true;
  }
}

void drawSmallDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print(gaugeName(gaugeType));
  display.setCursor(72, 0);
  if (measurementEnabled) {
    display.print(currentMeasurement.gaugeVoltage, 2);
    display.print(F("V"));
  } else {
    display.print(F("--V"));
  }

  display.setCursor(0, 14);
  if (!measurementEnabled) {
    display.setTextSize(2);
    display.print(F("ADC OFF"));
  } else if (currentMeasurement.state == ReadingState::OK) {
    display.setTextSize(2);
    printPressure(currentMeasurement.pressureMbar);
    display.setTextSize(1);
    display.setCursor(0, 38);
    display.print(F("mbar"));
  } else {
    display.setTextSize(2);
    display.print(shortStateName(currentMeasurement.state));
  }

  display.setTextSize(1);
  display.setCursor(0, 54);
  display.print(F("Sample: "));
  if (sampleRateIndex == 0) display.print(F("1s"));
  else if (sampleRateIndex == 1) display.print(F("10s"));
  else display.print(F("2min"));
  display.setCursor(78, 54);
  display.print(shortStateName(currentMeasurement.state));

  display.display();
}

void drawLargeGraphDisplay() {
  graphDisplay.firstPage();
  do {
    graphDisplay.setFont(u8g2_font_5x7_tf);
    graphDisplay.setCursor(1, 8);
    graphDisplay.print(gaugeName(gaugeType));
    graphDisplay.setCursor(45, 8);
    graphDisplay.print(F("P:"));
    if (!measurementEnabled) {
      graphDisplay.print(F("ADC OFF"));
    } else if (currentMeasurement.state == ReadingState::OK) {
      graphDisplay.print(currentMeasurement.pressureMbar, 2);
    } else {
      graphDisplay.print(shortStateName(currentMeasurement.state));
    }
    graphDisplay.setCursor(1, 15);
    graphDisplay.print(F("log10(P) history"));
    drawGraphData();
  } while (graphDisplay.nextPage());
}

void drawDisplays() {
  drawSmallDisplay();
  drawLargeGraphDisplay();
}

void printSerial(const Measurement& measurement) {
  Serial.print(F("gauge="));
  Serial.print(gaugeName(gaugeType));
  Serial.print(F(", adc_V="));
  Serial.print(measurement.adcVoltage, 4);
  Serial.print(F(", gauge_V="));
  Serial.print(measurement.gaugeVoltage, 4);
  Serial.print(F(", pressure_mbar="));
  if (isfinite(measurement.pressureMbar)) Serial.print(measurement.pressureMbar, 8);
  else Serial.print(F("nan"));
  Serial.print(F(", state="));
  Serial.println(shortStateName(measurement.state));
}

void setup() {
  Serial.begin(115200);

  pinMode(Hardware::GAUGE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(Hardware::RATE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(Hardware::MEASUREMENT_ENABLE_PIN, INPUT_PULLUP);
  pinMode(Hardware::GREEN_LED_PIN, OUTPUT);
  pinMode(Hardware::YELLOW_LED_PIN, OUTPUT);
  pinMode(Hardware::RED_LED_PIN, OUTPUT);

  Wire.begin();
  Wire.setClock(400000UL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, Hardware::OLED_ADDRESS)) {
    Serial.println(F("ERROR: OLED initialization failed"));
    while (true) {
      digitalWrite(Hardware::RED_LED_PIN, !digitalRead(Hardware::RED_LED_PIN));
      delay(250);
    }
  }

  // U8g2 uses an 8-bit I2C address, therefore the 7-bit address is shifted.
  graphDisplay.setI2CAddress(Hardware::SSD1309_ADDRESS << 1);
  // Page-buffer mode also keeps display updates memory-efficient.
  graphDisplay.begin();

  if (!SIMULATION_MODE) {
    if (!ads.begin(Hardware::ADC_ADDRESS)) {
      display.clearDisplay();
      display.setTextColor(SSD1306_WHITE);
      display.setTextSize(2);
      display.setCursor(0, 15);
      display.println(F("ADS1115"));
      display.println(F("ERROR"));
      display.display();
      while (true) {
        digitalWrite(Hardware::RED_LED_PIN, !digitalRead(Hardware::RED_LED_PIN));
        delay(250);
      }
    }

    // +/-6.144 V full-scale, 0.1875 mV/bit. Ensure the ADS1115 supply and
    // divider keep A0 below the ADC module's absolute input-voltage limit.
    ads.setGain(GAIN_TWOTHIRDS);
    ads.setDataRate(RATE_ADS1115_128SPS);
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(4, 20);
    display.println(F("SIMULATION"));
    display.display();
    delay(800);
  }

  clearHistory();
  measurementEnabled =
      digitalRead(Hardware::MEASUREMENT_ENABLE_PIN) == LOW;
  currentMeasurement = takeMeasurement();
  if (measurementEnabled) {
    addHistory(currentMeasurement.pressureMbar, currentMeasurement.state);
  }
  updateLeds(currentMeasurement.state);
  printSerial(currentMeasurement);
  drawDisplays();
  lastSampleAt = millis();
  lastDisplayAt = millis();
}

void loop() {
  const unsigned long now = millis();
  updateButtons(now);
  updateMeasurementSwitch(now);

  if (measurementEnabled &&
      now - lastSampleAt >= sampleIntervalsMs[sampleRateIndex]) {
    lastSampleAt = now;
    currentMeasurement = takeMeasurement();
    addHistory(currentMeasurement.pressureMbar, currentMeasurement.state);
    updateLeds(currentMeasurement.state);
    printSerial(currentMeasurement);
  }

  if (now - lastDisplayAt >= DISPLAY_INTERVAL_MS) {
    lastDisplayAt = now;
    drawDisplays();
  }
}

#include <Arduino.h>
#include "BluetoothSerial.h"

// Hardware Pin Configuration
const int ledPin = 18;       // Pin connected to the resistor and LED
const int pwmChannel = 0;    // PWM channel for ledc
const int pwmFreq = 5000;    // 5 kHz PWM Frequency
const int pwmResolution = 8; // 8-bit resolution (0 to 255)

// Global brightness tracking state
int currentBrightness = 10;
const int stepSize = 5;     // How much brightness changes per arrow tap

BluetoothSerial SerialBT;
String inputBuffer;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Set up the ESP32 PWM channel
  ledcSetup(pwmChannel, pwmFreq, pwmResolution);
  ledcAttachPin(ledPin, pwmChannel);

  // Initialize Bluetooth Classic
  if (!SerialBT.begin("ESP32_LED_Controller")) {
    Serial.println("Bluetooth failed to start");
  } else {
    Serial.println("Bluetooth active! Pair and open 'BTControl: Arduino ESP32'");
  }
  Serial.print("LED pin: ");
  Serial.println(ledPin);
  Serial.print("PWM channel: ");
  Serial.println(pwmChannel);

  // Initialize LED to off
  ledcWrite(pwmChannel, currentBrightness);
}

void processBrightness(int value) {
  currentBrightness = constrain(value, 0, 255);
  ledcWrite(pwmChannel, currentBrightness);
  Serial.print("Brightness set to: ");
  Serial.println(currentBrightness);
}

void loop() {
  while (SerialBT.available()) {
    char c = SerialBT.read();

    if (c >= '0' && c <= '9') {
      inputBuffer += c;
      Serial.print("Buffered digit: ");
      Serial.println(c);
      continue;
    }

    if (inputBuffer.length() > 0) {
      int sliderValue = inputBuffer.toInt();
      inputBuffer = "";
      if (sliderValue >= 0 && sliderValue <= 255) {
        processBrightness(sliderValue);
      }
    }

    if (c == '\r' || c == '\n') {
      continue;
    }

    Serial.print("BT recv: ");
    Serial.print((int)c);
    Serial.print(" ('");
    Serial.print(c);
    Serial.println("')");

    switch (c) {
      case 'F':
      case 'U':
        processBrightness(currentBrightness + stepSize);
        break;

      case 'B':
      case 'D':
      case 'L':
        processBrightness(currentBrightness - stepSize);
        break;

      case 'R':
        processBrightness(currentBrightness + stepSize);
        break;

      case 'S':
        // Ignore stop/release signal so the current brightness remains unchanged.
        Serial.println("Release command: keeping current brightness");
        break;

      default:
        Serial.print("Ignored char: ");
        Serial.println(c);
        break;
    }
  }

  delay(10);
}

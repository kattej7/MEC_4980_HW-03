// Libraries
#include <Wire.h>
#include <PID_v1.h>
#include <Arduino.h>
#include <stdint.h>
#include "SCMD.h"
#include "SCMD_config.h"
#include <SparkFun_Qwiic_OLED.h>
#include <SPI.h>

// Pins
int LDR_PIN = A5;
int pinButtonUp = A2;
int pinButtonDown = A1;

// Motor + Encoder Settings
int slots = 15;        
int thresholdValue = 2900; 
int MaxPWM = 255;
int MinPWM = 0;
float targetRPM = 40.0;

// PID Variables 
double measuredRPM = 0;
double rpmFiltered = 0; 
double pidOutput = 0;
double setpoint = targetRPM;
double Kp = 1.0, Ki = 0.5, Kd = 0.05; 
PID myPID(&measuredRPM, &pidOutput, &setpoint, Kp, Ki, Kd, DIRECT);

SCMD myMotorDriver;

QwiicMicroOLED myOLED;
int yoffset;

bool lastLight = false;
unsigned long pulseCount = 0;
unsigned long lastTime = 0;
unsigned long sampleTime = 200; 
bool motorReady = false;

void setup()
{
  Serial.begin(115200);
  Serial.println("Starting sketch...");

  myMotorDriver.settings.commInterface = I2C_MODE;
  myMotorDriver.settings.I2CAddress = 0x5D;
  myMotorDriver.settings.chipSelectPin = 10;

  while (myMotorDriver.begin() != 0xA9)
  {
    Serial.println("ID mismatch, trying again...");
    delay(500);
  }

  while (!myMotorDriver.ready())
    ;
  myMotorDriver.enable();
  Serial.println("Motor driver ready.");

  pinMode(pinButtonUp, INPUT_PULLDOWN);
  pinMode(pinButtonDown, INPUT_PULLDOWN);

  if (!myOLED.begin())
  {
    Serial.println("- OLED Begin Failed");
    while (1)
      ;
  }
  yoffset = (myOLED.getHeight() - myOLED.getFont()->height) / 2;
  myOLED.erase();
  myOLED.display();

  // PID setup
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(MinPWM, MaxPWM);

  Serial.println("Setup complete");
}


void loop()
{
  static unsigned long startTime = millis();

  if (!motorReady)
  {
    myMotorDriver.setDrive(0, 1, 60);
    if (millis() - startTime > 2000)
    {
      myMotorDriver.setDrive(0, 1, 0);
      motorReady = true;
      pulseCount = 0;
      lastTime = millis();
      rpmFiltered = 0;
      Serial.println("Motor initialized");
    }
    delay(10);
    return;
  }

  int sensor = analogRead(LDR_PIN);
  bool lightNow = (sensor > thresholdValue);
  if (lightNow && !lastLight)
    pulseCount++;
  lastLight = lightNow;

  static bool prevUp = false;
  static bool prevDown = false;
  bool currUp = !digitalRead(pinButtonUp);
  bool currDown = !digitalRead(pinButtonDown);

  if (currUp && !prevUp)
  {
    targetRPM++;
  }
  if (currDown && !prevDown)
  {
    targetRPM--;
  }
  targetRPM = constrain(targetRPM, 0, 100);

  prevUp = currUp;
  prevDown = currDown;


  if (millis() - lastTime >= sampleTime)
  {
    unsigned long now = millis();
    double dt = (now - lastTime) / 1000.0;
    double newRPM = (pulseCount / (double)slots) * (60.0 / dt);
    pulseCount = 0;
    lastTime = now;


    rpmFiltered = 0.8 * rpmFiltered + 0.2 * newRPM;
    measuredRPM = rpmFiltered;


    if (targetRPM < 5 && measuredRPM < 5)
    {
      myMotorDriver.setDrive(0, 1, 0);
    }
    else
    {

      setpoint = targetRPM;
      myPID.Compute();
      int driveValue = constrain((int)pidOutput, MinPWM, MaxPWM);
      myMotorDriver.setDrive(0, 1, driveValue);
    }

    myOLED.erase();
    char line1[30];
    char line2[30];
    sprintf(line1, "Target: %.1f", targetRPM);
    sprintf(line2, "RPM: %.1f", measuredRPM);
    myOLED.text(3, yoffset - 10, line1);
    myOLED.text(3, yoffset + 10, line2);
    myOLED.display();
  }

  delay(5);
}

#include <Wire.h>
#include <PID_v1.h>
#include <Arduino.h>
#include <stdint.h>
#include "SCMD.h"
#include "SCMD_config.h"
#define MICRO
int LDR_PIN = A5;
#include <stdint.h>
#include <SparkFun_Qwiic_OLED.h>
#if defined(TRANSPARENT)
QwiicTransparentOLED myOLED;
const char *deviceName = "Transparent OLED";
#elif defined(NARROW)
QwiicNarrowOLED myOLED;
const char *deviceName = "Narrow OLED";
#else
QwiicMicroOLED myOLED;
const char *deviceName = "Micro OLED";
#endif
int yoffset;
int LEDPIN = A3;
int Max = 255;
int Min = 0;
SCMD myMotorDriver;
#include <SPI.h>

float targetRPM = 20.0;
char degreeSys[] = "C";

int pinButtonUp = A2;
int pinButtonDown = A1;
int LED = A3;

bool prevPressed = false;
bool prevUp = false;
bool prevDown = false;

void setup()
{
  Serial.begin(9600);

  Serial.println("Starting sketch.");

  myMotorDriver.settings.commInterface = I2C_MODE;

  myMotorDriver.settings.I2CAddress = 0x5D;
  myMotorDriver.settings.chipSelectPin = 10;

  while (myMotorDriver.begin() != 0xA9)
  {
    Serial.println("ID mismatch, trying again");
    delay(500);
  }
  Serial.println("ID matches 0xA9");

  Serial.print("Waiting for enumeration...");
  while (myMotorDriver.ready() == false)
    ;
  Serial.println("Done.");
  Serial.println();

  while (myMotorDriver.busy())
    ;
  myMotorDriver.enable();

  Serial.println();

  pinMode(pinButtonUp, INPUT_PULLDOWN);
  pinMode(pinButtonDown, INPUT_PULLDOWN);
  pinMode(LED, OUTPUT);

  delay(100);
  Serial.println("Test");

  if (!myOLED.begin())
  {
    Serial.println("- Device Begin Failed");
    while (1)
      ;
  }

  yoffset = (myOLED.getHeight() - myOLED.getFont()->height) / 2;

  delay(100);
  //digitalWrite(LED, HIGH);
}


void loop()
{  digitalWrite(LED, HIGH);
  int sensorValue = analogRead(LDR_PIN);
  bool currUp = !digitalRead(pinButtonUp);
  bool currDown = !digitalRead(pinButtonDown);
  char myNewText[50];
 myMotorDriver.setDrive(0, 1, Max);
  delay(1000);
  myMotorDriver.setDrive(0, 1, Min);
  delay(1000);

  myMotorDriver.setDrive(0, 0, Max);
  delay(1000);
  myMotorDriver.setDrive(0, 1, Min);
  delay(1000);

    if (currUp && !prevUp)
    {
      targetRPM++;
    }
    else if (currDown && !prevDown)
    {
      targetRPM--;
    }
Serial.println(sensorValue);
    
    sprintf(myNewText, "RPMtar: %.1f", targetRPM);
    
    myOLED.erase();
    myOLED.text(3, yoffset, myNewText);
    myOLED.display();

  prevUp = currUp;
  prevDown = currDown;
  delay(50);
}
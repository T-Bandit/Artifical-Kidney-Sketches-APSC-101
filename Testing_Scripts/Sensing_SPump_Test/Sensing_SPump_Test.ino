/*

Author : Torrin Brandt
Purpose : Test Program for Sensing and Spump States
Date Started : Nov 24th 2026
Date Ended : Nov 24th 2026
Program : C++

*/

//libraries 
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <AFMotor.h>
#include <Servo.h>
#include "GravityTDS.h"

//OLED Constants
#define SCREEN_WIDTH 128 // OLED display width, in pixels. 
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
#define OLED_I2C_ADDRESS 0x3C // !!IMPORTANT!!: If OLED does not show any text, switch this value to 0x3D

//Emergency stop 
const int emergencyStopPin = 18;// SET TO PIN FOR EMERGENCY STOP
volatile bool emergency = false; //variable for emergency button has been pressed 

//Timer variable
unsigned long time = 0;
double timeS = 0;

//tds variables
float tdsReading;
GravityTDS tds;

//S-Pump
AF_DCMotor spump(2);//set S-Pump to M3
const unsigned long SPUMP_TIME = 50000; //time for S-Pump to fully pass liquid to mixing chamber, in milliseconds

void setup() {

  Serial.begin(9600);

  //emergency stop
  pinMode(emergencyStopPin,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(emergencyStopPin), emergencyStop, LOW);

  /* This section is used to initilize the OLED Display. If the display.begin() fails, it locks the setup into a loop.
  * You dont need to change anything. You can use this section of the code as is.
  * If you don't see anything on the screen, change the OLED_I2C_ADDRESS defined above to 0x3D 
  */
  if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) 
  { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever if the OLED did not initialize
  }

  //TDS sensor setup
  tds.setPin(A2); //set pin for tds sensor
  tds.setAref(5.0); //set voltage DO NOT CHANGE
  tds.setAdcRange(1024); //DO NOT CHANGE
  tds.begin();

  //S-Pump Speed
  spump.setSpeed(255);

  emergency = false;
}

//main
void loop() {

  if(!emergency){
    time = millis();
    timeS = time/1000.0;
    spump.run(FORWARD);
  }
  else{
    spump.run(RELEASE);
  }

  //update TDS reading
  tds.update();
  tdsReading = tds.getTdsValue();

  //clear display
  display.clearDisplay(); 

  //display TDS info on OLED
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);  //The Display is a 128x64 display. Top left corner is (0,0), bottom right corner is (128,64)
  display.println(F("-RunTime-"));  
  display.setTextSize(1); 
  display.println(timeS);  
  display.print(F("\nTDS: "));
  display.println(tdsReading);    
  display.display();

}

/*
  Function to emergency stop, sets flag variable to true
*/
void emergencyStop(){
  emergency = true;
}
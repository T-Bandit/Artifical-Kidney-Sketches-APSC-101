/*

Author : Torrin Brandt
Purpose : Testing Program for Dispenser 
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

//servo for dispense
Servo servo;
int servo_pos = 0; // variable for position of servo in degrees (0-180)
int turnCount = 0; //counter for how many times the dispenser has rotated fully

void setup() {

  Serial.begin(9600);

  //servo
  servo.attach(9);

  //emergency stop
  pinMode(emergencyStopPin,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(emergencyStopPin), emergencyStop, FALLING);

  /* This section is used to initilize the OLED Display. If the display.begin() fails, it locks the setup into a loop.
  * You dont need to change anything. You can use this section of the code as is.
  * If you don't see anything on the screen, change the OLED_I2C_ADDRESS defined above to 0x3D 
  */
  if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) 
  { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever if the OLED did not initialize
  }

  emergency = false;
}

//main
void loop() {

  if(!emergency){
    if (turnCount < 1){//if dispenser has not dispensed enough (counted through number of turns)
      for (servo_pos = 0; servo_pos <= 180; servo_pos += 1){//loop to rotate servo forward 180 degrees with delay
        servo.write(servo_pos);
          if(emergency){
            break;
          }
        delay(20);
      }
      if(!emergency){
        for (servo_pos = 180; servo_pos >= 0; servo_pos -= 1){//loop to rotate servo backwards 180 degrees with delay
        servo.write(servo_pos);
          if(emergency){
            break;
          }
        delay(20);
        }
        turnCount++;
      }
      
    }
    else{
      emergency = true;
    }
  }
  else{
    
  }

  //clear display
  display.clearDisplay(); 

  //display TDS info on OLED
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);  //The Display is a 128x64 display. Top left corner is (0,0), bottom right corner is (128,64)
  display.println(F("-Turn Count-"));   
  display.print(turnCount);
  display.display();  

}

/*
  Function to emergency stop, sets flag variable to true
*/
void emergencyStop(){
  emergency = true;
}

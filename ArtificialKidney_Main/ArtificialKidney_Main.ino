/*
*Author : Torrin Brandt
*Purpose : Code to simulate artifical kidney process with Arduino Mega 2560 with motor shield and actuators and sensors
*Date Started : Oct 27, 2026
*Date Ended : 
*/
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

//setup states for system
#define DONE 0 //for end, when blood is filtered completely
#define READY 1 //for start, when sensing
#define SPUMP 2 // for moving liquid from container 1 to 2
#define DISPENSING 3 //for dispensing
#define MIXING 4 //for mixing
#define FILTER 5 // for moving liquid through filter
#define RETURN 6 //for moving filtered liquid back to initial container
int state = READY;//start state in ready

//variable for cycle number
int cycle = 1;

//tds variables
float tdsReading;
GravityTDS tds;

//set pin for liquid level sensor
int LLpin = 30;

/*
*     ---------PUMPS--------
*/
//S-Pump
AF_DCMotor spump(1);//set S-Pump to M1
const unsigned long SPUMP_TIME = 10000; //time for S-Pump to fully pass liquid to mixing chamber, in milliseconds

//D-Pump/Filter pump
AF_DCMotor dpump(2);//set D-Pump to M2

//P-Pump/Return Pump
AF_DCMotor ppump(4);//set P-Pump to M4
const unsigned long RETURN_TIME = 10000; //Time for P-Pump to completely return liquid to initial container

//---------------End of Pumps----------

//Motor for mixer and mixer boolean
AF_DCMotor mixer(3); //set mixer to M3
bool mixed = false;//tell system that it has not mixed yet to start
const unsigned long MIXING_TIME = 10000; //time for mixer to fully mix, in milliseconds

//servo for dispense
Servo servo;
int servo_pos = 0; // variable for position of servo in degrees (0-180)
int turnCount = 0; //counter for how many times the dispenser has rotated fully
bool forward = true; //variable to keep track of whether or not servo is going forwards or backwards
int s = 0; //variable for counter for servo (no for loop so the display can be updated easier)

//Emergency stop 
const int emergencyStopPin = 18;// SET TO PIN FOR EMERGENCY STOP
volatile bool emergency = false; //variable for emergency button has been pressed 

//timer variable for when actions start
unsigned long startTime = 0;

/*
******SETUP*****
*/
void setup() {

  Serial.begin(9600);

  Serial.println("ARDUINO STARTED");

  //servo
  servo.attach(9);

  //Liquid level sensor
  pinMode(LLpin, INPUT);

  //emergency stop
  pinMode(emergencyStopPin,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(emergencyStopPin), emergencyStop, FALLING);

  //Dc motor and pump speeds
  mixer.setSpeed(80); //needs to be lower for the stirbar to keep up
  spump.setSpeed(255);
  dpump.setSpeed(255);
  ppump.setSpeed(255);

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
}

/*
*****MAIN LOOP*****
*/
void loop() {

//emergency stop if needed
  if(emergency && state != SPUMP){
    //turn off all motors and pumps
    mixer.run(RELEASE);
    spump.run(RELEASE);
    dpump.run(RELEASE);
    ppump.run(RELEASE);
    while(true){//sticks the system in a loop with nothing in it
    }
  }
  //Test TDS 
  if (state == READY){

    //update TDS reading
    tds.update();
    tdsReading = tds.getTdsValue();

    tdsReading = 500;

    if (tdsReading >= 300){//check if system is done filtering
      state = SPUMP;
    }
    else{
      state = DONE;
    }
  }

  //S-Pump moves liquid from initial container to dispensing/mixing container
  else if (state == SPUMP){
    if (startTime == 0){//if start time hasn't been set yet, set it
      startTime = millis();
    }
    if (millis()-startTime <= SPUMP_TIME){//if liquid is not fully pumped to mixing chamber, based on time
      spump.run(FORWARD);
    }
    else{//if liquid is fully pumped to mixing chamber, based on time
      spump.run(RELEASE);
      startTime = 0;
      emergency = false;
      if(mixed){//if mixing has already happened this run
        state = FILTER;
      }
      else{//if mixing has not happened this run
        state = DISPENSING;
      }
    }
  }

  //Servo dispenses amylase through rotations
  else if (state == DISPENSING){
    if (startTime == 0){//if start time hasn't been set yet, set it
      startTime = millis();
    }
    if (turnCount < 1){//if dispenser has not dispensed enough (counted through number of turns)
      
      if (forward){//rotate servo forward 180 degrees with delay
        servo.write(servo_pos);
        servo_pos += 3;
        if (servo_pos > 180){
          servo_pos = 180;
          forward = false; //switch to backwards rotation
        }
      }
      else{
        servo.write(servo_pos);
        servo_pos -= 3;
        if (servo_pos < 0){
          servo_pos = 0;
          forward = true; //switch to backwards rotation
          turnCount++;//up turn count
        }
      }
    }
    else{//if dispenser has dispensed all needed amylase
      state = MIXING;
      startTime = 0;
    }
  }
  
  //DC motor mixes
  else if (state == MIXING){
    if (startTime == 0){//if start time hasn't been set yet, set it
      startTime = millis();
    }
    if (millis()-startTime <= MIXING_TIME){//if the mixer should still be mixing
      mixer.run(FORWARD); //run mixer motor
    }
    else{//if the mixing time is up
      mixer.run(RELEASE); //stop mixer motor
      state = FILTER;
      startTime = 0;//reset start time
      mixed = true;//make it so the system doesn't mix a second time
    }
  }

  //D-Pump pushes liquid through filter and uses Liquid sensor to stop
  else if(state == FILTER){
    if (startTime == 0){//if start time hasn't been set yet, set it
      startTime = millis();
    }
    if (digitalRead(LLpin)==HIGH){//no water sensed
      dpump.run(FORWARD);
    }
    else{//if water is sensed
      dpump.run(RELEASE); //stop S-Pump
      state = RETURN;
      startTime = 0;
    }
  }

  //P pump trigger forwards
  else if (state == RETURN){
    if (startTime == 0){
      startTime = millis();
    }
    if (millis()-startTime <= RETURN_TIME){//if the pump has not been running long enough to fully return liquid
      ppump.run(BACKWARD); //run the pump forwards (ppump runs both ways so backwards is forwards)
    }
    else{
      ppump.run(RELEASE);
      startTime = 0;
      cycle++;
      state = READY;
    }
  }

  //system is done filtering
  else if(state == DONE){

  }

  //--update display--
  //clear display
  display.clearDisplay(); 
  
  //if tree for display
  if (state != DONE){

    //display info on OLED
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0,0);  //The Display is a 128x64 display. Top left corner is (0,0), bottom right corner is (128,64)
    display.setTextSize(1); 
    display.print(F("\nTDS: "));  
    display.println(tdsReading);  
    display.print(F("Cycle : "));
    display.println(cycle);
    display.print(F("\nState : "));

    if(state == READY){
      display.print(F("Scanning.."));
    }
    else if(state == SPUMP || state == RETURN){
      display.println(F("Pumping.."));
      display.print(F("\nTime elapsed: "));
      float timeS = (millis()-startTime)/1000.0;
      display.print(timeS);
    }
    else if(state == DISPENSING){
      display.println(F("Dispensing.."));
      display.print(F("Turn count: "));
      display.println(turnCount);
      display.print(F("Time elapsed: "));
      float timeS = (millis()-startTime)/1000.0;
      display.print(timeS);
      delay(50);
    }
    else if(state == MIXING){
      display.print(F("Mixing.."));
      display.print(F("\nTime elapsed: "));
      float timeS = (millis()-startTime)/1000.0;
      display.print(timeS);
    }
    else if(state == FILTER){
      display.print(F("Filtering.."));
      display.print(F("\nTime elapsed: "));
      float timeS = (millis()-startTime)/1000.0;
      display.print(timeS);
    }
  }
  else{
    //display TDS info on OLED
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0,0);  //The Display is a 128x64 display. Top left corner is (0,0), bottom right corner is (128,64)
    display.println(F("FILTERING COMPLETE"));   
    display.print(F("\nFinal TDS: "));  
    display.println(tdsReading);  
    display.print(F("\nCycles completed: "));
    display.print(cycle);
  }

  display.display(); // Actually draw everything on the screen.

}

/*
  Function to emergency stop, sets flag variable to true
*/
void emergencyStop(){
  emergency = true;
}
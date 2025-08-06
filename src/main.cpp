#include <Arduino.h>
#include <PS4Controller.h>
#include "kiwiDriver.h"

KiwiController kiwi;

#define boardID 3

// กำหนดขามอเตอร์
#define M1_IN1 26
#define M1_IN2 25
#define M2_IN1 17
#define M2_IN2 16
#define M3_IN1 19
#define M3_IN2 18

#define LEDG 23
#define LEDR 5
#define LEDB 13

// กำหนดช่อง PWM ของ ESP32 (ต้องไม่ซ้ำกัน)
#define CH_M1_IN1 0
#define CH_M1_IN2 1
#define CH_M2_IN1 2
#define CH_M2_IN2 3
#define CH_M3_IN1 4
#define CH_M3_IN2 5

float yPos,xPos;
float pow1,pow2,pow3;
void setMotor(int motor, int speed);

void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);

#if boardID == 1
  PS4.begin("b0:b1:13:9d:29:b0"); // joy no 1
  digitalWrite(LEDR, HIGH);
  digitalWrite(LEDG, LOW);
  digitalWrite(LEDB, LOW);
#elif boardID == 2
  PS4.begin("94:54:c5:b3:66:56"); // joy no 2
  digitalWrite(LEDR, LOW);
  digitalWrite(LEDG, LOW);
  digitalWrite(LEDB, HIGH);
#elif boardID == 3
  PS4.begin("00:17:e7:ac:ed:96"); // joy no 3 black
  digitalWrite(LEDR, LOW);
  digitalWrite(LEDG, HIGH);
  digitalWrite(LEDB, LOW);
#elif boardID == 4
  PS4.begin("b0:b1:13:9d:1d:d2"); // joy White
  digitalWrite(LEDR, HIGH);
  digitalWrite(LEDG, HIGH);
  digitalWrite(LEDB, HIGH);
#endif
  



  Serial.println("Ready.");

  ledcSetup(CH_M1_IN1, 500, 8);
  ledcSetup(CH_M1_IN2, 500, 8);
  ledcSetup(CH_M2_IN1, 500, 8);
  ledcSetup(CH_M2_IN2, 500, 8);
  ledcSetup(CH_M3_IN1, 500, 8);
  ledcSetup(CH_M3_IN2, 500, 8);

  // ผูก channel PWM กับขา
  ledcAttachPin(M1_IN1, CH_M1_IN1);
  ledcAttachPin(M1_IN2, CH_M1_IN2);
  ledcAttachPin(M2_IN1, CH_M2_IN1);
  ledcAttachPin(M2_IN2, CH_M2_IN2);
  ledcAttachPin(M3_IN1, CH_M3_IN1);
  ledcAttachPin(M3_IN2, CH_M3_IN2);


  kiwi.deadzone = 0.30f;    // Ignore stick movement <15%
  kiwi.speedScale = 1.0f;   // Limit max speed to 60%
  kiwi.minPowerThreshold = 1.0f;  // ถ้ามอเตอร์หมุนไม่ออกให้ 25% ขึ้นไปทันที

}

void loop() {

  /*
  motor 1 = Rear wheel power + go right
  motor 2 = front lest power + go back
  motor 3 = front right power + go front

  */
  // Below has all accessible outputs from the controller
  if (PS4.isConnected()) {
    /**
     * Y UP +128
     * Y DOWN -128
     * X left -128
     * X right +128
     */
    
    // Read left stick (movement)
    // float rotate = PS4.LStickX() / 128.0f;  // แปลงเป็น -1..1
    
    float moveX = 0;
    // moveX = PS4.RStickX() / 127.0f;  // แปลงเป็น -1..1
    float moveY = PS4.LStickY(); // แกนกลับเพราะ stickY บนลงล่าง

    // Read right stick (rotation)
    float rotate;
    rotate = PS4.RStickX() / 1.28f;
  
   if(PS4.L2()) { // slide left
      pow1 = -100;
      pow2 = 70;
      pow3 = 70;
    }
    else if(PS4.R2()) {// slide right
      pow1 = 100;
      pow2 = -70;
      pow3 = -70;
    }
    else if(PS4.L1()) { // spin left around wheel 2
      pow1 = 100;
      pow2 = -70;
      pow3 = 100;
    }
    else if(PS4.R1()) {// spin right around wheel 1
      pow1 = -100;
      pow2 = -100;
      pow3 = 70;
    }
    else if(PS4.Left()){
      pow1 = 0;
      pow2 = -100;
      pow3 = 0;
    }
    else if(PS4.Right()) {
      pow1 = 0;
      pow2 = 0;
      pow3 = -100;   
    }
    else if(PS4.Down()) {
      pow1 = -100;
      pow2 = 0;
      pow3 = 0;   
    }
    else if(PS4.Square()) {
      pow1 = 0;
      pow2 = 100;
      pow3 = 0;   
    }
    else if(PS4.Circle()) {
      pow1 = 0;
      pow2 = 0;
      pow3 = 100;   
    }
    else if(PS4.Cross()) {
      pow1 = 100;
      pow2 = 0;
      pow3 = 0;   
    }
    else if((moveY > 20) && (rotate > 20)) {
      pow1 = moveY * -0.0743498691634;
      pow2 = moveY * -0.804246584376;
      pow3 = moveY * 0.800120611861 ;
    }
    else if((moveY < -20) && (rotate < -20)) {
      pow1 = moveY * -0.0743498691634;
      pow2 = moveY * -0.804246584376;
      pow3 = moveY * 0.800120611861 ;
    }
    else if((moveY > 20) && (rotate < 20) && (rotate > -20)) {
      pow1 = moveY * -0.0743498691634;
      pow2 = moveY * -0.804246584376;
      pow3 = moveY * 0.800120611861 ;
    }
    else if((moveY < -20) && (rotate < 20) && (rotate > -20)) {
      pow1 = moveY * -0.0743498691634;
      pow2 = moveY * -0.804246584376;
      pow3 = moveY * 0.800120611861 ;
    }
    else if((moveY > 20) || (moveY < -20)) {
      pow1 = moveY * -0.0743498691634;
      pow2 = moveY * -0.804246584376;
      pow3 = moveY * 0.800120611861 ;
      if(rotate > 20){
        pow3 *= 0.5;
      }
      else if(rotate < -20){
        pow2 *= 0.5;
      }
    }
    else if((rotate > 20) || (rotate < -20)) {
      pow1 = pow2 = pow3 = -rotate /2 ;

    }
    else{
      pow1 = 0;
      pow2 = 0;
      pow3 = 0;
    }
    kiwi.setMotor(1, pow1);
    kiwi.setMotor(2, pow2);
    kiwi.setMotor(3, pow3);
  
    Serial.printf("Pow 1 : %f pow2 : %f pow3 : %f moveY : %f rotate : %f\n", pow1, pow2, pow3,moveY,rotate);
    // float moveX = 0;
    // // moveX = PS4.RStickX() / 127.0f;  // แปลงเป็น -1..1
    // float moveY = PS4.LStickY() / 127.0f; // แกนกลับเพราะ stickY บนลงล่าง

    // // Read right stick (rotation)
    // float rotate;
    // rotate = PS4.RStickX() / 127.0f * 0.6;
    
    // if(PS4.L2()) { // slide left
    //   // Serial.println("L2");
    //   kiwi.drive(0, 1, 0,100);
    // }
    // else if(PS4.R2()) {// slide right
    //   // Serial.println("R2");
    //   kiwi.drive(0, -1, 0,100);
    // }
    // else{
    //   if(PS4.L1()) { //rotate
    //     moveX = -moveY;
    //   }
    //   else if(PS4.R1()) {
    //     moveX = moveY;
    //   }
    //   kiwi.drive(moveY, moveX, rotate,100);
          
    // }
    // // Send motor outputs
    // kiwi.updateMotors();

    // // Debug info
    // Serial.printf("M1: %.1f M2: %.1f M3: %.1f\n",
    //               kiwi.motorPower1, kiwi.motorPower2, kiwi.motorPower3);
    // Serial.printf("LY: %d LX: %d RY: %d\n",PS4.LStickY(),PS4.LStickX(),PS4.RStickX());
    
    delay(20);
  }
}



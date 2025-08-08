#include <Arduino.h>
#include <PS4Controller.h>
#include "kiwiDriver.h"
#include <esp_bt.h>
#include <esp_bt_main.h>
#include <esp_bt_device.h>
#include <esp_gap_bt_api.h>
#include <esp_err.h>

KiwiController kiwi;

#define boardID 3
#define clearBTList 0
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

#define CH_LEDR 6
#define CH_LEDG 7
#define CH_LEDB 8

float yPos,xPos;
float pow1,pow2,pow3;
void setMotor(int motor, int speed);

void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);

  ledcSetup(CH_LEDR, 1000, 8);
  ledcSetup(CH_LEDG, 1000, 8);
  ledcSetup(CH_LEDB, 1000, 8);
  ledcAttachPin(LEDR, CH_LEDR);
  ledcAttachPin(LEDG, CH_LEDG);
  ledcAttachPin(LEDB, CH_LEDB);
#if clearBTList
  uint8_t pairedDeviceBTAddr[20][6];
  PS4.begin(); // เริ่มต้น PS4 Controller
  int count = esp_bt_gap_get_bond_device_num();
  esp_bt_gap_get_bond_device_list(&count, pairedDeviceBTAddr);
  for(int i =0; i < count; i++) {
    esp_bt_gap_remove_bond_device(pairedDeviceBTAddr[i]);
    
  }
  PS4.end();
  delay(1000);
#endif
  Serial.println("PS4 Controller started.");
  
  // กำหนดขา PWM สำหรับมอเตอร์
  ledcSetup(CH_M1_IN1, 50, 8);
  ledcSetup(CH_M1_IN2, 50, 8);
  ledcSetup(CH_M2_IN1, 50, 8);
  ledcSetup(CH_M2_IN2, 50, 8);
  ledcSetup(CH_M3_IN1, 50, 8);
  ledcSetup(CH_M3_IN2, 50, 8);
#if boardID == 1
  PS4.begin("b0:b1:13:9d:29:b0"); // joy no 1
  ledcWrite(CH_LEDR, 128);
  ledcWrite(CH_LEDG, 0);
  ledcWrite(CH_LEDB, 0);
#elif boardID == 2
  PS4.begin("94:54:c5:b3:66:56"); // joy no 2
  ledcWrite(CH_LEDR, 128);
  ledcWrite(CH_LEDG, 128);
  ledcWrite(CH_LEDB, 0);
#elif boardID == 3
  PS4.begin("00:17:e7:ac:ed:96"); // joy no 3 black
  ledcWrite(CH_LEDR, 0);
  ledcWrite(CH_LEDG, 128);
  ledcWrite(CH_LEDB, 128);
#elif boardID == 4
  PS4.begin("b0:b1:13:9d:1d:d2"); // joy White
  ledcWrite(CH_LEDR, 0);
  ledcWrite(CH_LEDG, 0);
  ledcWrite(CH_LEDB, 128);
  
#endif
  



  Serial.println("Ready.");

  ledcSetup(CH_M1_IN1, 50, 8);
  ledcSetup(CH_M1_IN2, 50, 8);
  ledcSetup(CH_M2_IN1, 50, 8);
  ledcSetup(CH_M2_IN2, 50, 8);
  ledcSetup(CH_M3_IN1, 50, 8);
  ledcSetup(CH_M3_IN2, 50, 8);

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
  motor 2 = front left power + go back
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
    if(moveY > 80)moveY = 80;
    else if(moveY < -80) moveY = -80;

    
    // Read right stick (rotation)
    float rotate;
    rotate = PS4.RStickX() / 1.28f;
  
   if(PS4.L2()) { // slide left
      pow1 = -70;
      pow2 = 28;
      pow3 = 28;
    }
    else if(PS4.R2()) {// slide right
      pow1 = 70;
      pow2 = -28;
      pow3 = -28;
    }
    else if(PS4.L1()) { // spin left around wheel 2
      pow1 = 70;
      pow2 = -70;
      pow3 = 70;
    }
    else if(PS4.R1()) {// spin right around wheel 1
      pow1 = -70;
      pow2 = -70;
      pow3 = 70;
    }
    else if(moveY > 20)  { // move forward
     
      if(rotate > 20){ // to right x-60, y -127, t 0
        pow1 = moveY * 0.36;
        pow2 = moveY * -1.0;
        pow3 = moveY * 0.3;
      }
      else if(rotate < -20){// to left x60, y -127, t 0
        pow1 = moveY * -0.36;
        pow2 = moveY * -0.3;
        pow3 = moveY * 1.0;
      }
      else{
        // pow1 = moveY * -0.13;
        pow1 = 0;
        pow2 = moveY * -0.8;
        pow3 = moveY * 0.8;
      }
    }
    else if(moveY < -20){ // move backward
      if(rotate < -20){ // to right x-60, y -127, t 0
        pow1 = moveY * 0.36;
        pow2 = moveY * -1.0;
        pow3 = moveY * 0.3;
      }
      else if(rotate > 20){// to left x60, y -127, t 0
        pow1 = moveY * -0.36;
        pow2 = moveY * -0.3;
        pow3 = moveY * 1.0;
      }
      else{
        // pow1 = moveY * -0.13;
        pow1 = 0;
        pow2 = moveY * -0.8;
        pow3 = moveY * 0.8;
      }
    }
    else if((rotate > 20) || (rotate < -20)) {
      pow1 = pow2 = pow3 = -rotate /4 ;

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
    
   
  }
  else {
    Serial.println("PS4 controller not connected.");
    kiwi.setMotor(1, 0);
    kiwi.setMotor(2, 0);
    kiwi.setMotor(3, 0);
  }
   delay(25);
}



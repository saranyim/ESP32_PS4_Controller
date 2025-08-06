#pragma once
#include <Arduino.h>

class KiwiController {
public:
    float motorPower1;  // Rear wheel
    float motorPower2;  // Front-left wheel
    float motorPower3;  // Front-right wheel

    float deadzone;         // Joystick deadzone (0.0 - 1.0)
    float speedScale;       // Overall speed scaling (0.0 - 1.0)
    float minPowerThreshold; // Minimum output power (0-100%)

    KiwiController();

    void drive(float forward, float left, float rotation, float maxOutput = 100.0f);
    void driveVector(float x, float y, float maxOutput = 100.0f);
    void rotateInPlace(float speedPercent);
    void rotateAroundWheel(uint8_t wheelIndex, float speedPercent);
    void updateMotors();
    void setMotor(int motor, int percent);
private:
    void normalize(float maxOutput);
    void applyMinPower();
    float applyDeadzone(float value);
    
    void lockMotor(int motor) ;
};

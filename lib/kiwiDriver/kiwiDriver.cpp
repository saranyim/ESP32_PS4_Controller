#include "kiwiDriver.h"

// PWM Channel Mapping
#define CH_M1_IN1 0
#define CH_M1_IN2 1
#define CH_M2_IN1 2
#define CH_M2_IN2 3
#define CH_M3_IN1 4
#define CH_M3_IN2 5

KiwiController::KiwiController() {
    motorPower1 = motorPower2 = motorPower3 = 0;
    deadzone = 0.1f;
    speedScale = 1.0f;
    minPowerThreshold = 0.0f;  // ปกติปิด (0 = ไม่มี threshold)
}

float KiwiController::applyDeadzone(float value) {
    if (fabs(value) < deadzone) return 0.0f;
    return (value > 0 ? (value - deadzone) : (value + deadzone)) / (1.0f - deadzone);
}

// ปรับค่า power ให้ไม่ต่ำกว่า threshold (ยกเว้น 0)
void KiwiController::applyMinPower() {
    // ตรวจว่ามีมอเตอร์ตัวไหนที่ไม่ใช่ 0 แต่ต่ำกว่า threshold หรือไม่
    bool belowThreshold = false;

    float abs1 = fabs(motorPower1);
    float abs2 = fabs(motorPower2);
    float abs3 = fabs(motorPower3);

    // ถ้ามีค่าหนึ่งค่าต่ำกว่า threshold (แต่ไม่ใช่ 0) ให้หยุดทุกตัว
    if ((abs1 > 0 && abs1 < minPowerThreshold) ||
        (abs2 > 0 && abs2 < minPowerThreshold) ||
        (abs3 > 0 && abs3 < minPowerThreshold)) {
        belowThreshold = true;
    }

    if (belowThreshold) {
        motorPower1 = 0;
        motorPower2 = 0;
        motorPower3 = 0;
    }
}

// ปรับ scale ให้ไม่เกิน maxOutput
void KiwiController::normalize(float maxOutput) {
    float maxVal = max(abs(motorPower1), max(abs(motorPower2), abs(motorPower3)));
    if (maxVal > maxOutput && maxVal > 0) {
        float scale = maxOutput / maxVal;
        motorPower1 *= scale;
        motorPower2 *= scale;
        motorPower3 *= scale;
    }
}

// Drive รวม (Translation + Rotation)
void KiwiController::drive(float forward, float strafe, float rotation, float maxOutput) {
    
    float Vy = applyDeadzone(forward) * speedScale;  // Forward (90°)
    float Vx = applyDeadzone(strafe) * speedScale;   // Strafe (0°)
    float W  = applyDeadzone(rotation) * speedScale;
    if(Vy == 0)
        Vx *= -1;
    // ใช้สูตรเวกเตอร์, จากนั้นกลับเครื่องหมายเพื่อให้ CW = บวก
    motorPower1 = -( -Vx + 0*Vy + W ) * 100.0f * 0.8f;             // Motor1 (180°)
    motorPower2 = -(  0.5f*Vx + 0.866f*Vy + W ) * 100.0f ;   // Motor2 (60°)
    motorPower3 = -(  0.5f*Vx - 0.866f*Vy + W ) * 100.0f ;   // Motor3 (300°)

    normalize(maxOutput);
    applyMinPower();
    Serial.printf("vf: %.1f, vs: %.1f, w: %.1f", forward, strafe, rotation);
    Serial.printf("motorPower1: %.1f, motorPower2: %.1f, motorPower3: %.1f\n", motorPower1, motorPower2, motorPower3);
    // applyMinPower();
}

void KiwiController::driveVector(float x, float y, float maxOutput) {
    drive(x, y, 0.0f, maxOutput);
}

void KiwiController::rotateInPlace(float speedPercent) {
    motorPower1 = speedPercent * speedScale;
    motorPower2 = speedPercent * speedScale;
    motorPower3 = speedPercent * speedScale;
    normalize(100.0f);
    applyMinPower();
}

void KiwiController::lockMotor(int motor) {
    int in1_channel, in2_channel;
    switch (motor) {
        case 1: in1_channel = CH_M1_IN1; in2_channel = CH_M1_IN2; break;
        case 2: in1_channel = CH_M2_IN1; in2_channel = CH_M2_IN2; break;
        case 3: in1_channel = CH_M3_IN1; in2_channel = CH_M3_IN2; break;
        default: return;
    }
    // Brake mode (ทั้งสองขา PWM = 100%)
    ledcWrite(in1_channel, 0);
    ledcWrite(in2_channel, 0);
}

void KiwiController::rotateAroundWheel(uint8_t wheelIndex, float speedPercent) {
    // รีเซ็ตค่ากำลังของล้อทุกตัว
    motorPower1 = motorPower2 = motorPower3 = 0;

    // ล้อ pivot ถูก lock (Brake mode)
    lockMotor(wheelIndex);

    // ล้อที่เหลือ 2 ล้อใช้แรงขับเพื่อหมุน
    switch (wheelIndex) {
        case 1: // Pivot ที่ล้อหลัง
            motorPower2 =  speedPercent * speedScale;
            motorPower3 = -speedPercent * speedScale;
            break;
        case 2: // Pivot ที่ล้อซ้ายหน้า
            motorPower1 =  speedPercent * speedScale;
            motorPower3 = -speedPercent * speedScale;
            break;
        case 3: // Pivot ที่ล้อขวา
            motorPower1 = -speedPercent * speedScale;
            motorPower2 =  speedPercent * speedScale;
            break;
        default:
            break;
    }

    normalize(100.0f);
    applyMinPower();
}
// ส่งค่า PWM ไปมอเตอร์จริง
void KiwiController::setMotor(int motor, int percent) {
    int in1_channel, in2_channel;
    switch (motor) {
        case 1: in1_channel = CH_M1_IN1; in2_channel = CH_M1_IN2; break;
        case 2: in1_channel = CH_M2_IN1; in2_channel = CH_M2_IN2; break;
        case 3: in1_channel = CH_M3_IN1; in2_channel = CH_M3_IN2; break;
        default: return;
    }
    percent = constrain(percent, -100, 100);
    int duty = map(abs(percent), 0, 100, 0, 255);

    if (percent > 0) {
        ledcWrite(in1_channel, duty);
        ledcWrite(in2_channel, 0);
    } else if (percent < 0) {
        ledcWrite(in1_channel, 0);
        ledcWrite(in2_channel, duty);
    } else {
        ledcWrite(in1_channel, 0);
        ledcWrite(in2_channel, 0);
    }
}

void KiwiController::updateMotors() {
    setMotor(1, (int)motorPower1);
    setMotor(2, (int)motorPower2);
    setMotor(3, (int)motorPower3);
}
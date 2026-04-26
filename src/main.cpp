#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <ESP32Servo.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDRESS  0x3C

#define I2C_SDA 32
#define I2C_SCL 33

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define TOUCH_PIN 26

#define SERVO_PIN 25
Servo myServo;

#define CAM_SCL  22
#define CAM_SDA  21
#define CAM_VS   18
#define CAM_HS   19
#define CAM_PLK  17
#define CAM_XLK  5
#define CAM_D7   15
#define CAM_D6   2
#define CAM_D5   14
#define CAM_D4   12
#define CAM_D3   34
#define CAM_D2   35
#define CAM_D1   16
#define CAM_D0   4

enum FaceState {
    FACE_NORMAL,
    FACE_BLINK,
    FACE_HAPPY,
    FACE_SURPRISED,
    FACE_TOUCHED
};

FaceState currentFace = FACE_NORMAL;
FaceState previousFace = FACE_NORMAL;

unsigned long lastBlinkTime = 0;
unsigned long blinkDuration = 150;
unsigned long blinkInterval = 3000;
bool isBlinking = false;

unsigned long faceTimer = 0;
unsigned long faceDuration = 2000;

bool touchActive = false;
bool lastTouchState = false;

int servoAngle = 90;
int servoTarget = 90;

void drawEye(int cx, int cy, int w, int h, bool open) {
  if (open) {
    display.fillEllipse(cx, cy, w, h, SH110X_WHITE);
    // pupil
    display.fillCircle(cx, cy + 1, max(1, h / 3), SH110X_BLACK);
    // shine dot
    display.drawPixel(cx + w / 3, cy - h / 4, SH110X_WHITE);
  } else {
    // closed eye: horizontal line
    display.drawFastHLine(cx - w, cy, w * 2, SH110X_WHITE);
    display.drawFastHLine(cx - w, cy + 1, w * 2, SH110X_WHITE);
  }
}

void drawAngryBrows(int lx, int ly, int rx, int ry) {
  display.drawLine(lx - 6, ly - 4, lx + 6, ly, SH110X_WHITE);
  display.drawLine(rx - 6, ry,     rx + 6, ry - 4, SH110X_WHITE);
}

void drawHappyBrows(int lx, int ly, int rx, int ry) {
  display.drawLine(lx - 5, ly,     lx,     ly - 4, SH110X_WHITE);
  display.drawLine(lx,     ly - 4, lx + 5, ly,     SH110X_WHITE);
  display.drawLine(rx - 5, ry,     rx,     ry - 4, SH110X_WHITE);
  display.drawLine(rx,     ry - 4, rx + 5, ry,     SH110X_WHITE);
}

void drawNeutralBrows(int lx, int ly, int rx, int ry) {
  display.drawFastHLine(lx - 6, ly, 12, SH110X_WHITE);
  display.drawFastHLine(rx - 6, ry, 12, SH110X_WHITE);
}

void drawFaceNormal(bool eyesOpen) {
    display.clearDisplay();

    display.drawRoundRect(14, 4, 100, 56, 16, SH110X_WHITE);

    drawNeutralBrows(40, 18, 88, 18);

    drawEye(40, 30, 10, 8, eyesOpen);
    drawEye(88, 30, 10, 8, eyesOpen);

    display.drawFastHLine(54, 48, 20, SH110X_WHITE);
    display.drawFastHLine(54, 49, 20, SH110X_WHITE);

    display.drawPixel(26, 36, SH110X_WHITE);
    display.drawPixel(28, 37, SH110X_WHITE);
    display.drawPixel(100, 36, SH110X_WHITE);
    display.drawPixel(102, 37, SH110X_WHITE);
 
    display.display();
}

void drawFaceHappy() {
    
}
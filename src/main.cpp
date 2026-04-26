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
    display.fillCircle(cx, cy + 1, max(1, h / 3), SH110X_BLACK);
    display.drawPixel(cx + w / 3, cy - h / 4, SH110X_WHITE);
  } else {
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
  display.clearDisplay();
 
  drawHappyBrows(40, 18, 88, 18);

  for (int i = -8; i <= 8; i++)
  {
    int y = (i * i) / 10;
    display.drawPixel(40 + i, 30 - y + 4, SH110X_WHITE);
    display.drawPixel(88 + i, 30 - y + 4, SH110X_WHITE);
  }
    
  for (int i = -14; i <= 14; i++) {
    int y = (i * i) / 14;
    display.drawPixel(64 + i, 44 + y, SH110X_WHITE);
    display.drawPixel(64 + i, 45 + y, SH110X_WHITE);
  }

  display.drawCircle(24, 38, 5, SH110X_WHITE);
  display.drawCircle(104, 38, 5, SH110X_WHITE);

  display.display();
}

void drawFaceSurprised() {
  display.clearDisplay();


  display.drawFastHLine(34, 14, 12, SH110X_WHITE);
  display.drawFastHLine(82, 14, 12, SH110X_WHITE);

  drawEye(40, 30, 12, 10, true);
  drawEye(88, 30, 12, 10, true);

  display.drawEllipse(64, 48, 6, 5, SH110X_WHITE);

  display.display();
}

void drawFaceTouched() {
  display.clearDisplay();

  drawHappyBrows(40, 18, 88, 18);

  auto drawHeart = [](int cx, int cy) {
    display.fillCircle(cx - 3, cy - 2, 3, SH110X_WHITE);
    display.fillCircle(cx + 3, cy - 2, 3, SH110X_WHITE);
    display.fillTriangle(cx - 6, cy, cx + 6, cy, cx, cy + 6, SH110X_WHITE);
  };

  drawHeart(40, 30);
  drawHeart(88, 30);

  display.drawFastHLine(52, 49, 6, SH110X_WHITE);
  display.drawFastHLine(70, 49, 6, SH110X_WHITE);
  display.drawPixel(58, 50, SH110X_WHITE);
  display.drawPixel(69, 50, SH110X_WHITE);
  display.drawFastHLine(59, 51, 10, SH110X_WHITE);

  display.drawPixel(20, 12, SH110X_WHITE);
  display.drawPixel(21, 11, SH110X_WHITE);
  display.drawPixel(22, 12, SH110X_WHITE);
  display.drawPixel(21, 13, SH110X_WHITE);
 
  display.drawPixel(106, 12, SH110X_WHITE);
  display.drawPixel(107, 11, SH110X_WHITE);
  display.drawPixel(108, 12, SH110X_WHITE);
  display.drawPixel(107, 13, SH110X_WHITE);
 
  display.display();
}

void renderFace() {
  bool eyesOpen = !isBlinking;
  switch (currentFace) {
    case FACE_NORMAL:    drawFaceNormal(eyesOpen);  break;
    case FACE_BLINK:     drawFaceNormal(false);     break;
    case FACE_HAPPY:     drawFaceHappy();            break;
    case FACE_SURPRISED: drawFaceSurprised();        break;
    case FACE_TOUCHED:   drawFaceTouched();          break;
  }
}

void wiggleServo() {
  myServo.write(60);  
  delay(200);
  myServo.write(120); 
  delay(200);
  myServo.write(60);  
  delay(200);
  myServo.write(90);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Hiro curently booting");

  Wire.begin(I2C_SDA, I2C_SCL);

  if (!display.begin(OLED_ADDRESS, true))
  {
    Serial.println("SSD1306 not found");
    while(true) delay(100);
  }

  display.setContrast(255);
  display.clearDisplay();
  display.display();

  pinMode(TOUCH_PIN, INPUT);

  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(90);

  pinMode(CAM_VS,  INPUT);
  pinMode(CAM_HS,  INPUT);
  pinMode(CAM_PLK, INPUT);
  pinMode(CAM_D7,  INPUT);
  pinMode(CAM_D6,  INPUT);
  pinMode(CAM_D5,  INPUT);
  pinMode(CAM_D4,  INPUT);
  pinMode(CAM_D3,  INPUT);
  pinMode(CAM_D2,  INPUT);
  pinMode(CAM_D1,  INPUT);
  pinMode(CAM_D0,  INPUT);

  currentFace = FACE_SURPRISED;
  renderFace();
  delay(1200);
  currentFace = FACE_NORMAL;
  renderFace();

  lastBlinkTime = millis();
}

void loop() {
  unsigned long now = millis();

  bool touched = digitalRead(TOUCH_PIN) == HIGH;

  if (touched && !lastTouchState) {
    Serial.println("Touch detected!");
    currentFace = FACE_TOUCHED;
    faceTimer   = now;
    wiggleServo();
  }
  lastTouchState = touched;

  if (currentFace != FACE_NORMAL && !touched) {
    if (now - faceTimer > faceDuration) {
      currentFace = FACE_NORMAL;
    }
  }

  if (currentFace == FACE_NORMAL) {
    if (!isBlinking && (now - lastBlinkTime > blinkInterval)) {
      isBlinking    = true;
      lastBlinkTime = now;
    }
    if (isBlinking && (now - lastBlinkTime > blinkDuration)) {
      isBlinking    = false;
      lastBlinkTime = now;
      blinkInterval = 2500 + (esp_random() % 2000);
    }
  }

  renderFace();

  delay(30);
}
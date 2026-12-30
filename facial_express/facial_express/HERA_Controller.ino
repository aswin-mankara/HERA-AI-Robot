#include <SPI.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <XPT2046_Touchscreen.h>
#include <ctype.h>
#include <Preferences.h>

// ============================================================
//                    TFT PIN CONFIGURATION
// ============================================================

#define TFT_CS      15
#define TFT_DC      16
#define TFT_RST     2

#define TFT_MOSI    23
#define TFT_MISO    19
#define TFT_SCLK    18

// ============================================================
//                   TOUCH PIN CONFIGURATION
// ============================================================

#define T_CS        17

// ============================================================
//                 ROBOT HARDWARE PINS
// ============================================================

#define ROBOT_TOUCH_PIN 34
#define ULTRASONIC_TRIG_PIN 32
#define ULTRASONIC_ECHO_PIN 35
#define SERVO_LEFT_PIN   26
#define SERVO_RIGHT_PIN  27
#define SERVO_BODY_PIN    4

// ============================================================
//                       SCREEN SIZE
// ============================================================

#define SCREEN_WIDTH   320
#define SCREEN_HEIGHT  240

// ============================================================
//                     TOUCH CALIBRATION
// ============================================================

#define TS_MINX 200
#define TS_MAXX 3900
#define TS_MINY 200
#define TS_MAXY 3900

// ============================================================
//                         SPI
// ============================================================

SPIClass mySPI = SPIClass(VSPI);

// ============================================================
//                       TFT OBJECT
// ============================================================

Adafruit_ST7789 tft = Adafruit_ST7789(
  &mySPI,
  TFT_CS,
  TFT_DC,
  TFT_RST
);

// ============================================================
//                      TOUCH OBJECT
// ============================================================

XPT2046_Touchscreen touch(T_CS);

// ============================================================
//                         COLORS
// ============================================================

#define BG              0x0008
#define HEADER          0x020C
#define CARD            0x0815
#define CARD2           0x1020
#define BORDER          0x18A4

#define NEON_BLUE       0x05FF
#define NEON_CYAN       0x07FF
#define NEON_GREEN      0x07E0
#define NEON_PURPLE     0x801F

#define KEY_ACTIVE      0x03EF

#define WHITE           ST77XX_WHITE
#define BLACK           ST77XX_BLACK
#define RED             ST77XX_RED
#define GREEN           ST77XX_GREEN
#define BLUE            ST77XX_BLUE
#define CYAN            ST77XX_CYAN
#define YELLOW          ST77XX_YELLOW
#define ORANGE          0xFD20

#define DARK_GRAY       0x2104
#define MID_GRAY        0x528A
#define LIGHT_GRAY      0xBDF7

// ============================================================
//                       WIFI VARIABLES
// ============================================================

#define MAX_NETWORKS 20

String wifiNames[MAX_NETWORKS];
int wifiRSSI[MAX_NETWORKS];
bool wifiSecure[MAX_NETWORKS];

int networkCount = 0;

String selectedSSID = "";
String wifiPassword = "";

// ------------------------------------------------------------
// Persistent Wi-Fi credentials
// These are saved in ESP32 non-volatile storage so the
// previously connected network can be used after restart.
// ------------------------------------------------------------
Preferences wifiPreferences;

String savedSSID = "";
String savedPassword = "";

// ============================================================
//                    ROBOT FACE VARIABLES
// ============================================================

// ------------------------------------------------------------
// Servo control uses ESP32 LEDC directly.
// This avoids the ESP32Servo library entirely, so duplicate
// ESP32Servo.cpp / ESP32PWM.cpp files cannot cause linker errors.
// ------------------------------------------------------------
#define SERVO_LEFT_CHANNEL   0
#define SERVO_RIGHT_CHANNEL  1
#define SERVO_BODY_CHANNEL   2
#define SERVO_FREQUENCY      50
#define SERVO_RESOLUTION     16
#define SERVO_MIN_US         500
#define SERVO_MAX_US         2400

void servoWriteAngle(int channel, int angle);

int leftHandPosition = 90;
int rightHandPosition = 90;
int bodyPosition = 90;

unsigned long lastUltrasonicRead = 0;
float robotDistance = 999.0;
bool touchEmotionActive = false;
unsigned long touchEmotionUntil = 0;

enum RobotEmotion
{
  EMOTION_EXCITED,
  EMOTION_SQUISHY,
  EMOTION_CURIOUS
};

RobotEmotion robotEmotion = EMOTION_EXCITED;
unsigned long emotionStartTime = 0;
unsigned long lastFaceFrame = 0;
int excitementFrame = 0;

bool passwordMode = false;
bool connectedScreen = false;

int selectedNetwork = -1;

// ============================================================
//                    KEYBOARD VARIABLES
// ============================================================

bool capsLock = true;
bool showPassword = false;

// ============================================================
//                     SCREEN STATES
// ============================================================

enum ScreenState
{
  SCREEN_WIFI,
  SCREEN_PASSWORD,
  SCREEN_CONNECTED
};

ScreenState currentScreen = SCREEN_WIFI;

// ============================================================
//                  FUNCTION DECLARATIONS
// ============================================================

void showIntroAnimation();

void drawRobotEye(
  int centerX,
  int centerY,
  bool openEye
);

void eyeBlinkAnimation();

void scanWiFi();

void drawWiFiScreen();

void drawPasswordScreen();

void drawConnectedScreen();

void initializeRobotHardware();
void updateRobotFace();
void readRobotTouch();
void readUltrasonic();
void setRobotEmotion(RobotEmotion emotion, unsigned long duration = 0);
void drawRobotFace(RobotEmotion emotion, int motionFrame = 0);
void drawCuteEye(int cx, int cy, int eyeW, int eyeH, int pupilX, int pupilY, bool closed, bool happy);
void drawCuteMouth(int cx, int cy, RobotEmotion emotion, int frame);
void moveServosForEmotion(RobotEmotion emotion, int frame);
void drawCheek(int x, int y, bool strong);

void drawKeyboard();

void drawPasswordEye(
  int x,
  int y,
  bool visible
);

void handleTouch();

void connectToWiFi();

void loadSavedWiFi();
void saveWiFiCredentials();

void drawSignalBars(
  int x,
  int y,
  int rssi
);

void drawLockIcon(
  int x,
  int y,
  uint16_t color
);

void drawWiFiIcon(
  int x,
  int y,
  uint16_t color
);

void drawBackIcon(
  int x,
  int y,
  uint16_t color
);

void drawCheckIcon(
  int x,
  int y,
  uint16_t color
);

void drawXIcon(
  int x,
  int y,
  uint16_t color
);

void drawKeyboardKey(
  int x,
  int y,
  int w,
  int h,
  String label,
  bool active
);

void drawHeader(
  String title,
  String subtitle
);

bool pointInRect(
  int px,
  int py,
  int x,
  int y,
  int w,
  int h
);

// ============================================================
//                           SETUP
// ============================================================

void setup()
{
  Serial.begin(115200);

  delay(300);

  // ----------------------------------------------------------
  // Start SPI
  // ----------------------------------------------------------

  mySPI.begin(
    TFT_SCLK,
    TFT_MISO,
    TFT_MOSI,
    TFT_CS
  );

  // ----------------------------------------------------------
  // Initialize TFT
  // ----------------------------------------------------------

  tft.init(240, 320);

  // Landscape
  tft.setRotation(1);

  // IMPORTANT: force normal (non-inverted) ST7789 colors.
  // Some ST7789 modules power up in inverted mode, which makes
  // black appear white and changes cyan/blue into yellow/red.
  tft.invertDisplay(false);

  // Initial background
  tft.fillScreen(BLACK);

  // ----------------------------------------------------------
  // Initialize touch
  // ----------------------------------------------------------

  touch.begin();

  touch.setRotation(3);

  // ----------------------------------------------------------
  // Initialize robot hardware
  // ----------------------------------------------------------

  initializeRobotHardware();

  // ----------------------------------------------------------
  // Wi-Fi mode
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  // Load the previously connected Wi-Fi credentials.
  loadSavedWiFi();

  WiFi.disconnect();

  delay(200);

  // ----------------------------------------------------------
  // HERA intro
  // ----------------------------------------------------------

  showIntroAnimation();

  // ----------------------------------------------------------
  // Scan Wi-Fi
  // ----------------------------------------------------------

  scanWiFi();
}

// ============================================================
//                            LOOP
// ============================================================

void loop()
{
  if (currentScreen == SCREEN_CONNECTED)
  {
    readRobotTouch();
    readUltrasonic();
    updateRobotFace();
  }

  handleTouch();

  delay(20);
}

// ============================================================
//                    HERA INTRO ANIMATION
// ============================================================

void showIntroAnimation()
{
  // ----------------------------------------------------------
  // Black screen
  // ----------------------------------------------------------

  tft.fillScreen(BLACK);

  // ----------------------------------------------------------
  // Top futuristic line
  // ----------------------------------------------------------

  tft.drawFastHLine(
    20,
    18,
    280,
    NEON_BLUE
  );

  tft.drawFastHLine(
    70,
    21,
    180,
    NEON_CYAN
  );

  // ----------------------------------------------------------
  // I AM
  // ----------------------------------------------------------

  tft.setTextColor(NEON_CYAN);
  tft.setTextSize(2);

  int16_t x1;
  int16_t y1;
  uint16_t w;
  uint16_t h;

  String iam = "I AM";

  tft.getTextBounds(
    iam,
    0,
    0,
    &x1,
    &y1,
    &w,
    &h
  );

  tft.setCursor(
    (SCREEN_WIDTH - w) / 2,
    48
  );

  tft.print(iam);

  delay(1000);

  // ----------------------------------------------------------
  // Futuristic eye
  // ----------------------------------------------------------

  drawRobotEye(
    160,
    115,
    true
  );

  delay(1000);

  // ----------------------------------------------------------
  // Single blink
  // ----------------------------------------------------------

  eyeBlinkAnimation();

  delay(400);

  // ----------------------------------------------------------
  // HERA
  // ----------------------------------------------------------

  tft.setTextColor(WHITE);
  tft.setTextSize(4);

  String hera = "H E R A";

  tft.getTextBounds(
    hera,
    0,
    0,
    &x1,
    &y1,
    &w,
    &h
  );

  tft.setCursor(
    (SCREEN_WIDTH - w) / 2,
    158
  );

  tft.print(hera);

  // ----------------------------------------------------------
  // HERA underline
  // ----------------------------------------------------------

  tft.drawFastHLine(
    80,
    202,
    160,
    NEON_CYAN
  );

  tft.drawFastHLine(
    110,
    205,
    100,
    NEON_BLUE
  );

  // ----------------------------------------------------------
  // Creator text
  // ----------------------------------------------------------

  tft.setTextSize(1);
  tft.setTextColor(MID_GRAY);

  String creator = "WE GUIDE";

  tft.getTextBounds(
    creator,
    0,
    0,
    &x1,
    &y1,
    &w,
    &h
  );

  tft.setCursor(
    (SCREEN_WIDTH - w) / 2,
    220
  );

  tft.print(creator);

  delay(1800);

  // ----------------------------------------------------------
  // Clear before Wi-Fi screen
  // ----------------------------------------------------------

  tft.fillScreen(BG);
}

// ============================================================
//                       ROBOT EYE
// ============================================================

void drawRobotEye(
  int centerX,
  int centerY,
  bool openEye
)
{
  if (openEye)
  {
    // --------------------------------------------------------
    // Outer eye shape
    // --------------------------------------------------------

    tft.drawRoundRect(
      centerX - 60,
      centerY - 25,
      120,
      50,
      25,
      NEON_BLUE
    );

    tft.drawRoundRect(
      centerX - 52,
      centerY - 20,
      104,
      40,
      20,
      NEON_CYAN
    );

    // --------------------------------------------------------
    // Eye center
    // --------------------------------------------------------

    tft.fillCircle(
      centerX,
      centerY,
      17,
      NEON_BLUE
    );

    tft.fillCircle(
      centerX,
      centerY,
      10,
      NEON_CYAN
    );

    tft.fillCircle(
      centerX,
      centerY,
      4,
      WHITE
    );

    // --------------------------------------------------------
    // Futuristic side lines
    // --------------------------------------------------------

    tft.drawLine(
      centerX - 78,
      centerY,
      centerX - 60,
      centerY,
      NEON_BLUE
    );

    tft.drawLine(
      centerX + 60,
      centerY,
      centerX + 78,
      centerY,
      NEON_BLUE
    );

    // --------------------------------------------------------
    // Upper decorative lines
    // --------------------------------------------------------

    tft.drawLine(
      centerX - 45,
      centerY - 32,
      centerX - 20,
      centerY - 32,
      NEON_BLUE
    );

    tft.drawLine(
      centerX + 20,
      centerY - 32,
      centerX + 45,
      centerY - 32,
      NEON_BLUE
    );

    // --------------------------------------------------------
    // Lower decorative lines
    // --------------------------------------------------------

    tft.drawLine(
      centerX - 35,
      centerY + 32,
      centerX - 15,
      centerY + 32,
      NEON_CYAN
    );

    tft.drawLine(
      centerX + 15,
      centerY + 32,
      centerX + 35,
      centerY + 32,
      NEON_CYAN
    );
  }
  else
  {
    // --------------------------------------------------------
    // Closed eye
    // --------------------------------------------------------

    tft.drawLine(
      centerX - 55,
      centerY,
      centerX + 55,
      centerY,
      NEON_CYAN
    );

    tft.drawLine(
      centerX - 42,
      centerY + 5,
      centerX + 42,
      centerY + 5,
      NEON_BLUE
    );

    tft.drawLine(
      centerX - 25,
      centerY + 9,
      centerX + 25,
      centerY + 9,
      NEON_BLUE
    );
  }
}

// ============================================================
//                     EYE BLINK
// ============================================================

void eyeBlinkAnimation()
{
  drawRobotEye(
    160,
    115,
    false
  );

  delay(180);

  drawRobotEye(
    160,
    115,
    true
  );

  delay(350);
}

// ============================================================
//                 LOAD SAVED WIFI CREDENTIALS
// ============================================================

void loadSavedWiFi()
{
  wifiPreferences.begin("wifi", true);

  savedSSID =
    wifiPreferences.getString("ssid", "");

  savedPassword =
    wifiPreferences.getString("password", "");

  wifiPreferences.end();

  Serial.println();
  Serial.println("Saved Wi-Fi credentials loaded.");

  if (savedSSID.length() > 0)
  {
    Serial.print("Saved SSID: ");
    Serial.println(savedSSID);
  }
  else
  {
    Serial.println("No saved Wi-Fi network.");
  }
}

// ============================================================
//                 SAVE WIFI CREDENTIALS
// ============================================================

void saveWiFiCredentials()
{
  wifiPreferences.begin("wifi", false);

  wifiPreferences.putString(
    "ssid",
    selectedSSID
  );

  wifiPreferences.putString(
    "password",
    wifiPassword
  );

  wifiPreferences.end();

  savedSSID =
    selectedSSID;

  savedPassword =
    wifiPassword;

  Serial.println();
  Serial.println("Wi-Fi credentials saved.");
  Serial.print("Saved SSID: ");
  Serial.println(savedSSID);
}

// ============================================================
//                      WIFI SCANNING
// ============================================================

void scanWiFi()
{
  currentScreen = SCREEN_WIFI;

  passwordMode = false;
  connectedScreen = false;

  selectedNetwork = -1;

  selectedSSID = "";
  wifiPassword = "";
  showPassword = false;

  // ----------------------------------------------------------
  // Show scanning screen
  // ----------------------------------------------------------

  tft.fillScreen(BG);

  drawHeader(
    "WIFI NETWORKS",
    "SCANNING..."
  );

  tft.setTextColor(NEON_CYAN);
  tft.setTextSize(2);

  tft.setCursor(
    100,
    105
  );

  tft.print("SCANNING");

  // Animated dots
  for (int i = 0; i < 3; i++)
  {
    tft.fillCircle(
      145 + i * 18,
      135,
      4,
      NEON_CYAN
    );

    delay(180);
  }

  // ----------------------------------------------------------
  // Start scan
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  WiFi.disconnect();

  delay(150);

  int n = WiFi.scanNetworks(
    false,
    true
  );

  if (n < 0)
  {
    n = 0;
  }

  networkCount = 0;

  // ----------------------------------------------------------
  // Store networks
  // ----------------------------------------------------------

  for (
    int i = 0;
    i < n && networkCount < MAX_NETWORKS;
    i++
  )
  {
    String ssid =
      WiFi.SSID(i);

    if (ssid.length() == 0)
    {
      continue;
    }

    wifiNames[networkCount] =
      ssid;

    wifiRSSI[networkCount] =
      WiFi.RSSI(i);

    wifiSecure[networkCount] =
      WiFi.encryptionType(i) !=
      WIFI_AUTH_OPEN;

    networkCount++;
  }

  WiFi.scanDelete();

  // ----------------------------------------------------------
  // Draw result
  // ----------------------------------------------------------

  drawWiFiScreen();
}

// ============================================================
//                    DRAW HEADER
// ============================================================

void drawHeader(
  String title,
  String subtitle
)
{
  tft.fillRect(
    0,
    0,
    SCREEN_WIDTH,
    48,
    HEADER
  );

  // Top line
  tft.drawFastHLine(
    0,
    0,
    SCREEN_WIDTH,
    NEON_BLUE
  );

  // Small left decoration
  tft.fillRect(
    8,
    13,
    4,
    22,
    NEON_CYAN
  );

  // Title
  tft.setTextColor(WHITE);
  tft.setTextSize(2);

  tft.setCursor(
    20,
    7
  );

  tft.print(title);

  // Subtitle
  tft.setTextSize(1);
  tft.setTextColor(NEON_CYAN);

  tft.setCursor(
    20,
    30
  );

  tft.print(subtitle);

  // Right decoration
  tft.drawCircle(
    294,
    24,
    10,
    NEON_BLUE
  );

  tft.fillCircle(
    294,
    24,
    4,
    NEON_CYAN
  );

  tft.drawFastHLine(
    307,
    24,
    8,
    NEON_BLUE
  );
}

// ============================================================
//                   WIFI SCREEN
// ============================================================

void drawWiFiScreen()
{
  currentScreen =
    SCREEN_WIFI;

  passwordMode = false;

  tft.fillScreen(BG);

  String subtitle;

  if (networkCount == 0)
  {
    subtitle =
      "NO NETWORKS FOUND";
  }
  else
  {
    subtitle =
      String(networkCount) +
      " NETWORKS AVAILABLE";
  }

  drawHeader(
    "WIFI NETWORKS",
    subtitle
  );

  // ----------------------------------------------------------
  // No network case
  // ----------------------------------------------------------

  if (networkCount == 0)
  {
    tft.setTextColor(
      MID_GRAY
    );

    tft.setTextSize(2);

    tft.setCursor(
      70,
      100
    );

    tft.print(
      "NO WIFI FOUND"
    );

    // Rescan
    tft.fillRoundRect(
      105,
      145,
      110,
      38,
      8,
      CARD2
    );

    tft.drawRoundRect(
      105,
      145,
      110,
      38,
      8,
      NEON_BLUE
    );

    tft.setTextColor(
      NEON_CYAN
    );

    tft.setTextSize(1);

    tft.setCursor(
      134,
      160
    );

    tft.print(
      "RESCAN"
    );

    tft.setTextColor(
      MID_GRAY
    );

    tft.setCursor(
      135,
      218
    );

    tft.print(
      "WE GUIDE"
    );

    return;
  }

  // ----------------------------------------------------------
  // Network cards
  // ----------------------------------------------------------

  int startY = 55;

  int cardHeight = 35;

  int gap = 4;

  int visibleNetworks = 4;

  for (
    int i = 0;
    i < networkCount &&
    i < visibleNetworks;
    i++
  )
  {
    int y =
      startY +
      i * (cardHeight + gap);

    // Card
    tft.fillRoundRect(
      8,
      y,
      304,
      cardHeight,
      7,
      CARD
    );

    tft.drawRoundRect(
      8,
      y,
      304,
      cardHeight,
      7,
      BORDER
    );

    // Number
    tft.setTextColor(
      NEON_BLUE
    );

    tft.setTextSize(1);

    tft.setCursor(
      15,
      y + 13
    );

    if (i + 1 < 10)
    {
      tft.print("0");
    }

    tft.print(
      i + 1
    );

    // Wi-Fi icon
    drawWiFiIcon(
      42,
      y + 18,
      NEON_CYAN
    );

    // SSID
    tft.setTextColor(
      WHITE
    );

    tft.setTextSize(1);

    String name =
      wifiNames[i];

    if (name.length() > 22)
    {
      name =
        name.substring(
          0,
          21
        ) +
        "...";
    }

    tft.setCursor(
      62,
      y + 9
    );

    tft.print(
      name
    );

    // Signal
    drawSignalBars(
      250,
      y + 8,
      wifiRSSI[i]
    );

    // Lock
    if (wifiSecure[i])
    {
      drawLockIcon(
        290,
        y + 17,
        NEON_GREEN
      );
    }
    else
    {
      tft.setTextColor(
        NEON_GREEN
      );

      tft.setTextSize(1);

      tft.setCursor(
        282,
        y + 12
      );

      tft.print(
        "OPEN"
      );
    }
  }

  // ----------------------------------------------------------
  // Bottom information
  // ----------------------------------------------------------

  tft.setTextColor(
    MID_GRAY
  );

  tft.setTextSize(1);

  tft.setCursor(
    12,
    215
  );

  tft.print(
    "TOUCH NETWORK TO SELECT"
  );

  // ----------------------------------------------------------
  // Rescan button
  // ----------------------------------------------------------

  tft.fillRoundRect(
    245,
    205,
    67,
    28,
    7,
    CARD2
  );

  tft.drawRoundRect(
    245,
    205,
    67,
    28,
    7,
    NEON_BLUE
  );

  tft.setTextColor(
    NEON_CYAN
  );

  tft.setTextSize(1);

  tft.setCursor(
    258,
    216
  );

  tft.print(
    "RESCAN"
  );

  // ----------------------------------------------------------
  // Footer
  // ----------------------------------------------------------

  tft.setTextColor(
    MID_GRAY
  );

  tft.setCursor(
    12,
    232
  );

  tft.print(
    "WE GUIDE"
  );
}

// ============================================================
//                     WIFI ICON
// ============================================================

void drawWiFiIcon(
  int x,
  int y,
  uint16_t color
)
{
  // Outer arc
  tft.drawCircle(
    x,
    y,
    13,
    color
  );

  tft.fillRect(
    x - 16,
    y - 2,
    32,
    17,
    CARD
  );

  // Middle arc
  tft.drawCircle(
    x,
    y,
    8,
    color
  );

  tft.fillRect(
    x - 10,
    y - 1,
    20,
    12,
    CARD
  );

  // Bottom dot
  tft.fillCircle(
    x,
    y + 4,
    2,
    color
  );
}

// ============================================================
//                     SIGNAL BARS
// ============================================================

void drawSignalBars(
  int x,
  int y,
  int rssi
)
{
  int bars;

  if (rssi >= -50)
  {
    bars = 4;
  }
  else if (rssi >= -60)
  {
    bars = 3;
  }
  else if (rssi >= -70)
  {
    bars = 2;
  }
  else
  {
    bars = 1;
  }

  for (int i = 0; i < 4; i++)
  {
    int h =
      5 +
      i * 4;

    uint16_t color;

    if (i < bars)
    {
      color =
        NEON_GREEN;
    }
    else
    {
      color =
        DARK_GRAY;
    }

    tft.fillRect(
      x + i * 5,
      y + 16 - h,
      3,
      h,
      color
    );
  }
}

// ============================================================
//                       LOCK ICON
// ============================================================

void drawLockIcon(
  int x,
  int y,
  uint16_t color
)
{
  tft.drawRoundRect(
    x - 5,
    y - 8,
    10,
    10,
    5,
    color
  );

  tft.fillRect(
    x - 6,
    y - 3,
    12,
    7,
    CARD
  );

  tft.fillRoundRect(
    x - 7,
    y - 1,
    14,
    11,
    2,
    color
  );

  tft.fillCircle(
    x,
    y + 3,
    2,
    CARD
  );
}

// ============================================================
//                  PASSWORD SCREEN
// ============================================================

void drawPasswordScreen()
{
  currentScreen =
    SCREEN_PASSWORD;

  tft.fillScreen(BG);

  // ----------------------------------------------------------
  // Header
  // ----------------------------------------------------------

  drawHeader(
    "SECURE WIFI",
    "ENTER PASSWORD"
  );

  // ----------------------------------------------------------
  // BACK TO WIFI button
  // ----------------------------------------------------------

  tft.fillRoundRect(
    222,
    5,
    90,
    35,
    6,
    CARD2
  );

  tft.drawRoundRect(
    222,
    5,
    90,
    35,
    6,
    NEON_BLUE
  );

  drawBackIcon(
    236,
    22,
    NEON_CYAN
  );

  tft.setTextColor(
    NEON_CYAN
  );

  tft.setTextSize(1);

  tft.setCursor(
    247,
    18
  );

  tft.print(
    "BACK"
  );

  // ----------------------------------------------------------
  // Network name
  // ----------------------------------------------------------

  tft.setTextColor(
    NEON_CYAN
  );

  tft.setTextSize(1);

  tft.setCursor(
    12,
    55
  );

  tft.print(
    "NETWORK:"
  );

  tft.setTextColor(
    WHITE
  );

  String ssidDisplay =
    selectedSSID;

  if (ssidDisplay.length() > 21)
  {
    ssidDisplay =
      ssidDisplay.substring(
        0,
        20
      ) +
      "...";
  }

  tft.setCursor(
    75,
    55
  );

  tft.print(
    ssidDisplay
  );

  // ----------------------------------------------------------
  // Password box
  // ----------------------------------------------------------

  tft.fillRoundRect(
    8,
    68,
    304,
    20,
    5,
    CARD
  );

  tft.drawRoundRect(
    8,
    68,
    304,
    20,
    5,
    BORDER
  );

  tft.setTextColor(
    WHITE
  );

  tft.setTextSize(1);

  tft.setCursor(
    16,
    74
  );

  for (
    unsigned int i = 0;
    i < wifiPassword.length();
    i++
  )
  {
    if (showPassword)
    {
      tft.print(
        wifiPassword[i]
      );
    }
    else
    {
      tft.print(
        "*"
      );
    }
  }

  // Cursor
  int cursorX =
    16 +
    wifiPassword.length() * 6;

  if (cursorX < 275)
  {
    tft.fillRect(
      cursorX,
      73,
      2,
      11,
      NEON_CYAN
    );
  }

  // Password visibility eye
  drawPasswordEye(
    294,
    78,
    showPassword
  );

  // ----------------------------------------------------------
  // Keyboard
  // ----------------------------------------------------------

  drawKeyboard();
}

// ============================================================
//                 PASSWORD VISIBILITY EYE
// ============================================================

void drawPasswordEye(
  int x,
  int y,
  bool visible
)
{
  // Eye outline
  tft.drawEllipse(
    x,
    y,
    9,
    5,
    NEON_CYAN
  );

  // Pupil
  tft.fillCircle(
    x,
    y,
    2,
    visible ? NEON_GREEN : NEON_CYAN
  );

  // Slash when password is hidden
  if (!visible)
  {
    tft.drawLine(
      x - 7,
      y + 7,
      x + 7,
      y - 7,
      NEON_CYAN
    );
  }
}

// ============================================================
//                      DRAW KEYBOARD
// ============================================================

void drawKeyboard()
{
  // ----------------------------------------------------------
  // Number row
  // ----------------------------------------------------------

  String numbers =
    "1234567890";

  int numberX = 8;
  int numberY = 93;
  int numberW = 29;
  int numberH = 23;

  for (int i = 0; i < 10; i++)
  {
    drawKeyboardKey(
      numberX + i * 31,
      numberY,
      numberW,
      numberH,
      String(numbers[i]),
      false
    );
  }

  // ----------------------------------------------------------
  // QWERTY row
  // ----------------------------------------------------------

  String qwerty =
    capsLock ?
    "QWERTYUIOP" :
    "qwertyuiop";

  int qx = 8;
  int qy = 120;
  int qw = 29;
  int qh = 23;

  for (int i = 0; i < 10; i++)
  {
    drawKeyboardKey(
      qx + i * 31,
      qy,
      qw,
      qh,
      String(qwerty[i]),
      false
    );
  }

  // ----------------------------------------------------------
  // ASDF row
  // ----------------------------------------------------------

  String asdf =
    capsLock ?
    "ASDFGHJKL" :
    "asdfghjkl";

  int ax = 23;
  int ay = 147;
  int aw = 29;
  int ah = 23;

  for (int i = 0; i < 9; i++)
  {
    drawKeyboardKey(
      ax + i * 31,
      ay,
      aw,
      ah,
      String(asdf[i]),
      false
    );
  }

  // ----------------------------------------------------------
  // CAPS button
  // ----------------------------------------------------------

  drawKeyboardKey(
    8,
    174,
    48,
    23,
    "CAPS",
    capsLock
  );

  // ----------------------------------------------------------
  // ZXCVBNM
  // ----------------------------------------------------------

  String zxcv =
    capsLock ?
    "ZXCVBNM" :
    "zxcvbnm";

  int zx = 62;
  int zy = 174;
  int zw = 29;
  int zh = 23;

  for (int i = 0; i < 7; i++)
  {
    drawKeyboardKey(
      zx + i * 31,
      zy,
      zw,
      zh,
      String(zxcv[i]),
      false
    );
  }

  // ----------------------------------------------------------
  // SPACE
  // ----------------------------------------------------------

  drawKeyboardKey(
    8,
    202,
    130,
    20,
    "SPACE",
    false
  );

  // ----------------------------------------------------------
  // BACKSPACE
  // ----------------------------------------------------------

  drawKeyboardKey(
    142,
    202,
    80,
    20,
    "BACK",
    false
  );

  // ----------------------------------------------------------
  // ENTER
  // ----------------------------------------------------------

  drawKeyboardKey(
    226,
    202,
    86,
    20,
    "ENTER",
    false
  );
}

// ============================================================
//                    KEYBOARD KEY DRAWING
// ============================================================

void drawKeyboardKey(
  int x,
  int y,
  int w,
  int h,
  String label,
  bool active
)
{
  uint16_t fillColor;
  uint16_t borderColor;

  if (active)
  {
    fillColor =
      KEY_ACTIVE;

    borderColor =
      NEON_CYAN;
  }
  else
  {
    fillColor =
      CARD;

    borderColor =
      BORDER;
  }

  tft.fillRoundRect(
    x,
    y,
    w,
    h,
    4,
    fillColor
  );

  tft.drawRoundRect(
    x,
    y,
    w,
    h,
    4,
    borderColor
  );

  tft.setTextSize(1);

  int16_t x1;
  int16_t y1;

  uint16_t tw;
  uint16_t th;

  tft.getTextBounds(
    label,
    0,
    0,
    &x1,
    &y1,
    &tw,
    &th
  );

  int tx =
    x +
    (w - tw) / 2;

  int ty =
    y +
    (h - th) / 2;

  tft.setTextColor(
    active ?
    WHITE :
    LIGHT_GRAY
  );

  tft.setCursor(
    tx,
    ty
  );

  tft.print(
    label
  );
}

// ============================================================
//                       CONNECT WIFI
// ============================================================

void connectToWiFi()
{
  tft.fillScreen(BG);

  drawHeader(
    "WIFI CONNECT",
    "CONNECTING..."
  );

  // ----------------------------------------------------------
  // SSID
  // ----------------------------------------------------------

  tft.setTextColor(
    WHITE
  );

  tft.setTextSize(2);

  String displaySSID =
    selectedSSID;

  if (displaySSID.length() > 18)
  {
    displaySSID =
      displaySSID.substring(
        0,
        17
      ) +
      "...";
  }

  int16_t x1;
  int16_t y1;

  uint16_t w;
  uint16_t h;

  tft.getTextBounds(
    displaySSID,
    0,
    0,
    &x1,
    &y1,
    &w,
    &h
  );

  tft.setCursor(
    (SCREEN_WIDTH - w) / 2,
    75
  );

  tft.print(
    displaySSID
  );

  // ----------------------------------------------------------
  // Connecting animation
  // ----------------------------------------------------------

  tft.setTextSize(1);

  tft.setTextColor(
    NEON_CYAN
  );

  tft.setCursor(
    100,
    110
  );

  tft.print(
    "CONNECTING"
  );

  for (int i = 0; i < 3; i++)
  {
    tft.fillCircle(
      155 + i * 15,
      130,
      3,
      NEON_CYAN
    );

    delay(200);
  }

  // ----------------------------------------------------------
  // Wi-Fi connect
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  if (wifiPassword.length() == 0)
  {
    WiFi.begin(
      selectedSSID.c_str()
    );
  }
  else
  {
    WiFi.begin(
      selectedSSID.c_str(),
      wifiPassword.c_str()
    );
  }

  // ----------------------------------------------------------
  // Wait for connection
  // ----------------------------------------------------------

  unsigned long startTime =
    millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startTime < 15000
  )
  {
    delay(250);

    tft.fillCircle(
      155,
      130,
      3,
      BG
    );

    tft.fillCircle(
      170,
      130,
      3,
      BG
    );

    tft.fillCircle(
      185,
      130,
      3,
      BG
    );

    int position =
      ((millis() / 250) % 3);

    tft.fillCircle(
      155 + position * 15,
      130,
      3,
      NEON_CYAN
    );
  }

  // ----------------------------------------------------------
  // Check connection
  // ----------------------------------------------------------

  if (
    WiFi.status() ==
    WL_CONNECTED
  )
  {
    // Save the credentials only after a successful connection.
    // This allows the same network to reconnect after ESP32 restart.
    saveWiFiCredentials();

    connectedScreen =
      true;

    currentScreen =
      SCREEN_CONNECTED;

    drawConnectedScreen();
  }
  else
  {
    // --------------------------------------------------------
    // Connection failed
    // --------------------------------------------------------

    tft.fillScreen(BG);

    drawHeader(
      "CONNECTION",
      "FAILED"
    );

    drawXIcon(
      160,
      100,
      RED
    );

    tft.setTextColor(
      RED
    );

    tft.setTextSize(2);

    tft.setCursor(
      110,
      135
    );

    tft.print(
      "FAILED"
    );

    tft.setTextColor(
      MID_GRAY
    );

    tft.setTextSize(1);

    tft.setCursor(
      90,
      165
    );

    tft.print(
      "CHECK PASSWORD"
    );

    // Try again
    tft.fillRoundRect(
      95,
      195,
      130,
      30,
      7,
      CARD2
    );

    tft.drawRoundRect(
      95,
      195,
      130,
      30,
      7,
      NEON_BLUE
    );

    tft.setTextColor(
      NEON_CYAN
    );

    tft.setCursor(
      130,
      207
    );

    tft.print(
      "TRY AGAIN"
    );
  }
}

// ============================================================
//                    CONNECTED SCREEN
// ============================================================

void drawConnectedScreen()
{
  currentScreen = SCREEN_CONNECTED;
  connectedScreen = true;

  // The TFT becomes the complete robot face after Wi-Fi connects.
  tft.fillScreen(BG);

  robotEmotion = EMOTION_EXCITED;
  emotionStartTime = millis();
  lastFaceFrame = 0;
  excitementFrame = 0;
  touchEmotionActive = false;

  // Center servos before the first expression.
  leftHandPosition = 90;
  rightHandPosition = 90;
  bodyPosition = 90;
  servoWriteAngle(SERVO_LEFT_CHANNEL, leftHandPosition);
  servoWriteAngle(SERVO_RIGHT_CHANNEL, rightHandPosition);
  servoWriteAngle(SERVO_BODY_CHANNEL, bodyPosition);

  // Initial excitement animation.
  for (int frame = 0; frame < 18; frame++)
  {
    drawRobotFace(EMOTION_EXCITED, frame);
    moveServosForEmotion(EMOTION_EXCITED, frame);
    delay(70);
  }

  robotEmotion = EMOTION_EXCITED;
  emotionStartTime = millis();
}

// ============================================================
//                      SERVO PWM OUTPUT
// ============================================================

void servoWriteAngle(int channel, int angle)
{
  angle = constrain(angle, 0, 180);

  // Convert angle to a pulse width between 500 and 2400 us.
  unsigned long pulseUs =
    SERVO_MIN_US +
    ((unsigned long)(SERVO_MAX_US - SERVO_MIN_US) * angle) / 180UL;

  // At 50 Hz the period is 20,000 us.
  // 16-bit LEDC duty is 0..65535.
  unsigned long duty =
    (pulseUs * 65535UL) / 20000UL;

  ledcWrite(channel, duty);
}

// ============================================================
//                  ROBOT HARDWARE INITIALIZATION
// ============================================================

void initializeRobotHardware()
{
  pinMode(ROBOT_TOUCH_PIN, INPUT);

  pinMode(ULTRASONIC_TRIG_PIN, OUTPUT);
  pinMode(ULTRASONIC_ECHO_PIN, INPUT);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);

  // ----------------------------------------------------------
  // Configure ESP32 hardware PWM (LEDC) for the three servos.
  // 50 Hz = standard analog servo update frequency.
  // ----------------------------------------------------------
  ledcSetup(SERVO_LEFT_CHANNEL, SERVO_FREQUENCY, SERVO_RESOLUTION);
  ledcSetup(SERVO_RIGHT_CHANNEL, SERVO_FREQUENCY, SERVO_RESOLUTION);
  ledcSetup(SERVO_BODY_CHANNEL, SERVO_FREQUENCY, SERVO_RESOLUTION);

  ledcAttachPin(SERVO_LEFT_PIN, SERVO_LEFT_CHANNEL);
  ledcAttachPin(SERVO_RIGHT_PIN, SERVO_RIGHT_CHANNEL);
  ledcAttachPin(SERVO_BODY_PIN, SERVO_BODY_CHANNEL);

  servoWriteAngle(SERVO_LEFT_CHANNEL, 90);
  servoWriteAngle(SERVO_RIGHT_CHANNEL, 90);
  servoWriteAngle(SERVO_BODY_CHANNEL, 90);
}

// ============================================================
//                    ROBOT TOUCH SENSOR
// ============================================================

void readRobotTouch()
{
  static bool previousTouch = false;
  bool currentTouch = digitalRead(ROBOT_TOUCH_PIN) == HIGH;

  if (currentTouch && !previousTouch)
  {
    setRobotEmotion(EMOTION_SQUISHY, 1800);
    Serial.println("ROBOT TOUCH -> SQUISHY EMOTION");
  }

  previousTouch = currentTouch;
}

// ============================================================
//                    ULTRASONIC SENSOR
// ============================================================

void readUltrasonic()
{
  if (millis() - lastUltrasonicRead < 120)
  {
    return;
  }

  lastUltrasonicRead = millis();

  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);

  unsigned long duration = pulseIn(
    ULTRASONIC_ECHO_PIN,
    HIGH,
    25000
  );

  if (duration == 0)
  {
    robotDistance = 999.0;
    return;
  }

  robotDistance = duration * 0.0343f / 2.0f;

  // Touch emotion has priority. Otherwise a nearby object creates
  // a cute curious/wide-eye response.
  if (!touchEmotionActive &&
      robotEmotion == EMOTION_EXCITED &&
      robotDistance > 2.0f &&
      robotDistance < 18.0f)
  {
    setRobotEmotion(EMOTION_CURIOUS, 900);
  }
}

// ============================================================
//                    EMOTION CONTROL
// ============================================================

void setRobotEmotion(
  RobotEmotion emotion,
  unsigned long duration
)
{
  robotEmotion = emotion;
  emotionStartTime = millis();

  if (emotion == EMOTION_SQUISHY)
  {
    touchEmotionActive = true;
    touchEmotionUntil = millis() + duration;
  }
  else
  {
    touchEmotionActive = false;
    touchEmotionUntil = 0;
  }
}

// ============================================================
//                    ROBOT FACE UPDATE
// ============================================================

void updateRobotFace()
{
  if (touchEmotionActive && millis() >= touchEmotionUntil)
  {
    touchEmotionActive = false;
    robotEmotion = EMOTION_EXCITED;
    emotionStartTime = millis();
  }

  // Curious emotion automatically returns to the normal excited face.
  if (robotEmotion == EMOTION_CURIOUS &&
      millis() - emotionStartTime > 900)
  {
    robotEmotion = EMOTION_EXCITED;
    emotionStartTime = millis();
  }

  if (millis() - lastFaceFrame < 70)
  {
    return;
  }

  lastFaceFrame = millis();
  excitementFrame++;

  drawRobotFace(
    robotEmotion,
    excitementFrame
  );

  moveServosForEmotion(
    robotEmotion,
    excitementFrame
  );
}

// ============================================================
//                     COMPLETE ROBOT FACE
// ============================================================

void drawRobotFace(
  RobotEmotion emotion,
  int frame
)
{
  // ==========================================================
  // CLEAN REFERENCE-STYLE ROBOT FACE
  // Pure black background + smooth neon-blue/cyan eyes + smile.
  // No yellow, orange, purple, grey or extra dots are used.
  // ==========================================================

  const uint16_t FACE_BLACK = 0x0000;
  const uint16_t NEON_BLUE_FACE = 0x05FF;
  const uint16_t NEON_CYAN_FACE = 0x07FF;
  const uint16_t DEEP_BLUE_FACE = 0x021F;
  const uint16_t WHITE_FACE = 0xFFFF;

  tft.fillScreen(FACE_BLACK);

  // ----------------------------------------------------------
  // Subtle dark-blue shell edge only.
  // ----------------------------------------------------------
  tft.drawLine(4, 205, 28, 220, DEEP_BLUE_FACE);
  tft.drawLine(28, 220, 55, 225, DEEP_BLUE_FACE);
  tft.drawLine(265, 225, 292, 220, DEEP_BLUE_FACE);
  tft.drawLine(292, 220, 316, 205, DEEP_BLUE_FACE);

  // ----------------------------------------------------------
  // Eye movement.
  // ----------------------------------------------------------
  int pupilX = 0;
  int pupilY = 0;
  bool closed = false;
  bool happyEyes = false;

  int look = frame % 72;

  if (look < 18)
    pupilX = -4;
  else if (look < 36)
    pupilX = 0;
  else if (look < 54)
    pupilX = 4;
  else
    pupilX = 1;

  if (emotion == EMOTION_EXCITED)
  {
    // Slow natural vertical movement.
    pupilY = ((frame / 8) % 2 == 0) ? -2 : 1;

    // Gentle blink.
    int blink = frame % 70;
    if (blink == 66 || blink == 67 || blink == 68)
      closed = true;
  }
  else if (emotion == EMOTION_SQUISHY)
  {
    happyEyes = true;
    pupilX = 0;
    pupilY = 0;
  }
  else
  {
    // Curious: look slightly upward and sideways.
    pupilX = ((frame / 8) % 2 == 0) ? -5 : 5;
    pupilY = -5;
  }

  // Large round eyes matching the reference proportions.
  drawCuteEye(82, 103, 94, 94, pupilX, pupilY, closed, happyEyes);
  drawCuteEye(238, 103, 94, 94, pupilX, pupilY, closed, happyEyes);

  // ----------------------------------------------------------
  // Eyebrows: simple smooth neon-blue arcs made from lines.
  // ----------------------------------------------------------
  if (!closed)
  {
    // Bold angular eyebrows. Multiple close lines make them thick
    // and sharp without changing the surrounding face layout.
    tft.drawLine(47, 40, 60, 31, NEON_CYAN_FACE);
    tft.drawLine(49, 43, 61, 34, NEON_CYAN_FACE);
    tft.drawLine(60, 31, 74, 27, NEON_CYAN_FACE);
    tft.drawLine(60, 34, 74, 30, NEON_CYAN_FACE);
    tft.drawLine(74, 27, 89, 28, NEON_CYAN_FACE);
    tft.drawLine(74, 30, 89, 31, NEON_CYAN_FACE);
    tft.drawLine(89, 28, 103, 34, NEON_CYAN_FACE);
    tft.drawLine(89, 31, 102, 38, NEON_CYAN_FACE);

    tft.drawLine(217, 34, 231, 28, NEON_CYAN_FACE);
    tft.drawLine(218, 38, 231, 31, NEON_CYAN_FACE);
    tft.drawLine(231, 28, 246, 27, NEON_CYAN_FACE);
    tft.drawLine(231, 31, 246, 30, NEON_CYAN_FACE);
    tft.drawLine(246, 27, 260, 31, NEON_CYAN_FACE);
    tft.drawLine(246, 30, 259, 34, NEON_CYAN_FACE);
    tft.drawLine(260, 31, 273, 40, NEON_CYAN_FACE);
    tft.drawLine(259, 34, 271, 43, NEON_CYAN_FACE);
  }

  // ----------------------------------------------------------
  // Cheeks: only blue, never purple/red/yellow.
  // ----------------------------------------------------------
  if (emotion == EMOTION_SQUISHY)
  {
    tft.drawLine(36, 166, 50, 170, DEEP_BLUE_FACE);
    tft.drawLine(36, 172, 50, 176, DEEP_BLUE_FACE);
    tft.drawLine(270, 170, 284, 166, DEEP_BLUE_FACE);
    tft.drawLine(270, 176, 284, 172, DEEP_BLUE_FACE);
  }

  // ----------------------------------------------------------
  // Reference-style neon-blue mouth.
  // ----------------------------------------------------------
  drawCuteMouth(160, 177, emotion, frame);
}

// ============================================================
//                    REFERENCE-STYLE EYES
// ============================================================

void drawCuteEye(
  int cx,
  int cy,
  int eyeW,
  int eyeH,
  int pupilX,
  int pupilY,
  bool closed,
  bool happy
)
{
  const uint16_t EYE_BLACK = 0x0000;
  const uint16_t EYE_NAVY = 0x0010;
  const uint16_t EYE_BLUE = 0x021F;
  const uint16_t EYE_NEON = 0x05FF;
  const uint16_t EYE_CYAN = 0x07FF;
  const uint16_t EYE_WHITE = 0xFFFF;

  int rx = eyeW / 2;

  // ----------------------------------------------------------
  // Blink: bold clean curved eyelid.
  // ----------------------------------------------------------
  if (closed)
  {
    tft.drawLine(cx - 40, cy + 2, cx - 27, cy + 10, EYE_CYAN);
    tft.drawLine(cx - 27, cy + 10, cx - 14, cy + 14, EYE_CYAN);
    tft.drawLine(cx - 14, cy + 14, cx, cy + 15, EYE_CYAN);
    tft.drawLine(cx, cy + 15, cx + 14, cy + 14, EYE_CYAN);
    tft.drawLine(cx + 14, cy + 14, cx + 27, cy + 10, EYE_CYAN);
    tft.drawLine(cx + 27, cy + 10, cx + 40, cy + 2, EYE_CYAN);
    return;
  }

  // ----------------------------------------------------------
  // Squishy expression.
  // ----------------------------------------------------------
  if (happy)
  {
    tft.drawLine(cx - 37, cy + 5, cx - 24, cy + 13, EYE_CYAN);
    tft.drawLine(cx - 24, cy + 13, cx - 12, cy + 16, EYE_CYAN);
    tft.drawLine(cx - 12, cy + 16, cx, cy + 17, EYE_CYAN);
    tft.drawLine(cx, cy + 17, cx + 12, cy + 16, EYE_CYAN);
    tft.drawLine(cx + 12, cy + 16, cx + 24, cy + 13, EYE_CYAN);
    tft.drawLine(cx + 24, cy + 13, cx + 37, cy + 5, EYE_CYAN);
    return;
  }

  // ----------------------------------------------------------
  // Soft multi-layer neon eye border.
  // The progressively smaller rings create a glow/blur effect.
  // ----------------------------------------------------------
  tft.fillCircle(cx, cy + 2, rx + 5, EYE_BLACK);
  tft.fillCircle(cx, cy + 1, rx + 4, EYE_NAVY);
  tft.fillCircle(cx, cy, rx + 2, EYE_BLUE);
  tft.fillCircle(cx, cy, rx, EYE_NEON);
  tft.fillCircle(cx, cy, rx - 5, EYE_CYAN);

  // Dark inner iris.
  tft.fillCircle(cx, cy, rx - 12, EYE_BLUE);
  tft.fillCircle(cx, cy, rx - 18, EYE_NAVY);

  // ----------------------------------------------------------
  // Deep black pupil.
  // ----------------------------------------------------------
  int px = cx + pupilX;
  int py = cy + pupilY;
  tft.fillCircle(px, py, 29, EYE_NAVY);
  tft.fillCircle(px, py, 24, EYE_BLACK);

  // ----------------------------------------------------------
  // Single large white reflection.
  // It follows the moving pupil so the eye looks alive.
  // No blue dot/reflection inside the black pupil.
  // ----------------------------------------------------------
  int shineX = px - 12 + ((pupilX > 0) ? 1 : (pupilX < 0 ? -1 : 0));
  int shineY = py - 14 + ((pupilY > 0) ? 1 : (pupilY < 0 ? -1 : 0));
  tft.fillCircle(shineX, shineY, 10, EYE_WHITE);
}

// ============================================================
//                    REFERENCE-STYLE MOUTH
// ============================================================

void drawCuteMouth(
  int cx,
  int cy,
  RobotEmotion emotion,
  int frame
)
{
  const uint16_t MOUTH_CYAN = 0x07FF;
  const uint16_t MOUTH_BLUE = 0x05FF;

  if (emotion == EMOTION_SQUISHY)
  {
    // Bold angular puckered mouth.
    for (int t = -1; t <= 1; t++)
    {
      tft.drawLine(cx - 18, cy + 2 + t, cx - 9, cy + 9 + t, MOUTH_CYAN);
      tft.drawLine(cx - 9, cy + 9 + t, cx, cy + 3 + t, MOUTH_CYAN);
      tft.drawLine(cx, cy + 3 + t, cx + 9, cy + 9 + t, MOUTH_CYAN);
      tft.drawLine(cx + 9, cy + 9 + t, cx + 18, cy + 2 + t, MOUTH_CYAN);
    }
    return;
  }

  if (emotion == EMOTION_CURIOUS)
  {
    tft.drawCircle(cx, cy + 5, 12, MOUTH_CYAN);
    tft.drawCircle(cx, cy + 5, 11, MOUTH_CYAN);
    tft.fillCircle(cx, cy + 5, 6, 0x0000);
    return;
  }

  // Bold, sharp-edged reference smile.
  int lift = ((frame % 20) < 10) ? 0 : 1;

  // Neon-blue glow underneath.
  tft.drawLine(cx - 34, cy + 2 - lift, cx - 23, cy + 9 - lift, MOUTH_BLUE);
  tft.drawLine(cx - 23, cy + 9 - lift, cx - 12, cy + 13 - lift, MOUTH_BLUE);
  tft.drawLine(cx - 12, cy + 13 - lift, cx, cy + 15 - lift, MOUTH_BLUE);
  tft.drawLine(cx, cy + 15 - lift, cx + 12, cy + 13 - lift, MOUTH_BLUE);
  tft.drawLine(cx + 12, cy + 13 - lift, cx + 23, cy + 9 - lift, MOUTH_BLUE);
  tft.drawLine(cx + 23, cy + 9 - lift, cx + 34, cy + 2 - lift, MOUTH_BLUE);

  // Thick main smile.
  for (int t = -1; t <= 1; t++)
  {
    tft.drawLine(cx - 32, cy + 1 - lift + t, cx - 23, cy + 7 - lift + t, MOUTH_CYAN);
    tft.drawLine(cx - 23, cy + 7 - lift + t, cx - 13, cy + 11 - lift + t, MOUTH_CYAN);
    tft.drawLine(cx - 13, cy + 11 - lift + t, cx, cy + 13 - lift + t, MOUTH_CYAN);
    tft.drawLine(cx, cy + 13 - lift + t, cx + 13, cy + 11 - lift + t, MOUTH_CYAN);
    tft.drawLine(cx + 13, cy + 11 - lift + t, cx + 23, cy + 7 - lift + t, MOUTH_CYAN);
    tft.drawLine(cx + 23, cy + 7 - lift + t, cx + 32, cy + 1 - lift + t, MOUTH_CYAN);
  }
}

// ============================================================
//                           CHEEKS
// ============================================================

void drawCheek(int x, int y, bool strong)
{
  // Face graphics use only blue tones.
  const uint16_t CHEEK_BLUE = 0x021F;

  if (strong)
  {
    tft.drawLine(x - 7, y, x + 5, y + 3, CHEEK_BLUE);
    tft.drawLine(x - 7, y + 6, x + 5, y + 9, CHEEK_BLUE);
  }
}

// ============================================================
//                       SERVO EMOTIONS
// ============================================================

void moveServosForEmotion(RobotEmotion emotion, int frame)
{
  if (emotion == EMOTION_EXCITED)
  {
    int wave = ((frame / 2) % 9);
    int handAngle = 65 + wave * 7;

    leftHandPosition = handAngle;
    rightHandPosition = 180 - handAngle;
    bodyPosition = 90 + ((frame % 8) < 4 ? 4 : -4);
  }
  else if (emotion == EMOTION_SQUISHY)
  {
    int phase = frame % 8;
    int squeeze = (phase < 4) ? 12 : -4;

    leftHandPosition = constrain(90 + squeeze, 0, 180);
    rightHandPosition = constrain(90 - squeeze, 0, 180);
    bodyPosition = 90 + ((phase % 3) - 1) * 5;
  }
  else
  {
    leftHandPosition = 88;
    rightHandPosition = 92;
    bodyPosition = 90 + ((frame % 6) - 3) * 2;
  }

  servoWriteAngle(SERVO_LEFT_CHANNEL, leftHandPosition);
  servoWriteAngle(SERVO_RIGHT_CHANNEL, rightHandPosition);
  servoWriteAngle(SERVO_BODY_CHANNEL, bodyPosition);
}


// ============================================================
//                        CHECK ICON
// ============================================================

void drawCheckIcon(
  int x,
  int y,
  uint16_t color
)
{
  tft.drawCircle(
    x,
    y,
    23,
    color
  );

  tft.drawCircle(
    x,
    y,
    20,
    color
  );

  tft.drawLine(
    x - 11,
    y,
    x - 3,
    y + 8,
    color
  );

  tft.drawLine(
    x - 3,
    y + 8,
    x + 13,
    y - 10,
    color
  );
}

// ============================================================
//                           X ICON
// ============================================================

void drawXIcon(
  int x,
  int y,
  uint16_t color
)
{
  tft.drawCircle(
    x,
    y,
    23,
    color
  );

  tft.drawLine(
    x - 10,
    y - 10,
    x + 10,
    y + 10,
    color
  );

  tft.drawLine(
    x + 10,
    y - 10,
    x - 10,
    y + 10,
    color
  );
}

// ============================================================
//                       BACK ICON
// ============================================================

void drawBackIcon(
  int x,
  int y,
  uint16_t color
)
{
  tft.drawLine(
    x + 8,
    y,
    x - 8,
    y,
    color
  );

  tft.drawLine(
    x - 8,
    y,
    x - 2,
    y - 6,
    color
  );

  tft.drawLine(
    x - 8,
    y,
    x - 2,
    y + 6,
    color
  );
}

// ============================================================
//                   TOUCH RECTANGLE CHECK
// ============================================================

bool pointInRect(
  int px,
  int py,
  int x,
  int y,
  int w,
  int h
)
{
  return (
    px >= x &&
    px < x + w &&
    py >= y &&
    py < y + h
  );
}

// ============================================================
//                     TOUCH HANDLING
// ============================================================

void handleTouch()
{
  if (!touch.touched())
  {
    return;
  }

  TS_Point p =
    touch.getPoint();

  // ----------------------------------------------------------
  // Convert raw touch coordinates
  // ----------------------------------------------------------

  int rawX = p.x;
  int rawY = p.y;

  int x =
    map(
      rawX,
      TS_MINX,
      TS_MAXX,
      0,
      SCREEN_WIDTH
    );

  int y =
    map(
      rawY,
      TS_MINY,
      TS_MAXY,
      0,
      SCREEN_HEIGHT
    );

  // ----------------------------------------------------------
  // Limit coordinates
  // ----------------------------------------------------------

  x = constrain(
    x,
    0,
    SCREEN_WIDTH - 1
  );

  y = constrain(
    y,
    0,
    SCREEN_HEIGHT - 1
  );

  // ----------------------------------------------------------
  // Serial debug
  // ----------------------------------------------------------

  Serial.print(
    "Touch X: "
  );

  Serial.print(
    x
  );

  Serial.print(
    "  Y: "
  );

  Serial.println(
    y
  );

  delay(150);

  // ==========================================================
  //                 CONNECTED SCREEN
  // ==========================================================

  if (
    currentScreen ==
    SCREEN_CONNECTED
  )
  {
    // The complete TFT is now the robot face.
    // The separate GPIO34 touch sensor controls the emotion.
    // Touching the TFT itself does not change the face.
    return;
  }

  // ==========================================================
  //                     WIFI SCREEN
  // ==========================================================

  if (
    currentScreen ==
    SCREEN_WIFI
  )
  {
    // --------------------------------------------------------
    // Rescan
    // --------------------------------------------------------

    if (
      pointInRect(
        x,
        y,
        245,
        205,
        67,
        28
      )
    )
    {
      scanWiFi();

      return;
    }

    // --------------------------------------------------------
    // Network cards
    // --------------------------------------------------------

    int startY = 55;

    int cardHeight = 35;

    int gap = 4;

    for (
      int i = 0;
      i < networkCount &&
      i < 4;
      i++
    )
    {
      int cardY =
        startY +
        i * (cardHeight + gap);

      if (
        pointInRect(
          x,
          y,
          8,
          cardY,
          304,
          cardHeight
        )
      )
      {
        selectedNetwork =
          i;

        selectedSSID =
          wifiNames[i];

        wifiPassword =
          "";
        showPassword = false;

        // ----------------------------------------------------
        // Previously connected network
        // ----------------------------------------------------
        // If this is the network whose credentials were saved,
        // connect directly without asking for the password.
        // This works even after an ESP32 restart.
        // ----------------------------------------------------

        if (
          savedSSID.length() > 0 &&
          selectedSSID == savedSSID
        )
        {
          wifiPassword =
            savedPassword;

          connectToWiFi();

          return;
        }

        // ----------------------------------------------------
        // Open network
        // ----------------------------------------------------

        if (!wifiSecure[i])
        {
          connectToWiFi();

          return;
        }

        // ----------------------------------------------------
        // Secured network
        // ----------------------------------------------------

        passwordMode =
          true;

        currentScreen =
          SCREEN_PASSWORD;

        drawPasswordScreen();

        return;
      }
    }
  }

  // ==========================================================
  //                   PASSWORD SCREEN
  // ==========================================================

  if (
    currentScreen ==
    SCREEN_PASSWORD
  )
  {
    // --------------------------------------------------------
    // BACK TO WIFI NETWORK LIST
    // --------------------------------------------------------

    if (
      pointInRect(
        x,
        y,
        222,
        5,
        90,
        35
      )
    )
    {
      wifiPassword =
        "";
      showPassword = false;

      selectedSSID =
        "";

      selectedNetwork =
        -1;

      passwordMode =
        false;

      currentScreen =
        SCREEN_WIFI;

      drawWiFiScreen();

      return;
    }

    // --------------------------------------------------------
    // PASSWORD VISIBILITY EYE
    // --------------------------------------------------------

    if (
      pointInRect(
        x,
        y,
        280,
        68,
        32,
        20
      )
    )
    {
      showPassword =
        !showPassword;

      drawPasswordScreen();

      return;
    }

    // --------------------------------------------------------
    // Number row
    // --------------------------------------------------------

    String numbers =
      "1234567890";

    int numberX = 8;
    int numberY = 93;
    int numberW = 29;
    int numberH = 23;

    for (int i = 0; i < 10; i++)
    {
      if (
        pointInRect(
          x,
          y,
          numberX + i * 31,
          numberY,
          numberW,
          numberH
        )
      )
      {
        if (
          wifiPassword.length() <
          32
        )
        {
          wifiPassword +=
            numbers[i];
        }

        drawPasswordScreen();

        return;
      }
    }

    // --------------------------------------------------------
    // QWERTY row
    // --------------------------------------------------------

    String qwerty =
      capsLock ?
      "QWERTYUIOP" :
      "qwertyuiop";

    int qx = 8;
    int qy = 120;
    int qw = 29;
    int qh = 23;

    for (int i = 0; i < 10; i++)
    {
      if (
        pointInRect(
          x,
          y,
          qx + i * 31,
          qy,
          qw,
          qh
        )
      )
      {
        if (
          wifiPassword.length() <
          32
        )
        {
          wifiPassword +=
            qwerty[i];
        }

        drawPasswordScreen();

        return;
      }
    }

    // --------------------------------------------------------
    // ASDF row
    // --------------------------------------------------------

    String asdf =
      capsLock ?
      "ASDFGHJKL" :
      "asdfghjkl";

    int ax = 23;
    int ay = 147;
    int aw = 29;
    int ah = 23;

    for (int i = 0; i < 9; i++)
    {
      if (
        pointInRect(
          x,
          y,
          ax + i * 31,
          ay,
          aw,
          ah
        )
      )
      {
        if (
          wifiPassword.length() <
          32
        )
        {
          wifiPassword +=
            asdf[i];
        }

        drawPasswordScreen();

        return;
      }
    }

    // --------------------------------------------------------
    // CAPS
    // --------------------------------------------------------

    if (
      pointInRect(
        x,
        y,
        8,
        174,
        48,
        23
      )
    )
    {
      capsLock =
        !capsLock;

      drawPasswordScreen();

      return;
    }

    // --------------------------------------------------------
    // ZXCVBNM
    // --------------------------------------------------------

    String zxcv =
      capsLock ?
      "ZXCVBNM" :
      "zxcvbnm";

    int zx = 62;
    int zy = 174;
    int zw = 29;
    int zh = 23;

    for (int i = 0; i < 7; i++)
    {
      if (
        pointInRect(
          x,
          y,
          zx + i * 31,
          zy,
          zw,
          zh
        )
      )
      {
        if (
          wifiPassword.length() <
          32
        )
        {
          wifiPassword +=
            zxcv[i];
        }

        drawPasswordScreen();

        return;
      }
    }

    // --------------------------------------------------------
    // SPACE
    // --------------------------------------------------------

    if (
      pointInRect(
        x,
        y,
        8,
        202,
        130,
        20
      )
    )
    {
      if (
        wifiPassword.length() <
        32
      )
      {
        wifiPassword +=
          " ";
      }

      drawPasswordScreen();

      return;
    }

    // --------------------------------------------------------
    // BACKSPACE
    // --------------------------------------------------------

    if (
      pointInRect(
        x,
        y,
        142,
        202,
        80,
        20
      )
    )
    {
      if (
        wifiPassword.length() >
        0
      )
      {
        wifiPassword.remove(
          wifiPassword.length() - 1
        );
      }

      drawPasswordScreen();

      return;
    }

    // --------------------------------------------------------
    // ENTER
    // --------------------------------------------------------

    if (
      pointInRect(
        x,
        y,
        226,
        202,
        86,
        20
      )
    )
    {
      if (
        wifiPassword.length() >
        0
      )
      {
        connectToWiFi();
      }

      return;
    }
  }
}
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>
#include <XPT2046_Touchscreen.h>

static constexpr int SD_SPI_SCK = 12;
static constexpr int SD_SPI_MISO = 13;
static constexpr int SD_SPI_MOSI = 11;
static constexpr int PIN_TFT_BL = 15;
static constexpr int PIN_TOUCH_CS = 10;
static constexpr int PIN_TOUCH_IRQ = 5;
static constexpr int PIN_SD_CS = 9;

static constexpr int PIN_LEFT = 1;
static constexpr int PIN_RIGHT = 2;
static constexpr int PIN_SELECT = 21;
static constexpr int PIN_BACK = 47;

TFT_eSPI tft;
XPT2046_Touchscreen touch(PIN_TOUCH_CS, PIN_TOUCH_IRQ);

String bookPath;
String bookName;
uint16_t pageCount = 0;
uint16_t currentPage = 1;
bool controlsVisible = true;
bool sdReady = false;
uint32_t lastInputMs = 0;

bool jpegOutput(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap) {
  if (y >= tft.height() || x >= tft.width()) return true;
  tft.pushImage(x, y, w, h, bitmap);
  return true;
}

String pageFilename(uint16_t page) {
  char name[16];
  snprintf(name, sizeof(name), "/%04u.jpg", page);
  return bookPath + name;
}

uint16_t countPages(const String &path) {
  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) return 0;
  uint16_t count = 0;
  File entry = dir.openNextFile();
  while (entry) {
    if (!entry.isDirectory()) {
      String n = String(entry.name());
      n.toLowerCase();
      if (n.endsWith(".jpg") || n.endsWith(".jpeg")) count++;
    }
    entry.close();
    entry = dir.openNextFile();
  }
  dir.close();
  return count;
}

bool findFirstBook() {
  File root = SD.open("/BOOKS");
  if (!root || !root.isDirectory()) return false;
  File entry = root.openNextFile();
  while (entry) {
    if (entry.isDirectory()) {
      String name = String(entry.name());
      int slash = name.lastIndexOf('/');
      if (slash >= 0) name = name.substring(slash + 1);
      bookPath = "/BOOKS/" + name;
      bookName = name;
      entry.close();
      root.close();
      pageCount = countPages(bookPath);
      return pageCount > 0;
    }
    entry.close();
    entry = root.openNextFile();
  }
  root.close();
  return false;
}

void drawHeader() {
  tft.fillRect(0, 0, 240, 24, TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(bookName.substring(0, 18), 5, 5, 2);
  char status[24];
  snprintf(status, sizeof(status), "%u/%u", currentPage, pageCount);
  tft.drawRightString(status, 235, 5, 2);
}

void drawFooter() {
  tft.fillRect(0, 296, 240, 24, TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Tap left: prev     Tap right: next", 120, 302, 1);
}

void showMessage(const String &a, const String &b = "") {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(a, 120, 130, 2);
  if (b.length()) tft.drawCentreString(b, 120, 158, 2);
}

void renderPage() {
  if (!sdReady || pageCount == 0) return;
  String path = pageFilename(currentPage);
  if (!SD.exists(path)) {
    showMessage("Page image missing", path);
    return;
  }

  tft.fillScreen(TFT_WHITE);
  TJpgDec.setCallback(jpegOutput); // Required: send decoded JPEG blocks to the TFT
  TJpgDec.setJpgScale(4); // 960x1280 source -> 240x320 output
  TJpgDec.setSwapBytes(true);
  TJpgDec.drawSdJpg(0, 0, path.c_str());

  if (controlsVisible) {
    drawHeader();
    drawFooter();
  }
  Serial.printf("PAGE %u/%u: %s\n", currentPage, pageCount, path.c_str());
}

void nextPage() {
  if (currentPage < pageCount) {
    currentPage++;
    renderPage();
  }
}

void previousPage() {
  if (currentPage > 1) {
    currentPage--;
    renderPage();
  }
}

void handleTouch() {
  if (!touch.touched()) return;
  TS_Point p = touch.getPoint();
  // Generic XPT2046 mapping; adjust these raw bounds if the panel orientation differs.
  int x = map(p.x, 250, 3800, 0, 239);
  int y = map(p.y, 250, 3800, 0, 319);
  x = constrain(x, 0, 239);
  y = constrain(y, 0, 319);

  if (millis() - lastInputMs < 250) return;
  lastInputMs = millis();

  if (x < 80) previousPage();
  else if (x > 160) nextPage();
  else {
    controlsVisible = !controlsVisible;
    renderPage();
  }
  while (touch.touched()) delay(5);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_TFT_BL, OUTPUT);
  digitalWrite(PIN_TFT_BL, HIGH);

  pinMode(PIN_LEFT, INPUT_PULLUP);
  pinMode(PIN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_SELECT, INPUT_PULLUP);
  pinMode(PIN_BACK, INPUT_PULLUP);

  SPI.begin(SD_SPI_SCK, SD_SPI_MISO, SD_SPI_MOSI);
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);

  touch.begin();
  touch.setRotation(0);

  showMessage("Acquirer Eshit", "Starting SD card...");
  sdReady = SD.begin(PIN_SD_CS, SPI, 20000000);
  if (!sdReady) {
    showMessage("SD card failed", "Check card / wiring");
    Serial.println("ERROR: SD initialization failed");
    return;
  }

  if (!findFirstBook()) {
    showMessage("No book found", "Copy /BOOKS/<name>/0001.jpg");
    Serial.println("No JPEG book found under /BOOKS");
    return;
  }

  Serial.printf("Book: %s (%u pages)\n", bookName.c_str(), pageCount);
  renderPage();
}

void loop() {
  if (!sdReady || pageCount == 0) {
    delay(100);
    return;
  }

  handleTouch();

  if (digitalRead(PIN_LEFT) == LOW) {
    previousPage();
    delay(220);
  }
  if (digitalRead(PIN_RIGHT) == LOW) {
    nextPage();
    delay(220);
  }
  if (digitalRead(PIN_SELECT) == LOW) {
    controlsVisible = !controlsVisible;
    renderPage();
    delay(250);
  }
  if (digitalRead(PIN_BACK) == LOW) {
    currentPage = 1;
    renderPage();
    delay(250);
  }
}

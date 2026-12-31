#include "display_manager.h"
#include "FreeSansBold36pt7b.h"
#include "Fonts/FreeSansBold18pt7b.h"
#include "Fonts/FreeSansBold12pt7b.h"
#include "icons.h"

DisplayManager::DisplayManager(int8_t cs, int8_t dc, int8_t rst, int8_t busy)
    : _display(GxEPD2_420_GDEY042T81(cs, dc, rst, busy)) {
}

void DisplayManager::begin() {
    _display.init(0, true, 2, false);
    _display.setRotation(1);
    _display.setTextColor(GxEPD_BLACK);
}

static constexpr const char* NVS_NS = "kyndora";

void DisplayManager::loadState() {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, true)) return;

    if (prefs.isKey("w_temp")) {
        _weatherTemp  = prefs.getFloat("w_temp", 0);
        _weatherCode  = prefs.getInt("w_code", 0);
        _weatherIsDay = prefs.getBool("w_day", true);
        _weatherWindy = prefs.getBool("w_windy", false);
        _hasWeather = true;
    }

    _message   = prefs.getString("msg", "");
    _messageTs = (time_t)prefs.getULong64("msg_ts", 0);

    if (prefs.getBytesLength("doodle") == sizeof(_doodleBuffer)) {
        prefs.getBytes("doodle", _doodleBuffer, sizeof(_doodleBuffer));
        _hasDoodle = true;
    }
    prefs.end();
}

void DisplayManager::saveWeather() {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) return;
    prefs.putFloat("w_temp", _weatherTemp);
    prefs.putInt("w_code", _weatherCode);
    prefs.putBool("w_day", _weatherIsDay);
    prefs.putBool("w_windy", _weatherWindy);
    prefs.end();
}

void DisplayManager::saveMessage() {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) return;
    prefs.putString("msg", _message);
    prefs.putULong64("msg_ts", (uint64_t)_messageTs);
    prefs.end();
}

void DisplayManager::saveDoodle() {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) return;
    prefs.putBytes("doodle", _doodleBuffer, sizeof(_doodleBuffer));
    prefs.end();
}

void DisplayManager::showSetupScreen() {
    _display.setFullWindow();

    const char* line1 = "Setup Device";
    const char* line2 = "via Kyndora App!";

    _display.setFont(&FreeSansBold18pt7b);
    _display.setTextSize(1);
    int16_t x1_1, y1_1;
    uint16_t tw1, th1;
    _display.getTextBounds(line1, 0, 0, &x1_1, &y1_1, &tw1, &th1);

    _display.setFont(&FreeSansBold12pt7b);
    _display.setTextSize(1);
    int16_t x1_2, y1_2;
    uint16_t tw2, th2;
    _display.getTextBounds(line2, 0, 0, &x1_2, &y1_2, &tw2, &th2);

    int16_t lineSpacing = 20;
    uint16_t totalHeight = th1 + lineSpacing + th2;

    int16_t cursorX1 = (_display.width() - tw1) / 2 - x1_1;
    int16_t cursorX2 = (_display.width() - tw2) / 2 - x1_2;

    int16_t startY = (_display.height() - totalHeight) / 2;

    int16_t cursorY1 = startY - y1_1;
    int16_t cursorY2 = startY + th1 + lineSpacing - y1_2;

    _display.firstPage();
    do {
        _display.fillScreen(GxEPD_WHITE);

        _display.setFont(&FreeSansBold18pt7b);
        _display.setCursor(cursorX1, cursorY1);
        _display.print(line1);

        _display.setFont(&FreeSansBold12pt7b);
        _display.setCursor(cursorX2, cursorY2);
        _display.print(line2);
    } while (_display.nextPage());
}

void DisplayManager::showUpdateScreen() {
    _display.setFullWindow();

    const char* line1 = "Updating...";
    const char* line2 = "Please do not unplug the device...";

    _display.setFont(&FreeSansBold18pt7b);
    _display.setTextSize(1);
    int16_t x1_1, y1_1;
    uint16_t tw1, th1;
    _display.getTextBounds(line1, 0, 0, &x1_1, &y1_1, &tw1, &th1);

    _display.setFont(&FreeSansBold12pt7b);
    _display.setTextSize(1);
    int16_t x1_2, y1_2;
    uint16_t tw2, th2;
    _display.getTextBounds(line2, 0, 0, &x1_2, &y1_2, &tw2, &th2);

    int16_t lineSpacing = 20;
    uint16_t totalHeight = th1 + lineSpacing + th2;

    int16_t cursorX1 = (_display.width() - tw1) / 2 - x1_1;
    int16_t cursorX2 = (_display.width() - tw2) / 2 - x1_2;

    int16_t startY = (_display.height() - totalHeight) / 2;

    int16_t cursorY1 = startY - y1_1;
    int16_t cursorY2 = startY + th1 + lineSpacing - y1_2;

    _display.firstPage();
    do {
        _display.fillScreen(GxEPD_WHITE);

        _display.setFont(&FreeSansBold18pt7b);
        _display.setCursor(cursorX1, cursorY1);
        _display.print(line1);

        _display.setFont(&FreeSansBold12pt7b);
        _display.setCursor(cursorX2, cursorY2);
        _display.print(line2);
    } while (_display.nextPage());
}

void DisplayManager::updateCountdown() {
    if (_returnTime == 0) {
        setCountdownText("");
        return;
    }

    time_t now;
    time(&now);
    long diff = _returnTime - now;

    if (diff <= 0) {
        setCountdownText("Finally!");
        return;
    }

    int days = diff / 86400;
    int hours = (diff % 86400) / 3600;
    int minutes = (diff % 3600) / 60;

    String dStr = (days == 1) ? " Day, " : " Days, ";
    String hStr = (hours == 1) ? " Hour and " : " Hours and ";
    String mStr = (minutes == 1) ? " Minute" : " Minutes";

    String text = "";
    if (days > 0) {
        text = String(days) + dStr + String(hours) + hStr + String(minutes) + mStr;
    } else if (hours > 0) {
        text = String(hours) + hStr + String(minutes) + mStr;
    } else {
        text = String(minutes) + mStr;
    }

    setCountdownText(text);
}

void DisplayManager::setWifiState(WifiIconState state) {
    if (_wifiInitialized && _wifiState == state) return;
    _wifiState = state;
    _wifiInitialized = true;
    updateTopBar();
}

void DisplayManager::setTime(int hour, int minute) {
    if (_hasTime && _hour == hour && _minute == minute) return;
    _hour = hour;
    _minute = minute;
    _hasTime = true;
    updateTimeRow();
}

void DisplayManager::setWeather(float temp, int code, bool isDay, bool windy) {
    const bool changed = !_hasWeather || temp != _weatherTemp || code != _weatherCode
                         || isDay != _weatherIsDay || windy != _weatherWindy;
    _weatherTemp = temp;
    _weatherCode = code;
    _weatherIsDay = isDay;
    _weatherWindy = windy;
    _hasWeather = true;
    if (!changed) return;
    saveWeather();
    updateWeatherRow();
}

void DisplayManager::setMessage(const String& text, time_t timestamp) {
    const bool fromSync = timestamp != 0;

    if (fromSync && text == _message) {
        if (_messageTs != timestamp) {
            _messageTs = timestamp;
            saveMessage();
        }
        return;
    }

    _message = text;
    _messageTs = fromSync ? timestamp : time(nullptr);
    saveMessage();
    updateMessageRow();
    updateTopBar();
}

void DisplayManager::setDoodle(const String& hexString) {
    constexpr int BYTES = DOODLE_SIZE * DOODLE_SIZE / 8;
    if (hexString.length() != BYTES * 2) return;

    uint8_t decoded[BYTES];
    for (int i = 0; i < BYTES; i++) {
        decoded[i] = (uint8_t) strtol(hexString.substring(i * 2, i * 2 + 2).c_str(), NULL, 16);
    }

    if (_hasDoodle && memcmp(decoded, _doodleBuffer, BYTES) == 0) return;

    memcpy(_doodleBuffer, decoded, BYTES);
    _hasDoodle = true;
    saveDoodle();
    updateImagesRow();
}

void DisplayManager::setReturnTime(time_t timestamp) {
    _returnTime = timestamp;
    updateCountdown();
}

void DisplayManager::setCountdownText(const String& text) {
    _countdownText = text;
    updateCountdownRow();
}

void DisplayManager::setLocationText(const String& text) {
    _locationText = text;
    updateLocationRow();
}

void DisplayManager::setLocationStale(bool stale) {
    if (_locationStale == stale) return;
    _locationStale = stale;
    updateLocationRow();
}

void DisplayManager::partialRefresh(int16_t y, int16_t h, void (DisplayManager::*paintFn)()) {
    const int16_t w = _display.width();

    _display.setPartialWindow(0, y, w, h);
    _display.firstPage();
    do {
        _display.fillRect(0, y, w, h, GxEPD_WHITE);
        (this->*paintFn)();
    } while (_display.nextPage());

    registerPartialUpdate();
}

void DisplayManager::registerPartialUpdate() {
    _partialUpdateCount++;
    if (_partialUpdateCount >= FULL_REFRESH_THRESHOLD) {
        renderFull();
    }
}

void DisplayManager::updateTopBar() { partialRefresh(TOP_BAR_Y, TOP_BAR_H, &DisplayManager::paintTopBar); }
void DisplayManager::updateTimeRow() { partialRefresh(TIME_Y, TIME_H, &DisplayManager::paintTime); }
void DisplayManager::updateWeatherRow() { partialRefresh(WEATHER_Y, WEATHER_H, &DisplayManager::paintWeather); }
void DisplayManager::updateMessageRow() { partialRefresh(MESSAGE_Y, MESSAGE_H, &DisplayManager::paintMessage); }
void DisplayManager::updateImagesRow() { partialRefresh(IMAGES_Y, IMAGES_H, &DisplayManager::paintImages); }
void DisplayManager::updateCountdownRow() { partialRefresh(COUNTDOWN_Y, COUNTDOWN_H, &DisplayManager::paintCountdown); }
void DisplayManager::updateLocationRow() { partialRefresh(LOCATION_Y, LOCATION_H, &DisplayManager::paintLocation); }

void DisplayManager::renderFull() {
    _display.setFullWindow();
    _display.firstPage();
    do {
        _display.fillScreen(GxEPD_WHITE);
        paintTopBar();
        paintTime();
        paintWeather();
        paintMessage();
        paintImages();
        paintCountdown();
        paintLocation();
    } while (_display.nextPage());

    _partialUpdateCount = 0;
}

void DisplayManager::paintTopBar() {
    String freshness = buildFreshnessText();
    if (freshness.length() > 0) {
        _display.setFont();
        _display.setTextSize(2);
        _display.setCursor(10, TOP_BAR_Y + TOP_BAR_H / 2 + 4);
        _display.print(freshness);
    }

    const uint8_t* icon = wifiIconBitmap();
    int16_t iconX = _display.width() - WIFI_ICON_TARGET_SIZE - 10;
    int16_t iconY = TOP_BAR_Y + (TOP_BAR_H - WIFI_ICON_TARGET_SIZE) / 2;
    drawIconBitmap(icon, iconX, iconY, WIFI_ICON_TARGET_SIZE);
}

void DisplayManager::paintTime() {
    if (!_hasTime) return;

    char buffer[6];
    sprintf(buffer, "%02d:%02d", _hour, _minute);

    _display.setFont(&DejaVuSans_Bold36pt7b);
    _display.setTextSize(1);

    int16_t x1, y1;
    uint16_t tw, th;
    _display.getTextBounds(buffer, 0, 0, &x1, &y1, &tw, &th);

    int16_t cursorX = (_display.width() - tw) / 2 - x1;
    int16_t cursorY = centeredCursorY(TIME_Y, TIME_H, y1, th);

    _display.setCursor(cursorX, cursorY);
    _display.print(buffer);
}

void DisplayManager::paintWeather() {
    if (!_hasWeather) return;

    const uint8_t* icon = selectWeatherIcon();
    String tempText = String(_weatherTemp, 1) + " C";

    _display.setFont();
    _display.setTextSize(2);

    int16_t x1, y1;
    uint16_t tw, th;
    _display.getTextBounds(tempText, 0, 0, &x1, &y1, &tw, &th);

    int16_t gap = 10;
    int16_t totalWidth = WEATHER_ICON_TARGET_SIZE + gap + tw;
    int16_t startX = (_display.width() - totalWidth) / 2;
    int16_t iconY = WEATHER_Y + (WEATHER_H - WEATHER_ICON_TARGET_SIZE) / 2;
    // If icon is to low
    // constexpr int16_t WEATHER_ICON_Y_OFFSET = -2;
    // int16_t iconY = WEATHER_Y + (WEATHER_H - WEATHER_ICON_TARGET_SIZE) / 2 + WEATHER_ICON_Y_OFFSET;

    drawIconBitmap(icon, startX, iconY, WEATHER_ICON_TARGET_SIZE);

    int16_t cursorY = centeredCursorY(WEATHER_Y, WEATHER_H, y1, th);
    _display.setCursor(startX + WEATHER_ICON_TARGET_SIZE + gap - x1, cursorY);
    _display.print(tempText);
}

void DisplayManager::paintMessage() {
    if (_message.length() == 0) return;

    _display.setFont();
    _display.setTextSize(2);

    int16_t x1, y1;
    uint16_t tw, th;
    _display.getTextBounds(_message, 0, 0, &x1, &y1, &tw, &th);

    int16_t cursorX = (_display.width() - tw) / 2 - x1;
    int16_t cursorY = centeredCursorY(MESSAGE_Y, MESSAGE_H, y1, th);

    _display.setCursor(cursorX, cursorY);
    _display.print(_message);
}

void DisplayManager::paintImages() {
    if (!_hasDoodle) return;

    int16_t gap = 20;
    int16_t totalWidth = DOODLE_SIZE * 2 + gap;
    int16_t startX = (_display.width() - totalWidth) / 2;
    int16_t imgY = IMAGES_Y + (IMAGES_H - DOODLE_SIZE) / 2;

    _display.drawBitmap(startX, imgY, _doodleBuffer, DOODLE_SIZE, DOODLE_SIZE, GxEPD_BLACK);
    _display.drawBitmap(startX + DOODLE_SIZE + gap, imgY, _doodleBuffer, DOODLE_SIZE, DOODLE_SIZE, GxEPD_BLACK);
}

void DisplayManager::paintCountdown() {
    if (_countdownText.length() == 0) return;

    _display.setFont();
    _display.setTextSize(1);

    int16_t x1, y1;
    uint16_t tw, th;
    _display.getTextBounds(_countdownText, 0, 0, &x1, &y1, &tw, &th);

    int16_t cursorX = (_display.width() - tw) / 2 - x1;
    int16_t cursorY = centeredCursorY(COUNTDOWN_Y, COUNTDOWN_H, y1, th);

    _display.setCursor(cursorX, cursorY);
    _display.print(_countdownText);
}

void DisplayManager::paintLocation() {
    if (_locationText.length() == 0) return;

    _display.setFont();
    _display.setTextSize(2);

    int16_t x1, y1;
    uint16_t tw, th;
    _display.getTextBounds(_locationText, 0, 0, &x1, &y1, &tw, &th);

    int16_t iconSize = 28;
    int16_t gap = 10;
    int16_t totalWidth = iconSize + gap + tw;
    int16_t startX = (_display.width() - totalWidth) / 2;

    drawIconBitmap(locationIconBitmap(), startX, LOCATION_Y + (LOCATION_H - iconSize) / 2, iconSize);

    int16_t cursorY = centeredCursorY(LOCATION_Y, LOCATION_H, y1, th);
    _display.setCursor(startX + iconSize + gap - x1, cursorY);
    _display.print(_locationText);
}

String DisplayManager::buildFreshnessText() {
    if (_messageTs == 0) return "";

    tm nowTm{};
    if (!getLocalTime(&nowTm, 0)) return "";

    tm msgTm{};
    localtime_r(&_messageTs, &msgTm);

    tm nowMidnight = nowTm;
    nowMidnight.tm_hour = 0; nowMidnight.tm_min = 0; nowMidnight.tm_sec = 0;
    nowMidnight.tm_isdst = -1;
    time_t nowMidnightEpoch = mktime(&nowMidnight);

    tm msgMidnight = msgTm;
    msgMidnight.tm_hour = 0; msgMidnight.tm_min = 0; msgMidnight.tm_sec = 0;
    msgMidnight.tm_isdst = -1;
    time_t msgMidnightEpoch = mktime(&msgMidnight);

    long daysDiff = (long)((nowMidnightEpoch - msgMidnightEpoch) / 86400);

    if (daysDiff <= 0) return "";
    if (daysDiff == 1) return "Yesterday";

    char buffer[20];
    sprintf(buffer, "%02d:%02d %02d.%02d.", msgTm.tm_hour, msgTm.tm_min, msgTm.tm_mday, msgTm.tm_mon + 1);
    return String(buffer);
}

const uint8_t* DisplayManager::selectWeatherIcon() const {
    int code = _weatherCode;
    bool isDay = _weatherIsDay;
    bool windy = _weatherWindy;

    if (code >= 95) {
        return ICON_THUNDERSTORM;
    }
    if ((code >= 71 && code <= 77) || (code >= 85 && code <= 86)) {
        return ICON_WEATHER_SNOWY;
    }
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
        return ICON_RAINY;
    }
    if (code == 45 || code == 48) {
        return ICON_MIST;
    }
    if (windy && code <= 3) {
        return ICON_AIR;
    }
    if (code == 0) {
        return isDay ? ICON_CLEAR_DAY : ICON_MOON_STARS;
    }
    if (code == 1 || code == 2) {
        return isDay ? ICON_PARTLY_CLOUDY_DAY : ICON_PARTLY_CLOUDY_NIGHT;
    }
    return ICON_CLOUD;
}

const uint8_t* DisplayManager::wifiIconBitmap() const {
    switch (_wifiState) {
        case WIFI_ICON_NOT_SETUP: return ICON_WIFI_NOT_SET_UP;
        case WIFI_ICON_NOT_CONNECTED: return ICON_WIFI_NOT_CONNECTED;
        case WIFI_ICON_ALERT: return ICON_WIFI_ALERT;
        case WIFI_ICON_STRENGTH_1: return ICON_WIFI_STRENGTH_1;
        case WIFI_ICON_STRENGTH_2: return ICON_WIFI_STRENGTH_2;
        case WIFI_ICON_STRENGTH_3: return ICON_WIFI_STRENGTH_3;
        default: return ICON_WIFI_STRENGTH_4;
    }
}

int16_t DisplayManager::centeredCursorY(int16_t rowY, int16_t rowH, int16_t y1, uint16_t th) const {
    return rowY + (rowH - (int16_t)th) / 2 - y1;
}

void DisplayManager::drawIconBitmap(const uint8_t* bitmap, int16_t x, int16_t y, int16_t targetSize) {
    const int16_t rowBytes = (WEATHER_ICON_SIZE + 7) / 8;

    for (int16_t ty = 0; ty < targetSize; ty++) {
        int16_t srcY = (ty * WEATHER_ICON_SIZE) / targetSize;
        for (int16_t tx = 0; tx < targetSize; tx++) {
            int16_t srcX = (tx * WEATHER_ICON_SIZE) / targetSize;

            uint8_t byteVal = pgm_read_byte(&bitmap[srcY * rowBytes + (srcX / 8)]);
            bool isSet = byteVal & (1 << (7 - (srcX % 8)));

            if (isSet) {
                _display.drawPixel(x + tx, y + ty, GxEPD_BLACK);
            }
        }
    }
}

const uint8_t* DisplayManager::locationIconBitmap() const {
    return _locationStale ? ICON_LOCATION_OFF : ICON_LOCATION_ON;
}
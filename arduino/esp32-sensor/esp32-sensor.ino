#include <WiFi.h>
#include <HTTPClient.h>
#include <RadioLib.h>
#include <U8g2lib.h>
#include <WiFiMulti.h> 
#include "time.h"

//========== WiFi multi 物件 ====
WiFiMulti wifiMulti;

// ===== 多組 WiFi 設定 =====
const char* ssid1     = "Stephen_3F";
const char* password1 = "root1234";

const char* ssid2     = "enohpi61";
const char* password2 = "toortoor";

// 記錄目前 WiFi 名稱
String currentWiFi = "";

// ===== NTP 設定 =====
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 8 * 3600; // 台北 GMT+8
const int   daylightOffset_sec = 0;

// ===== API =====
String API_URL = "https://shannan-indiscretionary-inaccurately.ngrok-free.dev/api/sensor-data";

// ===== OLED =====
#define I2C_SDA     4
#define I2C_SCL     15
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, I2C_SCL, I2C_SDA);

// ===== AM2120 =====
#define AM2120_PIN 32

float temperature = 0.0;
float humidity = 0.0;
unsigned long lastPostTime = 0;
int countdownSec = 10;

//====================== AM2120 ======================
bool readAM2120(float &h, float &t) {
    uint8_t data[5] = {0,0,0,0,0};
    pinMode(AM2120_PIN, OUTPUT);
    digitalWrite(AM2120_PIN, LOW);
    delayMicroseconds(1800);
    digitalWrite(AM2120_PIN, HIGH);
    delayMicroseconds(30);
    pinMode(AM2120_PIN, INPUT);

    unsigned long tStart = micros();
    while (digitalRead(AM2120_PIN) == HIGH) if (micros()-tStart > 100) return false;
    while (digitalRead(AM2120_PIN) == LOW) if (micros()-tStart > 200) return false;
    while (digitalRead(AM2120_PIN) == HIGH) if (micros()-tStart > 200) return false;

    for (int i=0;i<40;i++){
        while(digitalRead(AM2120_PIN)==LOW);
        unsigned long tHigh = micros();
        while(digitalRead(AM2120_PIN)==HIGH);
        if((micros()-tHigh) > 40) data[i/8] |= (1 << (7-(i%8)));
    }

    if ((uint8_t)(data[0]+data[1]+data[2]+data[3]) != data[4]) return false;

    h = ((data[0]<<8)+data[1])*0.1;
    t = (((data[2]&0x7F)<<8)+data[3])*0.1;
    if (data[2]&0x80) t = -t;
    return true;
}

//====================== WiFi 連線 ======================
void initWiFi() {
    wifiMulti.addAP(ssid1, password1);
    wifiMulti.addAP(ssid2, password2);

    Serial.println("Connecting to WiFi...");
    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB08_tr);
    oled.drawStr(0,12,"Connecting WiFi...");
    oled.sendBuffer();

    while (wifiMulti.run() != WL_CONNECTED) {
        Serial.print(".");
        delay(1000);
    }

    // ★ 取得目前 WiFi 名稱
    currentWiFi = WiFi.SSID();

    Serial.println("\nWiFi connected!");
    Serial.print("Connected SSID: ");
    Serial.println(currentWiFi);

    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    // OLED 顯示 WiFi 名稱
    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB08_tr);
    oled.drawStr(0,12,"WiFi Connected!");
    oled.setCursor(0,28);
    oled.print("SSID: ");
    oled.print(currentWiFi);
    oled.sendBuffer();

    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
}

//====================== 上傳後端 ======================
void sendToBackend(float temp, float hum) {
    if(WiFi.status() != WL_CONNECTED) return;

    struct tm timeinfo;
    if(!getLocalTime(&timeinfo)){
        Serial.println("Failed to get time");
        return;
    }

    char timeStr[16];
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);

    HTTPClient http;
    http.begin(API_URL);
    http.addHeader("Content-Type","application/json");

    String json = "{\"temp\":"+String(temp)+
                  ",\"hum\":"+String(hum)+
                  ",\"timestamp\":\""+String(timeStr)+"\"}";

    int code = http.POST(json);
    Serial.println("POST code: "+String(code));
    Serial.println(json);
    http.end();

    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB08_tr);
    oled.drawStr(0,16,"TX sent!");
    oled.sendBuffer();
}

//====================== Setup ======================
void setup(){
    Serial.begin(115200);
    oled.begin();
    initWiFi();
}

//====================== Loop ======================
void loop(){
    readAM2120(humidity, temperature);

    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB08_tr);

    oled.setCursor(0,12);
    oled.print("Temp: "); oled.print(temperature,1); oled.print(" C");

    oled.setCursor(0,28);
    oled.print("Hum : "); oled.print(humidity,1); oled.print(" %");

    oled.setCursor(0,44);
    oled.print("Next TX: "); oled.print(countdownSec); oled.print("s");

    // ★ OLED 顯示 WiFi 名稱
    oled.setCursor(0,60);
    oled.print("WiFi: ");
    oled.print(currentWiFi);

    oled.sendBuffer();


    if(millis() - lastPostTime >= 1000){
        lastPostTime = millis();
        countdownSec--;
    }

    if(countdownSec <= 0){
        countdownSec = 10;
        sendToBackend(temperature,humidity);
    }
}

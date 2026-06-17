#define BLYNK_PRINT Serial
#define BLYNK_TEMPLATE_ID "TMPL6f4m4zbtw"
#define BLYNK_TEMPLATE_NAME "fan"

#include <WiFi.h>
#include <WiFiManager.h>
#include <BlynkSimpleEsp32.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
//--------------------------------------------------
// Blynk
//--------------------------------------------------
#define Vpower V0
#define Vsw1   V1
#define Vsw2   V2
#define Vsw3   V3

#define Vreset V10

#define Vled1  V4
#define Vled2  V5
#define Vled3  V6
//--------------------------------------------------
// Blynk 認證
//--------------------------------------------------
char auth[] = "";
//--------------------------------------------------
// 繼電器
//--------------------------------------------------
#define RELAY_LOW 23
#define RELAY_MID 21
#define RELAY_HIGH 19
//--------------------------------------------------
// WS2812
//--------------------------------------------------
#define WS2812_PIN 22
#define NUMPIXELS 8

Adafruit_NeoPixel pixel(NUMPIXELS, WS2812_PIN, NEO_GRB + NEO_KHZ800);
//--------------------------------------------------
// Preferences
//--------------------------------------------------
Preferences prefs;
int mode = 0;
//--------------------------------------------------
// WIFI連線狀態
//--------------------------------------------------
enum ConnectionState
{
	WIFI_DISCONNECTED,
  WIFI_CONNECTING,
  BLYNK_CONNECTED_STATE
};
ConnectionState connState = WIFI_DISCONNECTED;
//--------------------------------------------------
// WiFi設定
//--------------------------------------------------
WiFiManager wm;
//--------------------------------------------------
// Relay 控制
//--------------------------------------------------
void allOff(){
  digitalWrite(RELAY_LOW, LOW);
  digitalWrite(RELAY_MID, LOW);
  digitalWrite(RELAY_HIGH, LOW);
}
void applyRelay(int m){
  allOff();
  switch (m){
    case 1:
      digitalWrite(RELAY_LOW, HIGH);
      break;
    case 2:
      digitalWrite(RELAY_MID, HIGH);
      break;
    case 3:
      digitalWrite(RELAY_HIGH, HIGH);
      break;
  }
}
//--------------------------------------------------
// Blynk LED Widget 更新
//--------------------------------------------------

void updateBlynkLEDs(){
  Blynk.virtualWrite(Vled1, mode == 1);
  Blynk.virtualWrite(Vled2, mode == 2);
  Blynk.virtualWrite(Vled3, mode == 3);
}
//--------------------------------------------------
// WS2812 網路狀態
//--------------------------------------------------
void updateNetLED(){
  pixel.clear();
  unsigned long now = millis();
  // 網路狀態顯示
  switch (connState){
    case WIFI_DISCONNECTED:
      pixel.setPixelColor(0, pixel.Color(10, 0, 0));
      break;
    case WIFI_CONNECTING:
      pixel.setPixelColor(0, pixel.Color(10, 5, 0));
      break;
    case BLYNK_CONNECTED_STATE:
      pixel.setPixelColor(0, pixel.Color(0, 10, 0));
      break;
  }
}
//--------------------------------------------------
// WS2812 風速顯示
//--------------------------------------------------
void updateFanSpeedLED(){
  switch (mode){
    case 1:
      for (int i = 1; i < 3; i++){
        pixel.setPixelColor(i, pixel.Color(0, (162)/10, (255)/10));
      }
      break;
    case 2:
      for (int i = 1; i < 5; i++){
        pixel.setPixelColor(i, pixel.Color(0, (32)/10, (255)/10));
      }
      break;
    case 3:
      for (int i = 1; i < NUMPIXELS; i++){
        pixel.setPixelColor(i, pixel.Color((93)/10, 0, (255)/10));
      }
      break;
  }
  pixel.show();
}
//--------------------------------------------------
// Mode 控制
//--------------------------------------------------
void applyMode(int newMode){
  if (mode == newMode)
    return;

  mode = newMode;

  prefs.putInt("mode", mode);

  updateBlynkLEDs();
  updateFanSpeedLED();
  applyRelay(mode);

  Serial.print("Mode = ");
  if (mode == 0){
    Serial.println("Off");
  } else if (mode == 1){
    Serial.println("Low");
  } else if (mode == 2){
    Serial.println("Medium");
  } else if (mode == 3){
    Serial.println("High");
  }
}

//--------------------------------------------------
// Blynk 關閉
//--------------------------------------------------
BLYNK_WRITE(Vpower){
  if (param.asInt()){
    applyMode(0);
  }
}
//--------------------------------------------------
// Blynk 低速
//--------------------------------------------------
BLYNK_WRITE(Vsw1)
{
  if (param.asInt()){
    applyMode(1);
  }
}
//--------------------------------------------------
// Blynk 中速
//--------------------------------------------------
BLYNK_WRITE(Vsw2){
  if (param.asInt()){
    applyMode(2);
  }
}
//--------------------------------------------------
// Blynk 高速
//--------------------------------------------------
BLYNK_WRITE(Vsw3){
  if (param.asInt()){
    applyMode(3);
  }
}
//--------------------------------------------------
// Blynk WiFi Reset
//--------------------------------------------------
BLYNK_WRITE(Vreset){
	if (param.asInt()){
		Serial.println("Reset WiFi Triggered");
		delay(500);
		ESP.restart();   // 重開進配網
	}
}
//--------------------------------------------------
// Blynk連線成功
//--------------------------------------------------
BLYNK_CONNECTED(){
  connState = BLYNK_CONNECTED_STATE;

  updateBlynkLEDs();
  updateNetLED();

  Serial.println("Blynk Connected");
}
//--------------------------------------------------
// Setup
//--------------------------------------------------
void setup(){
  Serial.begin(115200);

  // Relay
  pinMode(RELAY_LOW, OUTPUT);
  pinMode(RELAY_MID, OUTPUT);
  pinMode(RELAY_HIGH, OUTPUT);
  allOff();

  // WS2812
  pixel.begin();
  pixel.clear();
  pixel.show();

  connState = WIFI_DISCONNECTED;
  updateNetLED();

  // Preferences
  prefs.begin("fan", false);
  // 讀取上次模式
  mode = prefs.getInt("mode", 0);

  Serial.print("Restore Mode = ");
  Serial.println(mode);

  updateBlynkLEDs();
  updateFanSpeedLED();
  applyRelay(mode);

  // WiFi
	wm.setConfigPortalTimeout(120); // 設定配網模式逾時時間（秒）
	wm.setConnectTimeout(5); // 設定連線逾時時間（秒）
	wm.setDebugOutput(false);
  bool res = wm.autoConnect("ESP32_Fan");
  if (!res){
    Serial.println("WiFi connect failed");
    wm.startConfigPortal("ESP32_Fan"); // 重新進入配網模式
  }
	Serial.println("WiFi Connected");

	connState = WIFI_CONNECTING;

  updateNetLED();
  updateFanSpeedLED();

	// Blynk
  Blynk.config(auth);
	if (!Blynk.connect()){
		Serial.println("Blynk Not Connected(offline mode)");
	}
}
//--------------------------------------------------
// Loop
//--------------------------------------------------
void loop(){
  Blynk.run();

  static unsigned long lastCheck = 0;
  if(millis() - lastCheck > 50){
    lastCheck = millis();
    if(WiFi.status() != WL_CONNECTED){
      connState = WIFI_DISCONNECTED;
    } else if (connState == WIFI_DISCONNECTED){
      connState = WIFI_CONNECTING;
    } else if (connState == WIFI_CONNECTING){
      connState = BLYNK_CONNECTED_STATE;
    }
  }

  updateNetLED();
  updateFanSpeedLED();
	updateBlynkLEDs();
}
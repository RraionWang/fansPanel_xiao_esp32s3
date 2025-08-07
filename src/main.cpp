#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>

// WiFi配置
const char* ssid = "X.factory2.4G";
const char* password = "make0314";

String fans = "null"; // 初始化为空字符串
String currentTime = "null"; // 避免与内置函数time冲突
IPAddress myip;

// API配置
#define API_URL "http://8.138.25.18:5000/api/fans?user=admin&password=123456"

// WS2812B点阵屏配置
#define LED_PIN     D2       // 数据引脚

#define LED_WIDTH   32       // 宽度（像素）
#define LED_HEIGHT  8        // 高度（像素）
#define BRIGHTNESS  25       // 亮度（0-255）

// 创建NeoMatrix对象
Adafruit_NeoMatrix matrix = Adafruit_NeoMatrix(
  LED_WIDTH, LED_HEIGHT, LED_PIN,
  NEO_MATRIX_BOTTOM + NEO_MATRIX_RIGHT + NEO_MATRIX_COLUMNS + NEO_MATRIX_ZIGZAG,
  NEO_GRB + NEO_KHZ800
);

// 时间控制变量
unsigned long lastFetchTime = 0;
const unsigned long fetchInterval = 300000; // 5分钟

// 按钮配置

bool displayOnce = false; // 控制是否只显示一次

// 颜色定义
const uint16_t colors[] = {
  matrix.Color(255, 0, 0),    // 红
  matrix.Color(0, 255, 0),    // 绿
  matrix.Color(0, 0, 255),    // 蓝
  matrix.Color(255, 255, 0),  // 黄
  matrix.Color(0, 255, 255),  // 青
  matrix.Color(255, 0, 255)   // 紫
};

// 获取粉丝数据
String fetchFansData() {
  HTTPClient http;
  String payload = "";

  if (WiFi.status() == WL_CONNECTED) {
    http.begin(API_URL);
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      payload = http.getString();
      Serial.println("API Response: " + payload);
    } else {
      Serial.printf("HTTP Error: %d\n", httpCode);
    }
    http.end();
  } else {
    Serial.println("WiFi Disconnected");
  }
  return payload;
}

// 滚动显示文本
void scrollText(String text, uint16_t color) {
  matrix.setTextColor(color);
  int x = matrix.width(); // 从右侧开始滚动
  int textWidth = text.length() * 6; // 估算文本宽度（6像素/字符）

  while (x > -textWidth) {
    matrix.fillScreen(0); // 清屏
    matrix.setCursor(x, 0); // 设置文本位置（y=1居中）
    matrix.print(text);
    matrix.show();
    delay(50); // 滚动速度
    x--;
  }
}

// 更新并显示粉丝数
void updateAndDisplayUserCount() {
  Serial.print("Loading.. ");
  scrollText("Loading...", colors[3]);

  String response = fetchFansData();
  if (response != "") {
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, response);

    if (error) {
      Serial.print("JSON Error: ");
      Serial.println(error.c_str());
      scrollText("API Error", colors[0]);
      return;
    }

    // 确保JSON字段存在
    if (doc.containsKey("latest_count") && doc.containsKey("timestamp")) {
      fans = doc["latest_count"].as<String>();
      currentTime = doc["timestamp"].as<String>().substring(11, 16); // 提取时间（HH:MM）
    } else {
      Serial.println("Missing JSON fields");
      scrollText("Data Error", colors[0]);
      return;
    }
  } else {
    scrollText("No Data", colors[0]);
  }
}

// 单次滚动文本
void scrollTextOnce(String text, uint16_t color) {
  int x = matrix.width();
  int textWidth = text.length() * 6;

  while (x > -textWidth) {
    matrix.fillScreen(0);
    matrix.setCursor(x, 0);
    matrix.print(text);
    matrix.show();
    delay(50);
    x--;
  }
}

// 显示当前数据
void showCurrentData() {
  scrollText("Fans:" + fans, colors[1]);
  scrollText("LFT:" + currentTime, colors[5]);
  scrollText("IP:" + myip.toString(), colors[4]);
  scrollText("www.chaihuo.org",colors[3]);
}



void setup() {
  Serial.begin(115200);
  matrix.begin();
  matrix.setBrightness(BRIGHTNESS);
  matrix.setTextWrap(false); // 禁用自动换行
  matrix.setTextColor(colors[0]); // 初始颜色



  // 连接WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
    scrollTextOnce("Connecting...", colors[1]); // 使用单次滚动函数
  }
  Serial.println("Connected to WiFi");
  scrollTextOnce("Ready!", colors[1]);
  myip = WiFi.localIP();
      updateAndDisplayUserCount();
}

void loop() {
  unsigned long currentMillis = millis();

  // 定时获取数据
  if ((currentMillis - lastFetchTime >= fetchInterval) || (currentMillis < lastFetchTime)) {
    lastFetchTime = currentMillis;
    updateAndDisplayUserCount();
    displayOnce = true;
  }



  if (displayOnce) {
    showCurrentData();
    displayOnce = false;
  } else {
    // 每隔一段时间显示一次信息（可选）
    static unsigned long displayTimer = 0;
    if (millis() - displayTimer > 8000) {
      showCurrentData();
      displayTimer = millis();
    }
  }

  delay(10);
}
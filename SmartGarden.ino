/*!
 * SmartGarden —— 基于 FireBeetle ESP32-E 的智能环境监测与自动浇水系统
 *
 * 平台：MindPlus（Mind+）
 * 主控：DFRobot FireBeetle ESP32-E
 * 功能：DHT11 温湿度采集、MQTT 远程查询/注水、土壤湿度自动抽水、
 *       光敏电阻控制 WS2812 灯带、雨水检测、OLED 状态显示
 *
 * 说明：WiFi 与 DFRobot IoT 的密钥全部放在 config.h（不上传仓库），
 *       仓库内只有 config.example.h 模板，复制改名后填写即可。
 */
#include <U8g2lib.h>
#include <MPython.h>
#include <DFRobot_Iot.h>
#include <DFRobot_DHT.h>
#include <DFRobot_Servo.h>
#include <DFRobot_NeoPixel.h>

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

// ---------------- 动态变量 ----------------
volatile float mind_n_WenDu, mind_n_ShiDu, mind_n_YuDi, mind_n_shiwei, mind_n_GuangXianChuanGanQi,
               mind_n_DuoJiJiaoDu;

// ---------------- 非阻塞计时 ----------------
unsigned long pumpStartMs   = 0;
bool          pumping       = false;
const unsigned long PUMP_DURATION  = 10000;  // 单次抽水时长 10s
unsigned long oledLastMs    = 0;
const unsigned long OLED_INTERVAL  = 2000;   // 显示刷新间隔 2s

// ---------------- 引脚定义 ----------------
#define PIN_DHT       D2
#define PIN_RAIN      D3
#define PIN_PUMP      D8      // 水泵继电器
#define PIN_LIGHT     A2      // 光敏电阻
#define PIN_SOIL      A3      // 土壤湿度
#define PIN_SERVO_1   D7
#define PIN_SERVO_2   D4      // 原为 D2，与 DHT11 冲突，已改 D4

// ---------------- MQTT 主题 ----------------
const String topics[5] = {TOPIC_0, TOPIC_1, TOPIC_2, TOPIC_3, ""};

// ---------------- 对象 ----------------
DFRobot_Iot                            myIot;
DFRobot_DHT                            dht11_D2;
DFRobot_NeoPixel                       neoPixel_D12;
U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2_12832(U8G2_R0, U8X8_PIN_NONE);
Servo                                  servo_D7;
Servo                                  servo_D4;

// ---------------- 函数声明 ----------------
void whenTopic0Received0();
void whenTopic1Received0();
void DF_ChuShiHua__LianJieWangLuo();
void oled12832Begin(uint8_t addr, uint8_t dir);
void DF_ShuiWei();
void DF_XianShiQi();
void DF_LEDDeng();

// ================= 主程序 =================
void setup() {
	myIot.setMqttCallback(TOPIC_0, "测温湿度", whenTopic0Received0);
	myIot.setMqttCallback(TOPIC_1, "注水", whenTopic1Received0);
	mPython.begin();
	dht11_D2.begin(PIN_DHT, DHT11);
	servo_D7.attach(PIN_SERVO_1);
	servo_D4.attach(PIN_SERVO_2);
	DF_ChuShiHua__LianJieWangLuo();
}

void loop() {
	myIot.loop();      // 保证 MQTT 消息及时接收
	DF_LEDDeng();
	DF_XianShiQi();
	DF_ShuiWei();
}

// ================= 初始化与联网 =================
void DF_ChuShiHua__LianJieWangLuo() {
	myIot.wifiConnect(WIFI_SSID, WIFI_PASS);
	while (!myIot.wifiStatus()) {}

	myIot.init(IOT_SERVER, IOT_UID, IOT_CLIENT_ID, IOT_PWD, topics, IOT_PORT);
	myIot.connect();
	while (!myIot.connected()) {}
	myIot.publish(TOPIC_0, "连接成功，你可以尝试发送“测温湿度”");

	mind_n_WenDu = 0;
	mind_n_ShiDu = 0;
	mind_n_YuDi = 0;
	mind_n_shiwei = 0;
	mind_n_GuangXianChuanGanQi = 0;
	mind_n_DuoJiJiaoDu = 0;

	neoPixel_D12.begin(D12, 8);
	neoPixel_D12.setBrightness(0);
	oled12832Begin(0x3c, 0);
	servo_D7.angle(0);
	servo_D4.angle(90);
	analogWrite(5, 0);
	digitalWrite(PIN_PUMP, LOW);

	buzz.redirect(D9);
	buzz.freq(165, BEAT_1);
	delay(500);
	buzz.redirect(D9);
	buzz.freq(165, BEAT_1);
	myIot.publish(TOPIC_1, "连接成功，你可以尝试发送“注水”");
}

// ================= 土壤湿度 / 自动抽水（非阻塞）=================
void DF_ShuiWei() {
	mind_n_shiwei = analogRead(PIN_SOIL);
	if (!pumping) {
		if (mind_n_shiwei < 100) {
			pumping    = true;
			pumpStartMs = millis();
			digitalWrite(PIN_PUMP, HIGH);   // 打开水泵
			buzz.redirect(D9);
			buzz.freq(392, BEAT_1);
			u8g2_12832.clearBuffer();
			u8g2_12832.setCursor(10, 20);
			u8g2_12832.print("Pumping water");
			u8g2_12832.sendBuffer();
		}
	} else {
		if (millis() - pumpStartMs >= PUMP_DURATION) {
			pumping = false;
			digitalWrite(PIN_PUMP, LOW);    // 关闭水泵
			buzz.redirect(D9);
			buzz.freq(392, BEAT_1);
			u8g2_12832.clearBuffer();
			u8g2_12832.sendBuffer();
		}
	}
}

// ================= 温湿度 / 雨水显示与上报 =================
void DF_XianShiQi() {
	if (millis() - oledLastMs < OLED_INTERVAL) return;
	oledLastMs = millis();

	mind_n_YuDi  = digitalRead(PIN_RAIN);
	mind_n_WenDu = dht11_D2.getTemperature();
	mind_n_ShiDu = dht11_D2.getHumidity();

	myIot.publish(TOPIC_2, String(mind_n_WenDu));
	myIot.publish(TOPIC_3, String(mind_n_ShiDu));

	// 第一屏：温湿度
	u8g2_12832.clearBuffer();
	u8g2_12832.setCursor(0, 12);
	u8g2_12832.print("T: ");
	u8g2_12832.print(mind_n_WenDu);
	u8g2_12832.print(" C");
	u8g2_12832.setCursor(0, 28);
	u8g2_12832.print("H: ");
	u8g2_12832.print(mind_n_ShiDu);
	u8g2_12832.print(" %rh");
	u8g2_12832.sendBuffer();

	// 第二屏：雨水状态（0 = 有雨，1 = 无雨）
	u8g2_12832.clearBuffer();
	u8g2_12832.setCursor(4, 14);
	u8g2_12832.print("Rain: ");
	u8g2_12832.print(mind_n_YuDi == 0 ? "YES" : "NO");
	u8g2_12832.setCursor(4, 28);
	u8g2_12832.print("0 rain / 1 no");
	u8g2_12832.sendBuffer();
}

// ================= 光敏控灯 =================
void DF_LEDDeng() {
	mind_n_GuangXianChuanGanQi = analogRead(PIN_LIGHT);
	neoPixel_D12.setRangeColor(0, 7, 0xFFFFFF);

	if (mind_n_GuangXianChuanGanQi < 1000) {
		// 越暗越亮：0~1000 映射到 255~0
		uint8_t br = constrain(map(mind_n_GuangXianChuanGanQi, 0, 1000, 255, 0), 0, 255);
		neoPixel_D12.setBrightness(br);
	} else {
		neoPixel_D12.setBrightness(0);
	}
}

// ================= MQTT 回调 =================
void whenTopic0Received0() {
	mind_n_WenDu = dht11_D2.getTemperature();
	mind_n_ShiDu = dht11_D2.getHumidity();
	myIot.publish(TOPIC_0, "目前湿度为：" + String(mind_n_ShiDu));
	myIot.publish(TOPIC_0, "目前温度为：" + String(mind_n_WenDu));
}

void whenTopic1Received0() {
	buzz.redirect(D9);
	buzz.freq(220, BEAT_1);
	digitalWrite(PIN_PUMP, HIGH);
	delay(5000);
	digitalWrite(PIN_PUMP, LOW);
	buzz.redirect(D9);
	buzz.freq(220, BEAT_1);
	myIot.publish(TOPIC_1, "完毕");
}

// ================= OLED 初始化 =================
void oled12832Begin(uint8_t addr, uint8_t dir)
{
	u8g2_12832.setI2CAddress(addr << 1);
	u8g2_12832.begin();
	u8g2_12832.enableUTF8Print();
	u8g2_12832.setFont(u8g2_font_unifont_t_chinese2);
	u8g2_12832.setFontDirection(dir);
}
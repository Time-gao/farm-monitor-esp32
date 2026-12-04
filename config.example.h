/*
 * config.example.h —— 配置模板
 *
 * 使用方法：
 *   1. 复制本文件为 config.h（同一目录下）
 *   2. 把下面的示例值换成你自己的真实信息
 *   3. config.h 已被 .gitignore 忽略，不会上传到 GitHub
 *
 * 注意：仓库里只保留本模板文件，真实凭证千万不要提交。
 */
#ifndef CONFIG_H
#define CONFIG_H

// ---------- WiFi ----------
#define WIFI_SSID       "your_wifi_name"
#define WIFI_PASS       "your_wifi_password"

// ---------- DFRobot IoT (mqtt.dfrobot.com.cn) ----------
#define IOT_SERVER      "iot.dfrobot.com.cn"
#define IOT_PORT        1883
#define IOT_UID         "your_iot_uid"        // 形如 DwpzVxRHR
#define IOT_PWD         "your_iot_password"   // 形如 DwpkVbRHRz
#define IOT_CLIENT_ID   "your_client_id"      // 形如 7616407740836042

// ---------- MQTT 主题（4 个，第 5 个留空） ----------
#define TOPIC_0         "your_topic_0"        // 下发：测温湿度
#define TOPIC_1         "your_topic_1"        // 下发：注水
#define TOPIC_2         "your_topic_2"        // 上报：温度
#define TOPIC_3         "your_topic_3"        // 上报：湿度

#endif
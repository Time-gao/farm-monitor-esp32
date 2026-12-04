# SmartGarden · 基于 FireBeetle ESP32-E 的智能环境监测与自动浇水系统

一个面向课程实践的物联网小系统：采集温湿度与土壤湿度，通过 MQTT 接受远程指令，
土壤过干时自动抽水，光线变暗时自动点亮灯带，并在 OLED 上循环显示状态。

## 功能清单

| 模块 | 硬件 | 说明 |
| --- | --- | --- |
| 温湿度采集 | DHT11 | 每 2 秒读取一次，通过 MQTT 上报温度、湿度 |
| 土壤湿度 / 自动浇水 | 电容式土壤湿度传感器 + 继电器水泵 | 湿度低于阈值自动抽水 10 秒，之后重新判断 |
| 远程控制 | DFRobot IoT（MQTT） | 云端发送「测温湿度」「注水」即可远程触发 |
| 光照感应灯 | 光敏电阻 + WS2812 8 灯珠 | 环境越暗灯越亮，亮度上限 255 |
| 雨水检测 | 雨滴传感器 | 0 表示有雨，1 表示无雨 |
| 状态显示 | SSD1306 128×32 OLED | 分页显示温湿度 / 雨水状态 / 抽水提示 |
| 提示音 | 蜂鸣器 | 联网成功、抽水开始结束、收到指令时鸣响 |

## 系统结构

```mermaid
flowchart LR
    subgraph 感知
        DHT[DHT11 温湿度]
        SOIL[土壤湿度 A3]
        LIGHT[光敏电阻 A2]
        RAIN[雨滴传感器 D3]
    end
    subgraph 主控
        ESP[FireBeetle ESP32-E]
    end
    subgraph 执行
        PUMP[水泵继电器 D8]
        LED[WS2812 灯带 D12]
        SERVO[舵机 D7 / D4]
        OLED[OLED 128x32]
        BUZZ[蜂鸣器 D9]
    end
    CLOUD[DFRobot IoT 云平台]

    DHT --> ESP
    SOIL --> ESP
    LIGHT --> ESP
    RAIN --> ESP
    ESP --> PUMP
    ESP --> LED
    ESP --> SERVO
    ESP --> OLED
    ESP --> BUZZ
    ESP <--> CLOUD
```

## 接线说明

| 引脚 | 连接设备 | 备注 |
| --- | --- | --- |
| D2 | DHT11 数据脚 | 需要 4.7k~10k 上拉电阻 |
| D3 | 雨滴传感器数字输出 | 数字量，0/1 |
| D4 | 舵机 2 信号 | **原设计为 D2，与 DHT11 冲突，已改 D4** |
| D7 | 舵机 1 信号 | |
| D8 | 水泵继电器控制脚 | 高电平吸合 |
| D9 | 蜂鸣器 | MindPlus 内置 buzz 对象 |
| D12 | WS2812 灯带 DIN | 8 颗灯珠 |
| A2 | 光敏电阻分压输出 | 模拟量 0~4095 |
| A3 | 土壤湿度模拟输出 | 模拟量 0~4095 |
| I2C | OLED SSD1306（0x3C） | SDA/SCL 默认引脚 |

> 供电提醒：水泵与舵机建议独立 5V 供电并与主控共地，避免大电流拉低电压导致 ESP32 重启。

## 编译与烧录

1. 安装 [Mind+](https://mindplus.cc/)，切换到 **上传模式**，主控选择 **FireBeetle ESP32-E**。
2. 在扩展库中加载：`U8g2`、`MPython`、`DFRobot_Iot`、`DFRobot_DHT`、`DFRobot_Servo`、`DFRobot_NeoPixel`。
3. 把 `config.example.h` 复制为 `config.h`，填入你自己的 WiFi 与 DFRobot IoT 信息（见下节）。
4. 打开 `SmartGarden.ino`，编译上传。

> ⚠️ 本项目依赖 MindPlus 的 `MPython.h`（提供 `buzz`、`mPython` 等对象）以及 DFRobot 系列库，
> **直接在原生 Arduino IDE 中打开会提示找不到 `MPython.h` 等头文件**。若要在纯 Arduino 环境编译，
> 需自行替换这些调用（例如用 `tone()` 替代 `buzz.freq()`）。

## 配置说明（重要）

仓库中**不包含任何真实凭证**，只提供模板 `config.example.h`：

```bash
cp config.example.h config.h   # Windows 下直接复制粘贴改名即可
```

然后在 `config.h` 中填写：

| 宏 | 含义 | 在哪里获取 |
| --- | --- | --- |
| `WIFI_SSID` / `WIFI_PASS` | WiFi 名称与密码 | 你的路由器 |
| `IOT_UID` / `IOT_PWD` | DFRobot IoT 账号与密钥 | [iot.dfrobot.com.cn](https://iot.dfrobot.com.cn) 的「工作间」 |
| `IOT_CLIENT_ID` | MQTT Client ID | 同上，一串数字 |
| `TOPIC_0` ~ `TOPIC_3` | 4 个 MQTT 主题 | 同上，在设备主题列表里复制 |

`config.h` 已被 `.gitignore` 忽略，**不会**被提交到仓库。若你是 fork 后自行修改，请务必确认 `git status` 中没有出现 `config.h`。

## MQTT 使用方式

在 DFRobot IoT 平台的设备调试页，向 `TOPIC_0` 发送文本：

- 发送 `测温湿度` → 设备返回当前温度与湿度
- 发送 `注水` → 水泵工作 5 秒，完成后回传「完毕」

设备主动上报：`TOPIC_2` 温度、`TOPIC_3` 湿度，每 2 秒一次。

## 代码结构

| 函数 | 作用 |
| --- | --- |
| `setup()` | 注册 MQTT 回调、初始化外设、联网 |
| `loop()` | 每轮依次执行灯带、显示、水位判断 |
| `DF_ChuShiHua__LianJieWangLuo()` | WiFi + MQTT 连接与开机自检 |
| `DF_ShuiWei()` | 土壤湿度判断与自动抽水（`millis()` 非阻塞） |
| `DF_XianShiQi()` | 温湿度/雨水采集、上报、OLED 显示 |
| `DF_LEDDeng()` | 光敏值映射为灯带亮度 |
| `whenTopic0Received0()` | 云端「测温湿度」回调 |
| `whenTopic1Received0()` | 云端「注水」回调 |

## 设计改进记录

相比最初的 MindPlus 积木导出代码，本版本做了以下修正：

1. **修复引脚冲突**：舵机 2 从 `D2` 改为 `D4`，避免与 DHT11 争用同一引脚。
2. **去掉阻塞式延时**：抽水与显示改用 `millis()` 计时，不再长时间卡住 `loop()`，
   MQTT 指令能及时响应。
3. **补充 `myIot.loop()`**：原代码 `loop()` 中缺少该调用，云端消息可能无法及时处理。
4. **修正 OLED 绘制方式**：由 `firstPage()/nextPage()` 改为 `clearBuffer()/sendBuffer()`，避免花屏与闪烁。
5. **修正灯带亮度映射**：光敏值 0~4095 先 `map()` 到 0~255 再 `constrain()`，原写法直接除 4 会溢出。
6. **凭证与代码分离**：WiFi、IoT 密钥移入 `config.h` 并由 `.gitignore` 忽略。

## 已知限制

- DHT11 精度为 ±2℃ / ±5%RH，且两次读取间隔需大于 1 秒，高频读取会返回 `NaN`。
- 自动抽水采用「低于阈值就抽 10 秒」的简单控制，土壤长期偏干时会周期性反复抽水，
  实际部署建议加入最小间隔或改用滞回阈值。
- 舵机角度仅做了初始化归位，未实现闭环控制。

## 许可

本项目为课程学习作品，仅用于教学与演示，不作商业用途。

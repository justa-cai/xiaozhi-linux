# 小智语音助手 - ESP32 需求文档 V1.0

## 项目概述

**项目名称**: 小智 (XiaoZhi) AI Chatbot - ESP32 版本
**当前版本**: 2.2.3
**许可证**: MIT
**目标平台**: ESP32 系列芯片
**主要用途**: 基于 LLM 的智能语音助手，支持多模态交互和设备控制

---

## 核心功能需求

### 1. 语音交互系统

#### 功能描述
实现完整的语音交互能力，支持唤醒词检测、语音识别、语音合成和自然对话。

#### 功能规格

**语音输入处理**:
- 采样率: 16kHz 或 24kHz（可配置）
- 声道: 单声道 + 参考声道（用于 AEC）
- 编码: Opus (60ms 帧长，VBR，DTX 启用)
- AEC (回声消除): 设备端或服务端
- NS (噪声抑制): ESP-SR 集成
- VAD (语音活动检测): 自动语音分段
- AGC (自动增益控制): 可配置

**唤醒词检测**:
- AFE 唤醒词: ESP32-S3/S3/P4 专用，神经网络模型
- 自定义唤醒词: 用户可配置
- ESP 唤醒词: 其他芯片的备选方案
- 支持说话人识别（3D Speaker 集成）
- 唤醒词音频捕获功能

**语音输出**:
- Opus 解码播放
- 音效反馈（OGG 格式）
- 音量控制（0-100 级）
- 静音控制

#### 交互模式

| 模式 | 说明 | 停止方式 |
|------|------|----------|
| 手动模式 | 用户手动停止录音 | 用户操作/超时 |
| 自动模式 | 服务器自动检测语音结束 | VAD 检测 |
| 实时模式 | 全双工通信，持续监听 | 手动停止 |

---

### 2. 图形显示系统 (GUI)

#### 功能描述
基于 LVGL 的图形用户界面，提供丰富的视觉反馈和交互体验。

#### 功能规格

**LVGL 集成 (v9.2.2)**:
- 自定义主题系统（亮色/暗色模式）
- 压缩字体支持
- 表情符号集合（Noto、Twemoji、自定义）
- JPEG/GIF 图像支持
- 状态栏（电池、网络、静音指示器）
- 聊天消息显示（用户/助手角色）
- 通知系统（自动消失）

**显示类型**:
- **LcdDisplay**: SPI LCD (ILI9341, ST7789, ST7701, GC9A01 等)
- **OledDisplay**: I2C OLED (SSD1306)
- **EmoteDisplay**: 专用表情/动画显示
- **NoDisplay**: 无显示设备版本

**常用分辨率**:
```
小尺寸: 64x48, 128x128
中尺寸: 240x240, 320x240
大尺寸: 480x480, 800x600
```

**电源管理**:
- APB 频率锁确保流畅更新
- 低功耗模式支持
- PWM 背光控制
- 自动亮度调节

**UI 组件**:
```
┌────────────────────────────────────┐
│ 状态栏 (电池/网络/静音)              │
├────────────────────────────────────┤
│                                    │
│         聊天消息区域                │
│    ┌──────────────────────┐        │
│    │ AI: 你好！我是小智    │        │
│    └──────────────────────┘        │
│    ┌──────────────────────┐        │
│    │ 我: 今天天气怎么样？  │        │
│    └──────────────────────┘        │
│                                    │
├────────────────────────────────────┤
│ 提示信息/系统通知                   │
└────────────────────────────────────┘
```

---

### 2.1 GUI 系统详细设计

#### LVGL 显示架构

**显示类继承结构**:
```
Display (基类)
├── LvglDisplay (LVGL 基类)
│   ├── LcdDisplay (彩色 LCD)
│   │   ├── SpiLcdDisplay (SPI 接口)
│   │   ├── RgbLcdDisplay (RGB 接口)
│   │   └── MipiLcdDisplay (MIPI 接口)
│   └── OledDisplay (单色 OLED)
└── EmoteDisplay (表情动画引擎)
```

#### LVGL 核心特性

**内存管理**:
- 双缓冲支持 (RGB LCD 防撕裂)
- DMA 缓冲配置
- PSRAM 图像缓存 (最大 2MB)
- 硬件旋转支持 (swap_xy, mirror_x, mirror_y)

**线程安全**:
```c
class DisplayLockGuard {
    DisplayLockGuard(Display *display) {
        display_->Lock(30000);  // 30秒超时
    }
    ~DisplayLockGuard() {
        display_->Unlock();
    }
};
```

#### UI 布局详解

**1. LcdDisplay - 微信风格消息布局** (`CONFIG_USE_WECHAT_MESSAGE_STYLE`):

```
┌─────────────────────────────────────────┐
│ top_bar_ (状态栏)                          │
│ [WiFi图标]      [静音] [电池图标]         │
├─────────────────────────────────────────┤
│ status_bar_ (透明状态文本覆盖层)           │
│ "正在连接..."                             │
├─────────────────────────────────────────┤
│ content_ (滚动聊天区域)                   │
│ ┌───────────────────────────────────┐   │
│ │ 助手消息 (左对齐，灰色气泡)       │   │
│ │ ┌─────────────────────────────┐   │   │
│ │ │ 你好！我是小智               │   │   │
│ │ └─────────────────────────────┘   │   │
│ └───────────────────────────────────┘   │
│ ┌───────────────────────────────────┐   │
│ │ 用户消息 (右对齐，绿色气泡)       │   │
│ │      ┌─────────────────────────┐   │   │
│ │      │ 今天天气怎么样？      │   │   │
│ │      └─────────────────────────┘   │   │
│ └───────────────────────────────────┘   │
└─────────────────────────────────────────┘
│ emoji_box_ / emoji_image_ (中央表情)     │
├─────────────────────────────────────────┤
│ bottom_bar_ (底部字幕)                    │
│ "今天天气怎么样？"                        │
└─────────────────────────────────────────┘
```

---

**2. OledDisplay - 单色 OLED 简化界面**

**128x64 OLED 布局**:
```
┌──────────────────────────────────────┐
│ [WiFi]            [静音] [电池]        │ ← 16px 状态栏
├──────────────────────────────────────┤
│   [滚动状态文本 - 左对齐]             │ ← 48px 内容区
│   "正在连接服务器..."                 │
│                                       │
│                                       │
│ [表情] 32x32      [状态/消息 80px]       │
│   🎤                "你好！"            │
└──────────────────────────────────────┘
```

**128x32 OLED 布局**:
```
┌─────────┬──────────────────────────────┐
│ [表情]  │ [状态] [图标]                │ ← 16px 上半区
│ 32x32   │ "连接中" [🔊][🔋]             │
├─────────┼──────────────────────────────┤
│         │ [滚动聊天消息 - 16px]        │
│         │ "今天天气怎么样？"           │
└─────────┴──────────────────────────────┘
```

**64x48 OLED 布局**:
```
┌──────────────────────────┐
│ [WiFi]         [Bat]     │ ← 12px 状态栏
├──────────────────────────┤
│ [表情]    [状态文本]      │ ← 24px 内容区
│  24x24    "连接中..."      │
├──────────────────────────┤
│ [滚动消息 36px]          │
│ "你好！"                 │
└──────────────────────────┘
```

---

**3. EmoteDisplay - 专用表情动画显示**

**界面特点**:
- 专注表情展示，无聊天界面
- 支持静态图像和 GIF 动画
- 通常用于小型专用设备

**布局结构**:
```
┌─────────────────────────────────────┐
│                                         │
│          [中央表情区域]              │
│          32x32 或 64x64            │
│                                         │
│          [可选状态指示]              │
│          小图标或状态点              │
│                                         │
└─────────────────────────────────────┘
```

**表情模式**:
- **静态表情**: 显示固定的表情图像
- **GIF 动画**: 循环播放表情动画
- **Font Awesome 备选**: 表情图像不可用时使用字符图标

---

**4. NoDisplay - 无显示设备版本**

**特点**:
- 完全无 GUI 界面
- 仅通过语音和音效交互
- LED 指示灯反馈状态（如硬件支持）

**状态指示** (通过 LED):
```
LED 快闪  → 启动中/连接中
LED 慢闪  → 空闲/等待唤醒
LED 常亮  → 录音/播放中
LED 关闭  → 错误/异常
```

**音效反馈**:
- 唤醒成功音效
- 连接成功/失败音效
- 按键确认音效
- 系统通知音效   │
│ └───────────────────────────────────┘   │
│ ┌───────────────────────────────────┐   │
│ │ 系统消息 (居中，透明背景)       │   │
│ │     正在连接服务器...            │   │
│ └───────────────────────────────────┘   │
└─────────────────────────────────────────┘
│ emoji_box_ / emoji_image_ (中央表情)     │
├─────────────────────────────────────────┤
│ bottom_bar_ (底部字幕)                    │
│ "今天天气怎么样？"                        │
└─────────────────────────────────────────┘
```

**消息气泡样式**:
```c
// 助手消息
background: 0x222222 (70% 透明度)
text_color: 根据主题
alignment: LV_ALIGN_LEFT
max_width: 屏幕 85%

// 用户消息
background: 0x00FF00 (70% 透明度)
text_color: 根据主题
alignment: LV_ALIGN_RIGHT
max_width: 屏幕 85%

// 系统消息
background: 透明
text_color: 根据主题
alignment: LV_ALIGN_CENTER
```

#### 主题系统实现

**LvglTheme 类结构**:
```cpp
class LvglTheme {
    // 颜色定义
    lv_color_t background_color_;
    lv_color_t text_color_;
    lv_color_t chat_background_color_;
    lv_color_t user_bubble_color_;       // 绿色 #00FF00
    lv_color_t assistant_bubble_color_;    // 灰色 #DDDDDD
    lv_color_t system_bubble_color_;       // 白色/透明
    lv_color_t low_battery_color_;         // 红色 #FF0000

    // 资源引用
    std::shared_ptr<LvglImage> background_image_;
    std::shared_ptr<EmojiCollection> emoji_collection_;
    std::shared_ptr<LvglFont> text_font_;
    std::shared_ptr<LvglFont> icon_font_;
};
```

**主题管理器**:
- 单例模式: `LvglThemeManager::GetInstance()`
- 启动时注册亮色/暗色主题
- 运行时动态切换
- NVS 持久化存储

#### 表情系统

**表情显示方式**:

1. **Font Awesome 图标** (备选方案):
```cpp
#define NEUTRAL       "\xEE\x80\xA4"  // 🎤
#define MICROCHIP_AI  "\xEE\x81\xB3"  // 🎓
#define BATTERY_FULL   "\xEE\x80\x94"  // 🔋
```

2. **编译图像** (32x32, 64x64):
- 21 种预定义表情
- 存储: `lv_image_dsc_t` 结构
- 支持动态切换

3. **GIF 动画**:
- 基于帧的动画
- 回调驱动帧更新
- 自动清理

**表情列表**:
```
neutral, happy, laughing, funny, sad, angry, crying,
loving, embarrassed, surprised, shocked, thinking, winking,
cool, relaxed, delicious, kissy, confident, sleepy, silly, confused
```

#### 状态栏实现

**状态栏组件**:
```
┌─────────────────────────────────────┐
│ [WiFi图标] [时钟] [静音] [电池图标]    │
└─────────────────────────────────────┘
```

**更新机制**:
- 时钟: 每 1 秒更新
- 网络图标: 每 10 秒更新
- 静音图标: 事件驱动
- 电池图标: 事件驱动 + 定期检查

**电池图标级别**:
- 0-19%: 空电池 (显示红色低电量警告)
- 20-39%: 1/4
- 40-59%: 1/2
- 60-79%: 3/4
- 80-100%: 满电
- 充电中: 闪电图标叠加

#### 通知系统

**通知类型**:

1. **状态通知** (`ShowNotification`):
```cpp
ShowNotification("正在连接服务器...", 3000);
// 显示 3 秒后自动消失
```

2. **低电量弹窗** (`low_battery_popup_`):
```cpp
if (battery_percent < 20) {
    low_battery_popup_->setVisible(true);
}
```

3. **Toast 消息**:
- 自动消失
- 非阻塞
- 可配置持续时间

#### 事件处理

**UI 事件源**:
```c
// 定时器事件
esp_timer_handle_t clock_timer_;        // 时钟更新 (1秒)
esp_timer_handle_t notification_timer_; // 通知消失

// 应用事件
MAIN_EVENT_SCHEDULE          // 调度 UI 更新
MAIN_EVENT_STATE_CHANGED      // 状态变化
MAIN_EVENT_TOGGLE_CHAT        // 切换聊天视图
```

**线程安全机制**:
- 所有 UI 操作通过 `lvgl_port_lock()` 保护
- Display 操作通过 `Application::Schedule()` 调度
- 在专用 LVGL 任务上运行 (优先级 1, 核心 1)

---

### 2.2 业务逻辑详细设计

#### 主事件循环

**Application 类** (`application.cc` - 1,119 行):

**初始化流程**:
```
1. SetDeviceState(kDeviceStateStarting)
2. Display SetupUI
3. AudioService Initialize + Start
4. 注册音频回调:
   - on_send_queue_available
   - on_wake_word_detected
   - on_vad_change
5. 添加状态变化监听器
6. 启动时钟定时器 (1秒)
7. 添加 MCP 工具
8. 设置网络事件回调
9. 启动网络 (异步)
10. 更新状态栏
```

**主事件循环** (`Run()` 方法):
```
while (true) {
    // 等待任意事件
    events = xEventGroupWaitBits(event_group_, ALL_EVENTS,
                                   pdFALSE, pdTRUE, portMAX_DELAY);

    // 处理各类事件
    if (events & MAIN_EVENT_SCHEDULE) {
        ProcessScheduledCallbacks();
    }
    if (events & MAIN_EVENT_SEND_AUDIO) {
        SendAudioPackets();
    }
    if (events & MAIN_EVENT_WAKE_WORD_DETECTED) {
        HandleWakeWord();
    }
    if (events & MAIN_EVENT_CLOCK_TICK) {
        UpdateStatusBar();
    }
    if (events & MAIN_EVENT_NETWORK_CONNECTED) {
        StartActivation();
    }
    // ... 更多事件处理
}
```

#### 状态机实现

**状态定义** (`device_state.h`):
```cpp
enum DeviceState {
    kDeviceStateUnknown = 0,         // 未知
    kDeviceStateStarting = 1,        // 启动中
    kDeviceStateWifiConfiguring = 2, // WiFi配置
    kDeviceStateIdle = 3,            // 空闲
    kDeviceStateConnecting = 4,      // 连接中
    kDeviceStateListening = 5,       // 录音中
    kDeviceStateSpeaking = 6,        // 播放中
    kDeviceStateUpgrading = 7,       // 升级中
    kDeviceStateActivating = 8,      // 激活中
    kDeviceStateAudioTesting = 9,    // 音频测试
    kDeviceStateFatalError = 10      // 致命错误
};
```

**有效状态转换**:
```cpp
Unknown → Starting
Starting → WifiConfiguring | Activating
WifiConfiguring → Activating | AudioTesting
AudioTesting → WifiConfiguring
Activating → Upgrading | Idle | WifiConfiguring
Upgrading → Idle | Activating
Idle → Connecting | Listening | Speaking | Activating | Upgrading | WifiConfiguring
Connecting → Idle | Listening
Listening → Speaking | Idle
Speaking → Listening | Idle
FatalError → (无转换)
```

#### 状态处理逻辑

**Idle 状态**:
```cpp
case kDeviceStateIdle:
    display->SetStatus("STANDBY");
    display->ClearChatMessages();
    display->SetEmotion("neutral");
    audio_service.EnableVoiceProcessing(false);
    audio_service.EnableWakeWordDetection(true);
    break;
```

**Listening 状态**:
```cpp
case kDeviceStateListening:
    display->SetStatus("LISTENING");
    display->SetEmotion("neutral");
    audio_service.EnableVoiceProcessing(true);
    audio_service.EnableWakeWordDetection(false); // 除非 CONFIG_WAKE_WORD_DETECTION_IN_LISTENING

    // 播放提示音 (如果标志设置)
    if (play_popup_sound) {
        PlayPopupSound();
    }
    break;
```

**Speaking 状态**:
```cpp
case kDeviceStateSpeaking:
    display->SetStatus("SPEAKING");
    audio_service.EnableVoiceProcessing(false);
    audio_service.EnableWakeWordDetection(true);  // 仅 AFE 唤醒词
    audio_service.ResetDecoder();
    break;
```

#### 音频服务架构

**三任务架构**:

```
┌─────────────────────────────────────────────────────────┐
│                    AudioService                          │
├─────────────────────────────────────────────────────────┤
│                                                          │
│  AudioInputTask (优先级 8, 核心 0)                       │
│  ├─ 读取 10ms 音频块                                    │
│  ├─ 唤醒词检测                                         │
│  ├─ 音频处理 (AEC/NS/VAD)                              │
│  └─ 输出处理队列                                       │
│                                                          │
│  AudioOutputTask (优先级 4, 任意核心)                     │
│  └─ 从播放队列输出 PCM 到编解码器                       │
│                                                          │
│  OpusCodecTask (优先级 2, 任意核心)                       │
│  ├─ 编码: PCM → Opus (发送队列)                          │
│  ├─ 解码: Opus → PCM (播放队列)                          │
│  └─ 采样率转换                                         │
│                                                          │
└─────────────────────────────────────────────────────────┘
```

**队列管理**:
```cpp
// 队列容量和用途
audio_encode_queue_    // PCM 等待编码 (无限制)
audio_send_queue_      // Opus 包待发送 (最大 40 包)
audio_decode_queue_    // Opus 包待解码 (最大 40 包)
audio_playback_queue_  // PCM 等待播放 (最大 2 个任务)
```

#### 消息处理流程

**接收消息处理** (`InitializeProtocol`):
```
WebSocket 接收 JSON
      │
      ▼
解析 "type" 字段
      │
      ├──► "tts" ─────────────────────────────────┐
      │     ├─ "state": "start" → 进入 Speaking 状态  │
      │     ├─ "state": "stop" → 回到 Listening/Idle │
      │     └─ "state": "sentence_start" → 显示助手消息
      │                                              │
      ├──► "stt" ─────────────────────────────────┐
      │     └─ "text": "..." → 显示用户消息        │
      │                                          │
      ├──► "llm" ─────────────────────────────────┐
      │     └─ "emotion": "..." → 设置表情        │
      │                                          │
      ├──► "mcp" ─────────────────────────────────┐
      │     └─ "payload": {...} → MCP 工具调用    │
      │                                          │
      ├──► "system" ─────────────────────────────┐
      │     └─ "command": "reboot" → 重启设备    │
      │                                          │
      └──► "alert" ──────────────────────────────┐
            └─ status, message, emotion → 弹窗   │
```

**消息调度机制**:
```cpp
// 线程安全的 UI 更新
Application::Schedule([display, role, message]() {
    display->SetChatMessage(role, message.c_str());
});
```

#### 配置管理系统

**NVS 命名空间**:
```cpp
// NVS 命名空间用途
"mqtt"      → MQTT 服务器配置
"websocket"  → WebSocket 配置
"ota"        → OTA 升级配置
"assets"     → 资源配置
"wifi"       → WiFi 配置
"audio"      → 音频配置
"display"    → 显示配置
```

**Settings 类**:
```cpp
class Settings {
    nvs_handle_t nvs_handle_;
    std::string ns_;      // 命名空间
    bool read_write_;
    bool dirty_;         // 脏标记

    // 类型安全方法
    std::string GetString(const char* key, const char* default_value);
    int GetInt(const char* key, int default_value);
    bool GetBool(const char* key, bool default_value);

    void SetString(const char* key, const char* value);
    void SetInt(const char* key, int value);
    void SetBool(const char* key, bool value);
};
```

#### 资源管理系统

**资源分区结构**:
```c
struct mmap_assets_table {
    char asset_name[32];     // "index.json", "fonts.bin"
    uint32_t asset_size;     // 文件大小
    uint32_t asset_offset;   // 分区内偏移
    uint16_t asset_width;    // 图像宽度 (可选)
    uint16_t asset_height;   // 图像高度 (可选)
};
```

**资源加载策略**:

1. **LvglStrategy** (LVGL 显示):
   - 内存映射分区访问
   - 校验和验证
   - 从 `index.json` 动态加载主题

2. **EmoteStrategy** (表情显示):
   - `emote_mount_assets()` 挂载
   - 加载到表情库
   - 支持表情动画

**index.json 结构**:
```json
{
  "version": 1,
  "srmodels": "srmodels.bin",
  "text_font": "fonts.bin",
  "emoji_collection": [
    {"name": "custom_emoji", "file": "emoji.bin"}
  ],
  "skin": {
    "light": {
      "text_color": "#000000",
      "background_color": "#FFFFFF",
      "background_image": "bg.bin"
    },
    "dark": {
      "text_color": "#FFFFFF",
      "background_color": "#000000"
    }
  },
  "hide_subtitle": false
}
```

#### MCP 工具系统

**内置工具**:

**通用工具** (所有用户可用):
```cpp
"self.get_device_status"      → 设备信息查询
"self.audio_speaker.set_volume" → 音量控制
"self.screen.set_brightness"   → 亮度控制
"self.screen.set_theme"        → 主题切换
"self.camera.take_photo"       → 拍照分析
```

**用户工具** (标注 "user" 仅用户可见):
```cpp
"self.get_system_info"         → 系统信息
"self.reboot"                  → 重启设备
"self.upgrade_firmware"        → OTA 升级
"self.screen.get_info"          → 屏幕信息
"self.screen.snapshot"         → 截图上传
"self.screen.preview_image"    → 显示图片
"self.assets.set_download_url" → 资源下载 URL
```

**工具执行流程**:
```
tools/call 请求
      │
      ▼
1. 解析工具名称和参数
2. 验证参数类型和范围
3. 调度回调到主任务执行
4. 返回 JSON 格式结果
```

#### 同步与线程模型

**任务优先级分配**:
```
Main Task:       10 (最高) - 主事件循环
Audio Input:     8  (核心 0) - 音频输入
Audio Output:    4  (任意核心) - 音频输出
LVGL Task:       1  (核心 1) - UI 渲染
Opus Codec:      2  (任意核心) - 编解码
Activation:      2  (任意核心) - 设备激活
```

**核心分配**:
```
核心 0: Audio Input (最低延迟)
核心 1: LVGL (如可用)
其他: 任意核心任务
```

**事件组同步**:
```c
// 主应用事件组
#define MAIN_EVENT_SCHEDULE             (1 << 0)
#define MAIN_EVENT_SEND_AUDIO           (1 << 1)
#define MAIN_EVENT_WAKE_WORD_DETECTED   (1 << 2)
#define MAIN_EVENT_VAD_CHANGE           (1 << 3)
#define MAIN_EVENT_CLOCK_TICK           (1 << 6)
#define MAIN_EVENT_NETWORK_CONNECTED    (1 << 7)
#define MAIN_EVENT_STATE_CHANGED        (1 << 12)

// 音频服务事件组
#define AS_EVENT_AUDIO_TESTING_RUNNING      (1 << 0)
#define AS_EVENT_WAKE_WORD_RUNNING          (1 << 1)
#define AS_EVENT_AUDIO_PROCESSOR_RUNNING    (1 << 2)
#define AS_EVENT_PLAYBACK_NOT_EMPTY         (1 << 3)
```

---

### 3. 网络通信协议

#### 功能描述
支持多种网络协议，与云服务进行稳定通信。

#### WebSocket 协议

**特性**:
- 二进制协议版本: 1 (原始 Opus), 2 (带时间戳), 3 (紧凑)
- 自动重连（指数退避）
- 心跳保活机制
- 请求头认证

**请求头**:
```
Authorization: Bearer {token}
Protocol-Version: 3
Device-Id: {mac_address}
Client-Id: {uuid}
```

**消息类型**:

| 方向 | 类型 | 用途 |
|------|------|------|
| C→S | hello | 握手 |
| C→S | listen | 录音控制 |
| C→S | abort | 终止会话 |
| C→S | audio | 音频数据 |
| S→C | hello | 握手确认 |
| S→C | stt | 语音识别结果 |
| S→C | tts | TTS 控制 |
| S→C | llm | 表情/情绪 |
| S→C | mcp | MCP 工具调用 |
| S→C | audio | 音频数据 |

#### MQTT+UDP 协议

**特性**:
- MQTT 用于控制信令
- UDP 用于音频流（低延迟）
- 重连定时器
- 优雅关闭处理

---

### 4. MCP (Model Context Protocol)

#### 功能描述
实现 MCP 协议，使 AI 模型能够控制设备能力。

#### 功能规格

**JSON-RPC 2.0 实现**:
- 工具发现: `tools/list`
- 工具调用: `tools/call`
- 结果返回: `result` / `error`

**内置设备工具**:

```json
{
  "self.get_device_status": "查询设备状态",
  "self.audio_speaker.set_volume": "控制音量",
  "self.screen.set_brightness": "调节亮度",
  "self.screen.set_theme": "切换主题",
  "self.camera.take_photo": "拍照分析",
  "self.reboot": "重启设备"
}
```

**自定义工具扩展**:
- GPIO 控制
- 舵机电机
- 灯光控制
- 机器人运动

**MCP 消息流**:
```
设备 → 服务器: tools/list (发现能力)
服务器 → 设备: tools/call (调用函数)
设备 → 服务器: result/error (返回值)
```

---

### 5. 设备状态管理

#### 状态定义

```
┌─────────────────────────────────────────────────────────────┐
│                      设备状态机                               │
└─────────────────────────────────────────────────────────────┘

     kDeviceStateUnknown (未知)
              │
              ▼
     kDeviceStateStarting (启动中)
              │
              ├──► kDeviceStateWifiConfiguring (WiFi配置)
              │         │
              │         ▼
              │    [WiFi连接成功]
              │         │
              ▼         │
     kDeviceStateActivating (激活中)
              │
              ▼
     kDeviceStateIdle (空闲)
              │
              ├──► [检测到唤醒词]
              │         │
              │         ▼
              │    kDeviceStateConnecting (连接中)
              │         │
              │         ├──► [连接成功]
              │         │         │
              │         │         ├──► kDeviceStateListening (录音中)
              │         │         │         │
              │         │         │         ├──► [TTS开始]
              │         │         │         │         │
              │         │         │         │         ▼
              │         │         │         │  kDeviceStateSpeaking (播放中)
              │         │         │         │         │
              │         │         │         │         └──► [TTS结束]
              │         │         │         │                  │
              │         │         │         └──────────────────┘
              │         │         │
              │         │         └──► [用户停止/超时]
              │         │
              │         └──► [连接失败]
              │
              ├──► kDeviceStateUpgrading (升级中)
              │
              ├──► kDeviceStateAudioTesting (音频测试)
              │
              └──► kDeviceStateFatalError (致命错误)
```

#### 状态转换规则

- 严格的状态转换验证
- 事件驱动架构
- UI 更新与状态同步
- 错误恢复机制

---

### 6. 硬板支持

#### 功能描述
支持 70+ 种不同硬件板型的配置和驱动。

#### 主要板型系列

**Espressif 官方板**:
- ESP-BOX / ESP-BOX-3 / ESP-BOX-Lite
- Korvo-1 / Korvo-2 V3
- ESP32-S3-Korvo-1
- ESP32-S3-Box
- ESP32-LyraT

**M5Stack 系列**:
- CoreS3 / CoreS3-SE
- AtomS3 / AtomS3U / AtomS3R
- Atom Echo
- Cardputer
- StackS3

**LilyGO 系列**:
- T-Circle-S3
- T-Display-S3 / T-Display-P4
- T-Watch-S3

**Waveshare 系列**:
- Touch AMOLED 1.91"
- LCD 系列多款

**自定义板型**:
- Bread-Compact / Bread-Compact-WiFi
- Xmini
- Magiclick
- 70+ 其他板型

#### 芯片支持

| 芯片 | 特性 |
|------|------|
| ESP32 | 基础支持 |
| ESP32-S2 | 已弃用 |
| ESP32-C3 | 基础功能 |
| ESP32-S3 | 完整功能，支持 AFE 唤醒词 |
| ESP32-C5 | 新增支持 |
| ESP32-C6 | 新增支持 |
| ESP32-P4 | 高性能，大屏支持 |

---

### 7. 音频编解码器

#### 功能描述
支持多种硬件音频编解码器。

#### 支持的编解码器

| 编解码器 | 特性 |
|----------|------|
| ES8311 | 标准 I2S，支持 AEC 参考通道 |
| ES8374 | 高性能，内置 DSP |
| ES8388 | 常用方案 |
| ES8389 | 移动设备方案 |
| Box Codec | ESP-BOX 内置 |
| 无编解码器 | 直接 I2S DAC/ADC |

#### 音频参数配置

```c
#define AUDIO_INPUT_SAMPLE_RATE   24000  // 输入采样率
#define AUDIO_OUTPUT_SAMPLE_RATE  24000  // 输出采样率
#define AUDIO_CHANNELS             2      // 立体声 (主+参考)
#define AUDIO_BITS_PER_SAMPLE     16     // 16bit
#define AUDIO_I2S_GPIO_MCLK       GPIO_NUM_2
#define AUDIO_I2S_GPIO_BCLK       GPIO_NUM_3
#define AUDIO_I2S_GPIO_WS         GPIO_NUM_4
#define AUDIO_I2S_GPIO_DIN        GPIO_NUM_5
#define AUDIO_I2S_GPIO_DOUT       GPIO_NUM_6
```

---

### 8. WiFi 配置与网络管理

#### 功能描述
提供便捷的 WiFi 配置和网络连接管理。

#### WiFi 配置方式

**Blufi 配置**:
- 蓝牙低功耗 (BLE) 配网
- 扫码配网支持
- 二维码生成

**HTTP 配置**:
- 本地 Web 配置页面
- WiFi 扫描和选择
- 密码输入

**4G 调制解调器支持**:
- ML307 / EC801E (中国移动)
- NT26 (Notecard)
- 双网络板（WiFi + 4G 备份）

#### 网络功能

- WiFi 信号强度监控
- 自动重连
- HTTP 请求
- HTTPS/TLS 支持
- NTP 时间同步

---

### 9. OTA 固件升级

#### 功能描述
支持通过 HTTP 进行固件在线升级。

#### 功能规格

**版本检查**:
- HTTP API 版本查询
- 服务器时间同步
- 版本比较逻辑

**升级流程**:
```
1. 检查新版本
2. 下载固件到 OTA 分区
3. 校验固件完整性
4. 设置启动标志
5. 重启设备
6. 从新分区启动
7. 回滚机制（失败时）
```

**分区表布局** (V2, 16MB Flash):
```
┌─────────────────┬─────────┬────────────────┐
│ 分区名称        │ 大小    │ 说明           │
├─────────────────┼─────────┼────────────────┤
│ nvs             │ 16KB    │ 非易失存储     │
│ otadata         │ 8KB     │ OTA 数据       │
│ phy_init        │ 4KB     │ PHY 校准       │
│ ota_0           │ 4MB     │ 应用分区 0     │
│ ota_1           │ 4MB     │ 应用分区 1     │
│ assets          │ 8MB     │ 资源分区       │
└─────────────────┴─────────┴────────────────┘
```

---

### 10. 资源管理系统

#### 功能描述
管理设备资源，支持动态下载和更新。

#### 资源类型

**唤醒词模型**:
- 神经网络模型文件
- 可通过网络下载
- 版本管理

**主题文件**:
- 字体（压缩格式）
- 颜色方案
- 背景图片

**表情符号集合**:
- Noto Emoji
- Twemoji
- 自定义 GIF 表情

**语言包**:
- 支持 30+ 种语言
- 音频提示
- 文本翻译

**音效文件**:
- OGG 格式音效
- 唤醒音效
- 按键音效
- 系统通知音

#### 资源管理功能

- HTTP 下载（带进度）
- 校验和验证
- 内存映射访问
- 默认资源回退

---

### 11. 配置与设置

#### 功能描述
基于 NVS 的持久化配置系统。

#### 配置命名空间

| 命名空间 | 存储内容 |
|----------|----------|
| mqtt | MQTT 服务器配置 |
| websocket | WebSocket 配置 |
| ota | OTA 升级配置 |
| assets | 资源配置 |
| wifi | WiFi 配置 |
| audio | 音频配置 |
| display | 显示配置 |

#### 配置项

```c
// WebSocket 配置
struct WebSocketConfig {
    char url[256];
    char token[128];
    int protocol_version;
};

// 音频配置
struct AudioConfig {
    int volume;
    bool mute;
    int wakeup_mode;
    int power_level;  // LOW_POWER, BALANCED, PERFORMANCE
};

// 显示配置
struct DisplayConfig {
    int brightness;
    char theme[32];   // light, dark
    bool auto_off;
    int auto_off_delay;
};
```

---

### 12. 多语言支持

#### 功能描述
支持多语言界面和语音。

#### 支持的语言

中文（简体、繁体）、英语、日语、韩语、法语、德语、西班牙语、俄语、阿拉伯语、意大利语、葡萄牙语、印地语、泰语、越南语、印尼语、马来语、土耳其语、波兰语、荷兰语、瑞典语、挪威语、丹麦语、芬兰语、乌克兰语、捷克语、罗马尼亚语、匈牙利语、希腊语、希伯来语、泰卢固语等 30+ 种语言。

**语言功能**:
- UI 文本本地化
- 语音提示本地化
- 自动回退到英语

---

### 13. 电源管理

#### 功能描述
智能电源管理，延长电池寿命。

#### 功能规格

**功耗级别**:
- LOW_POWER: 降低 CPU 频率，降低 WiFi 性能
- BALANCED: 平衡性能和功耗
- PERFORMANCE: 最高性能

**自动休眠**:
- 可配置休眠定时器
- 检测用户活动
- 任意键唤醒

**电池监控**:
- ADC 电压检测
- 百分比显示
- 低电量警告
- 充电状态指示

---

### 14. 调试与测试

#### 功能描述
提供开发和调试支持功能。

#### 功能规格

**日志系统**:
- 分级日志（Error, Warning, Info, Debug, Verbose）
- UART 输出
- 可选的文件日志

**音频测试模式**:
- 录音测试
- 播放测试
- 回环测试

**调试功能**:
- 内存使用统计
- CPU 使用率监控
- 任务状态查看
- 堆栈溢出检测

---

## 技术架构

### 系统架构图

```
┌─────────────────────────────────────────────────────────────┐
│                        应用层                                │
├─────────────────────────────────────────────────────────────┤
│  状态机  │  业务逻辑  │  配置管理  │  资源管理  │  MCP 服务  │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                      服务层                                  │
├─────────────────────────────────────────────────────────────┤
│  音频服务  │  显示服务  │  网络服务  │  OTA 服务  │  协议层  │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                      驱动层                                  │
├─────────────────────────────────────────────────────────────┤
│  Audio Codec  │  Display Driver  │  WiFi Driver  │  I2S/SPI  │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                      硬件层                                  │
├─────────────────────────────────────────────────────────────┤
│  ESP32 SoC  │  Audio Codec  │  Display  │  Flash/PSRAM  │
└─────────────────────────────────────────────────────────────┘
```

### 目录结构

```
xiaozhi-esp32/
├── main/                         # 主程序源码
│   ├── application.cc             # 应用程序主类
│   ├── device_state.h             # 设备状态定义
│   ├── audio/                     # 音频模块
│   │   ├── audio_service.h        # 音频服务
│   │   ├── audio_codec.h          # 编解码器抽象
│   │   ├── processors/            # 音频处理器
│   │   │   └── afe_audio_processor.cc
│   │   └── wake_words/            # 唤醒词
│   ├── display/                   # 显示模块
│   │   ├── lvgl_display.h         # LVGL 显示基类
│   │   ├── lcd_display.cc         # LCD 显示
│   │   ├── oled_display.cc        # OLED 显示
│   │   └── emote_display.cc       # 表情显示
│   ├── protocols/                 # 协议实现
│   │   ├── websocket_protocol.cc  # WebSocket 协议
│   │   └── mqtt_protocol.cc       # MQTT 协议
│   ├── boards/                    # 板级支持
│   │   ├── common/                # 通用板级组件
│   │   ├── esp_box/               # ESP-BOX 配置
│   │   ├── m5stack_cores3/        # M5Stack CoreS3
│   │   └── ... (70+ 板型)
│   ├── mcp_server.cc              # MCP 服务器
│   ├── settings.cc                # 配置管理
│   ├── assets.cc                  # 资源管理
│   └── main.cc                    # 主入口
├── components/                    # ESP-IDF 组件
├── assets/                        # 资源文件
├── partitions/                    # 分区表
│   ├── partition-table.csv        # 单分区表
│   └── partitions_16MB.csv        # 16MB 分区表
├── CMakeLists.txt                 # 构建配置
├── sdkconfig.defaults             # SDK 默认配置
├── README.md                      # 项目说明
└── LICENSE                        # 许可证
```

---

## 依赖库

### ESP-IDF 组件

| 组件 | 版本 | 用途 |
|------|------|------|
| ESP-ADF | 最新 | 音频开发框架 |
| ESP-SR | 最新 | 语音识别 |
| LVGL | 9.2.2 | 图形库 |
| ESP-Protocol | - | HTTP/WebSocket/MQTT |

### 外部库

| 库 | 用途 |
|----|------|
| cJSON | JSON 解析 |
| libopus | Opus 编解码 |
| SPIFFS | 文件系统 |
| ESP-JPEG | 图像编码 |

---

## 配置参数

### 基础配置

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| server_url | string | wss://api.tenclass.net/xiaozhi/v1/ | 服务器地址 |
| token | string | - | 认证令牌 |
| protocol | string | websocket | 通信协议 |
| device_id | string | 自动(MAC) | 设备 ID |
| client_id | string | 自动(UUID) | 客户端 ID |

### 音频配置

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| volume | int | 80 | 音量 (0-100) |
| mute | bool | false | 静音 |
| wakeup_mode | int | 0 | 唤醒模式 |
| power_level | int | 1 | 功耗级别 |

### 显示配置

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| brightness | int | 80 | 亮度 (0-100) |
| theme | string | light | 主题 |
| auto_off | bool | true | 自动关闭 |
| auto_off_delay | int | 300 | 延迟(秒) |

---

## 性能指标

| 指标 | 目标值 | 说明 |
|------|--------|------|
| 内存占用 | < 5MB | 包含 PSRAM 使用 |
| 启动时间 | < 3s | 从上电到空闲 |
| 唤醒响应 | < 200ms | 检测延迟 |
| 音频延迟 | < 150ms | 端到端延迟 |
| 续航时间 | > 4h | 典型使用 |

---

## 未来扩展方向

1. **更多芯片支持**: ESP32-C5, ESP32-C6, ESP32-H2
2. **视觉能力**: ESP32-CAM 集成，图像识别
3. **多模态交互**: 手势识别，触摸交互
4. **更多传感器**: 温湿度，空气质量，运动检测
5. **本地 LLM**: 端侧大模型集成

---

## 附录

### 相关文档

- [STORY-V1.0.md](./STORY-V1.0.md) - 通用功能需求文档
- [STORY-V1.1.md](./STORY-V1.1.md) - Linux 实现技术规范
- ESP-IDF 编程指南
- LVGL 文档

### 版本历史

| 版本 | 日期 | 说明 |
|------|------|------|
| V1.0 | 2025-03-05 | ESP32 需求文档初始版本 |
| V1.1 | 2025-03-05 | 新增 GUI 系统详细设计和业务逻辑详细设计 |

---

*文档最后更新: 2025-03-05*

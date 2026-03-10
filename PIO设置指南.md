# PlatformIO 详细设置指南

## 目录
1. [安装PlatformIO](#1-安装platformio)
2. [打开项目](#2-打开项目)
3. [首次配置](#3-首次配置)
4. [编译上传](#4-编译上传)
5. [验证功能](#5-验证功能)

---

## 1. 安装PlatformIO

### 方法A：VS Code + PlatformIO插件（推荐）

1. **安装VS Code**
   - 下载：https://code.visualstudio.com/
   - 安装并打开

2. **安装PlatformIO IDE插件**
   - 点击左侧扩展图标（或按 Ctrl+Shift+X）
   - 搜索 "PlatformIO IDE"
   - 安装 "PlatformIO IDE" by PlatformIO
   - 等待安装完成（可能需要几分钟）

3. **重启VS Code**
   - 安装完成后重启VS Code

---

## 2. 打开项目

1. **打开项目文件夹**
   - 在VS Code中：文件 → 打开文件夹
   - 选择 `BookReader_ESP32` 文件夹
   - PlatformIO会自动识别项目

2. **等待初始化**
   - PlatformIO会自动下载Platform（espressif32）
   - 会自动下载依赖库（TFT_eSPI, LVGL）
   - 首次可能需要几分钟，请耐心等待
   - 查看底部状态栏进度

---

## 3. 首次配置（最重要！）

依赖库下载完成后，**必须手动配置**两个库文件。

---

### 3.1 配置TFT_eSPI库

#### 步骤1：找到TFT_eSPI库位置

在项目文件夹中找到：
```
.pio/
└── libdeps/
    └── esp32-s3-devkitc-1/
        └── TFT_eSPI/
```

**Windows完整路径示例：**
```
C:\Users\Administrator\Documents\BookReader\BookReader_ESP32\.pio\libdeps\esp32-s3-devkitc-1\TFT_eSPI\
```

#### 步骤2：备份原配置文件

在TFT_eSPI文件夹中：
1. 找到 `User_Setup.h`
2. 重命名为 `User_Setup.h.backup`（备份）

#### 步骤3：复制项目配置

从项目文件夹复制配置：
1. 找到项目中的 `include/User_Setup.h`
2. 复制它
3. 粘贴到TFT_eSPI文件夹中

**结果：**
TFT_eSPI文件夹中现在应该有：
- `User_Setup.h`（来自项目，新的）
- `User_Setup.h.backup`（原文件备份）

---

### 3.2 配置LVGL库

#### 步骤1：找到LVGL库位置

```
.pio/
└── libdeps/
    └── esp32-s3-devkitc-1/
        └── lvgl/
```

#### 步骤2：创建并替换lv_conf.h

在LVGL文件夹中：
1. 找到 `lv_conf_template.h`
2. 复制一份，重命名为 `lv_conf.h`
3. 用项目中的 `include/lv_conf.h` 替换它

**结果：**
LVGL文件夹中现在应该有：
- `lv_conf.h`（来自项目，新的）
- `lv_conf_template.h`（原模板）

---

## 4. 编译和上传

### 4.1 编译项目

**方法A：使用VS Code按钮**
1. 查看VS Code底部状态栏
2. 点击 "✓" 图标（Build）
3. 等待编译完成

**方法B：使用命令面板**
1. 按 F1 打开命令面板
2. 输入 "PlatformIO: Build"
3. 选择并执行

**方法C：使用终端**
```bash
pio run
```

#### 编译成功标志
看到类似输出：
```
RAM:   [=         ]   8.2% (used 42248 bytes from 512000 bytes)
Flash: [==        ]  17.5% (used 229537 bytes from 1310720 bytes)
======================== [SUCCESS] Took 15.32 seconds ========================
```

---

### 4.2 上传到开发板

#### 步骤1：连接开发板
- 用USB线连接ESP32-S3开发板到电脑
- 确认开发板电源灯亮

#### 步骤2：上传

**方法A：使用VS Code按钮**
1. 点击底部状态栏的 "→" 图标（Upload）

**方法B：使用命令面板**
1. 按 F1
2. 输入 "PlatformIO: Upload"
3. 选择并执行

**方法C：使用终端**
```bash
pio run --target upload
```

#### 上传成功标志
看到类似输出：
```
Writing at 0x000e8000... (100 %)
Wrote 951376 bytes (547606 compressed) at 0x00010000 in 12.1 seconds (effective 627.9 kbit/s)...
Hash of data verified.

Leaving...
Hard resetting via RTS pin...
======================== [SUCCESS] Took 20.15 seconds ========================
```

---

### 4.3 打开串口监视器

**方法A：使用VS Code按钮**
1. 点击底部状态栏的 "插头" 图标（Serial Monitor）

**方法B：使用命令面板**
1. 按 F1
2. 输入 "PlatformIO: Monitor"
3. 选择并执行

**方法C：使用终端**
```bash
pio device monitor
```

**串口设置：**
- 波特率：115200（已在platformio.ini中配置）

---

## 5. 验证功能

### 5.1 查看串口输出

串口监视器应该显示：
```
--- BookReader Minimal Test ---
Hardware init done
UI created
Setup complete!
```

### 5.2 检查屏幕显示

圆形屏幕应显示：
- **顶部**："BookReader Test"
- **中间**："Clicks: 0"
- **底部**："Click Me!" 按钮

### 5.3 测试触摸功能

用手指点击屏幕上的 "Click Me!" 按钮：
- 计数应增加（Clicks: 1, 2, 3...）
- 串口监视器应输出：
  ```
  Button clicked! Count: 1
  Button clicked! Count: 2
  ...
  ```

---

## 常见问题排查

### 问题1：找不到.pio文件夹
**原因**：PlatformIO还没初始化项目
**解决**：
- 等待PlatformIO自动初始化完成
- 或手动运行一次编译（pio run）

### 问题2：编译错误 - User_Setup.h相关
**原因**：TFT_eSPI未正确配置
**解决**：
- 重新按3.1步骤配置TFT_eSPI
- 确认`User_Setup.h`已复制到TFT_eSPI文件夹

### 问题3：编译错误 - lv_conf.h相关
**原因**：LVGL未正确配置
**解决**：
- 重新按3.2步骤配置LVGL
- 确认`lv_conf.h`存在于LVGL文件夹

### 问题4：屏幕不亮或花屏
**原因**：TFT_eSPI配置错误
**解决**：
- 检查TFT_eSPI的User_Setup.h
- 确认`#define GC9A01_DRIVER`存在
- 检查引脚定义是否正确

### 问题5：触摸无反应
**原因**：CST816S配置或硬件问题
**解决**：
- 检查引脚定义（6,7,13,5）
- 检查串口输出是否有错误
- 确认中断引脚是INPUT_PULLUP（代码已修复）

### 问题6：上传失败
**原因**：USB连接或驱动问题
**解决**：
- 确认USB线是数据线（不是充电线）
- 尝试更换USB端口
- 尝试按住BOOT按钮，点击上传，然后松开
- 检查设备管理器中是否有COM口

---

## 下一步

验证成功后，可继续按照 `开发方案V2.md` 进行后续开发：
1. 阶段2：SPIFFS文件系统
2. 阶段3：中文字体
3. 阶段4：图书数据结构
4. 阶段5：UI开发
5. 阶段6：图片解码
6. 阶段7：测试和优化

---

## 快速命令参考

```bash
# 编译
pio run

# 上传
pio run --target upload

# 编译+上传
pio run --target upload

# 串口监视器
pio device monitor

# 上传+监视
pio run --target upload && pio device monitor

# 清理编译文件
pio run --target clean
```

---

**祝开发顺利！** 🚀

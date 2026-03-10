# ESP32-S3-Touch-LCD-1.28 图书阅读器

基于ESP32-S3-Touch-LCD-1.28开发板的图书阅读器项目

## 硬件规格
- 开发板：ESP32-S3-Touch-LCD-1.28
- 屏幕：1.28寸圆形IPS LCD (240x240, GC9A01驱动)
- 触摸：CST816S触摸控制器

## 技术栈
- 开发框架：PlatformIO + Arduino
- 图形库：LVGL 8.x
- 屏幕驱动：TFT_eSPI
- 文件系统：SPIFFS

## 项目结构
```
BookReader_ESP32/
├── platformio.ini              # PlatformIO配置文件
├── src/
│   └── main.cpp                # 主程序
├── include/
│   ├── User_Setup.h            # TFT_eSPI配置
│   └── lv_conf.h               # LVGL配置
├── lib/
│   └── CST816S/                # 自定义触摸驱动库
│       ├── CST816S.h
│       └── CST816S.cpp
├── data/                       # SPIFFS数据目录
└── README.md
```

## 当前状态
最小验证程序已创建，用于测试：
- 屏幕显示
- 触摸输入
- LVGL基本功能

---

## 快速开始（PlatformIO）

### 前置要求
- 安装 VS Code
- 安装 PlatformIO IDE 插件

### 1. 安装依赖
首次打开项目时，PlatformIO会自动下载依赖库：
- TFT_eSPI
- LVGL

### 2. 配置库文件（重要！首次必须手动配置）

#### 2.1 配置TFT_eSPI
1. 找到TFT_eSPI库位置：
   - Windows: `.pio/libdeps/esp32-s3-devkitc-1/TFT_eSPI/`
2. 备份原文件：
   - 重命名 `User_Setup.h` → `User_Setup.h.backup`
3. 复制配置：
   - 将项目 `include/User_Setup.h` 复制到TFT_eSPI文件夹

#### 2.2 配置LVGL
1. 找到LVGL库位置：
   - Windows: `.pio/libdeps/esp32-s3-devkitc-1/lvgl/`
2. 备份并替换：
   - 重命名 `lv_conf_template.h` → `lv_conf.h`
   - 用项目 `include/lv_conf.h` 替换它

### 3. 编译和上传
```bash
# 在VS Code中按F1，选择：
# PlatformIO: Build (编译)
# PlatformIO: Upload (上传)
# PlatformIO: Upload and Monitor (上传并监视串口)
```

或使用命令行：
```bash
pio run --target upload
pio device monitor
```

### 4. 验证功能
- 串口监视器波特率：115200
- 屏幕应显示："BookReader Test" + "Click Me!" 按钮
- 点击按钮，计数增加

---

## 开发文档
- `PIO设置指南.md` - ⭐ 详细的PlatformIO设置步骤
- `技术难点分析.md` - 技术问题与解决方案
- `开发方案V2.md` - 完整的开发计划

---

## 常见问题

### Q: 编译错误：找不到User_Setup.h
**A**: 确认已按步骤2.1配置TFT_eSPI库

### Q: 编译错误：lv_conf.h相关
**A**: 确认已按步骤2.2配置LVGL库

### Q: 屏幕不亮
**A**: 检查TFT_eSPI配置，确认选择GC9A01驱动

---

## Git历史
```
d89060c - Initial commit: Minimal verification program
c49ac9d - Fix: Set IRQ pin to INPUT_PULLUP; Add setup guide
fb3188f - Add environment checklist
```

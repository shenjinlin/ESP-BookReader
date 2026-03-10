# ESP32-S3-Touch-LCD-1.28 图书阅读器

基于ESP32-S3-Touch-LCD-1.28开发板的图书阅读器项目

## 硬件规格
- 开发板：ESP32-S3-Touch-LCD-1.28
- 屏幕：1.28寸圆形IPS LCD (240x240, GC9A01驱动)
- 触摸：CST816S触摸控制器

## 技术栈
- 开发框架：Arduino
- 图形库：LVGL 8.x
- 屏幕驱动：TFT_eSPI
- 文件系统：SPIFFS

## 项目结构
```
BookReader_ESP32/
├── BookReader_ESP32.ino    # 主程序
├── lv_conf.h               # LVGL配置
├── User_Setup.h            # TFT_eSPI配置
├── CST816S.h/cpp           # 触摸驱动
├── .gitignore              # Git忽略文件
└── README.md               # 项目说明
```

## 当前状态
最小验证程序已创建，用于测试：
- 屏幕显示
- 触摸输入
- LVGL基本功能

## 下一步
1. 配置Arduino IDE环境
2. 安装必要的库（TFT_eSPI, LVGL）
3. 编译并上传最小验证程序
4. 验证硬件功能正常

## 开发文档
- `提示词.md` - 原始需求
- `技术难点分析.md` - 技术难点与解决方案
- `开发方案V2.md` - 详细开发计划

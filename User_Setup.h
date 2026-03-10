/******************************************************************************
 * TFT_eSPI 配置文件 - 针对 ESP32-S3-Touch-LCD-1.28 开发板
 * 
 * 根据微雪官方 Wiki 配置:
 * https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.28
 * 
 * LCD 规格:
 * - 驱动芯片: GC9A01
 * - 尺寸: 1.28寸圆形IPS
 * - 分辨率: 240x240
 * - 接口: SPI
 * 
 * 官方库版本要求:
 * - TFT_eSPI: v2.5.34
 * - LVGL: v8.3.10
 ******************************************************************************/

// 驱动芯片选择
#define GC9A01_DRIVER

// 屏幕分辨率
#define TFT_WIDTH  240
#define TFT_HEIGHT 240

// SPI 引脚定义 (ESP32-S3 官方定义)
#define TFT_MISO 12
#define TFT_MOSI 11
#define TFT_SCLK 10
#define TFT_CS    9  // Chip Select
#define TFT_DC    8  // Data/Command
#define TFT_RST  14  // Reset

// 背光控制
#define TFT_BL    2  // Backlight control
#define TFT_BACKLIGHT_ON HIGH

// SPI 频率设置
#define SPI_FREQUENCY  80000000  // 80MHz (官方配置)

// 加载字体
#define LOAD_GLCD   // 标准字体
#define LOAD_FONT2  // 小型字体
#define LOAD_FONT4  // 中型字体
#define LOAD_FONT6  // 大型字体
#define LOAD_FONT7  // 7段字体
#define LOAD_FONT8  // 大型平滑字体
#define LOAD_GFXFF  // FreeFonts

#define SMOOTH_FONT

// 颜色字节顺序 (GC9A01 使用 RGB)
#define TFT_RGB_ORDER TFT_RGB

// 支持 Transaction
#define SUPPORT_TRANSACTIONS

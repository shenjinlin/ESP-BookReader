/*
 * ESP32-S3-Touch-LCD-1.28 最小验证程序
 * 验证屏幕、触摸和LVGL基本功能
 * PlatformIO版本
 */

#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>
#include "lv_conf.h"
#include "CST816S.h"

#define EXAMPLE_LVGL_TICK_PERIOD_MS 2

static const uint16_t screenWidth = 240;
static const uint16_t screenHeight = 240;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[screenWidth * screenHeight / 10];

TFT_eSPI tft = TFT_eSPI(screenWidth, screenHeight);
CST816S touch(6, 7, 13, 5);

#if LV_USE_LOG != 0
void my_print(const char *buf)
{
    Serial.printf(buf);
    Serial.flush();
}
#endif

void my_disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t *)&color_p->full, w * h, true);
    tft.endWrite();

    lv_disp_flush_ready(disp_drv);
}

void my_touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    bool touched = touch.available();
    if (!touched)
    {
        data->state = LV_INDEV_STATE_REL;
    }
    else
    {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = touch.data.x;
        data->point.y = touch.data.y;
    }
}

lv_obj_t *label_status;
lv_obj_t *btn_test;
int click_count = 0;

static void btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        click_count++;
        String text = "Clicks: " + String(click_count);
        lv_label_set_text(label_status, text.c_str());
        Serial.println("Button clicked! Count: " + String(click_count));
    }
}

void setup()
{
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n--- BookReader Minimal Test ---");

    lv_init();

#if LV_USE_LOG != 0
    lv_log_register_print_cb(my_print);
#endif

    tft.begin();
    tft.setRotation(0);
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH);

    touch.begin();

    lv_disp_draw_buf_init(&draw_buf, buf, NULL, screenWidth * screenHeight / 10);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = screenWidth;
    disp_drv.ver_res = screenHeight;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register(&indev_drv);

    Serial.println("Hardware init done");

    lv_obj_t *label_title = lv_label_create(lv_scr_act());
    lv_label_set_text(label_title, "BookReader Test");
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);

    label_status = lv_label_create(lv_scr_act());
    lv_label_set_text(label_status, "Clicks: 0");
    lv_obj_align(label_status, LV_ALIGN_CENTER, 0, 0);

    btn_test = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn_test, 120, 50);
    lv_obj_align(btn_test, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_obj_add_event_cb(btn_test, btn_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_btn = lv_label_create(btn_test);
    lv_label_set_text(label_btn, "Click Me!");
    lv_obj_center(label_btn);

    Serial.println("UI created");
    Serial.println("Setup complete!");
}

void loop()
{
    lv_timer_handler();
    delay(5);
}

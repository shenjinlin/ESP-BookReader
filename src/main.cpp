/*
 * ESP32-S3-Touch-LCD-1.28 电子书阅读器
 * 圆形屏幕适配版本
 */

#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <FS.h>
#include <SPIFFS.h>
#include <time.h>
#include "lv_conf.h"
#include "CST816S.h"

extern lv_font_t chinese_7500_char;

#define EXAMPLE_LVGL_TICK_PERIOD_MS 2

static const uint16_t screenWidth = 240;
static const uint16_t screenHeight = 240;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[screenWidth * screenHeight / 10];

TFT_eSPI tft = TFT_eSPI();
CST816S touch(6, 7, 13, 5);

enum AppState {
    STATE_FILE_SELECT,
    STATE_READING,
    STATE_WELCOME,
    STATE_SCREENSAVER
};

AppState currentState = STATE_WELCOME;
String currentBook = "";
int currentPage = 0;
int pageCount = 0;
bool spiffsAvailable = false;
fs::File currentFile;
const int PAGE_SIZE = 300;

unsigned long lastActivityTime = 0;
const unsigned long SCREENSAVER_TIMEOUT = 5 * 60 * 1000;

lv_obj_t *welcome_screen;
lv_obj_t *main_screen;
lv_obj_t *file_list;
lv_obj_t *reader_screen;
lv_obj_t *reader_text;
lv_obj_t *page_label;
lv_obj_t *screensaver_screen;

void fileSelectEvent(lv_event_t *e);
void saveBookmarkEvent(lv_event_t *e);
void saveBookmark();
bool loadBookmark();
void createScreensaverScreen();
void checkScreensaver();
void handleScreensaverTouch();
void backEvent(lv_event_t *e);
void prevPageEvent(lv_event_t *e);
void nextPageEvent(lv_event_t *e);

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

static bool wasTouched = false;

void my_touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    bool touched = touch.available();
    if (!touched)
    {
        data->state = LV_INDEV_STATE_REL;
        wasTouched = false;
    }
    else
    {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = touch.data.x;
        data->point.y = touch.data.y;
        
        if (currentState == STATE_SCREENSAVER)
        {
            handleScreensaverTouch();
        }
        else
        {
            lastActivityTime = millis();
            
            if (currentState == STATE_READING && !wasTouched)
            {
                if (touch.data.x < screenWidth / 2)
                {
                    prevPageEvent(NULL);
                }
                else
                {
                    nextPageEvent(NULL);
                }
            }
        }
        
        wasTouched = touched;
        Serial.printf("Touch: x=%d, y=%d\n", touch.data.x, touch.data.y);
    }
}

bool initSPIFFS()
{
    if (!SPIFFS.begin(true))
    {
        Serial.println("SPIFFS initialization failed!");
        return false;
    }
    Serial.println("SPIFFS initialized successfully");
    return true;
}

void listFiles(lv_obj_t *list)
{
    lv_obj_clean(list);
    
    if (!spiffsAvailable)
    {
        lv_obj_t *btn = lv_list_add_btn(list, NULL, "未找到文件系统");
        lv_obj_set_style_text_font(btn, &chinese_7500_char, 0);
        return;
    }
    
    fs::File root = SPIFFS.open("/");
    fs::File file = root.openNextFile();
    
    bool hasFiles = false;
    while (file)
    {
        if (!file.isDirectory())
        {
            String fileName = file.name();
            if (fileName.endsWith(".txt"))
            {
                lv_obj_t *btn = lv_list_add_btn(list, NULL, fileName.c_str());
                lv_obj_set_style_text_font(btn, &chinese_7500_char, 0);
                char *fnCopy = (char *)malloc(fileName.length() + 1);
                strcpy(fnCopy, fileName.c_str());
                lv_obj_set_user_data(btn, fnCopy);
                lv_obj_add_event_cb(btn, fileSelectEvent, LV_EVENT_CLICKED, NULL);
                hasFiles = true;
            }
        }
        file = root.openNextFile();
    }
    
    if (!hasFiles)
    {
        lv_obj_t *btn = lv_list_add_btn(list, NULL, "未找到电子书");
        lv_obj_set_style_text_font(btn, &chinese_7500_char, 0);
    }
}

void updatePageLabel()
{
    String pageText = "第 " + String(currentPage + 1) + " 页 / 共 " + String(pageCount) + " 页";
    lv_label_set_text(page_label, pageText.c_str());
    lv_obj_set_style_text_font(page_label, &chinese_7500_char, 0);
}

void loadPageContent()
{
    if (!currentFile || !currentFile.available())
    {
        lv_label_set_text(reader_text, "文件结束");
        lv_obj_set_style_text_font(reader_text, &chinese_7500_char, 0);
        return;
    }
    
    String content = "";
    int bytesRead = 0;
    while (bytesRead < PAGE_SIZE && currentFile.available())
    {
        char c = currentFile.read();
        content += c;
        bytesRead++;
    }
    
    lv_label_set_text(reader_text, content.c_str());
    lv_obj_set_style_text_font(reader_text, &chinese_7500_char, 0);
}

void loadBookContent(const char *filename)
{
    Serial.printf("Attempting to open: %s\n", filename);
    
    if (currentFile)
    {
        currentFile.close();
    }
    
    Serial.println("Listing all files in SPIFFS:");
    fs::File root = SPIFFS.open("/");
    fs::File file = root.openNextFile();
    while (file)
    {
        if (!file.isDirectory())
        {
            Serial.printf("  - %s\n", file.name());
        }
        file = root.openNextFile();
    }
    
    String fullPath = filename;
    if (!fullPath.startsWith("/"))
    {
        fullPath = "/" + fullPath;
    }
    Serial.printf("Trying with full path: %s\n", fullPath.c_str());
    
    currentFile = SPIFFS.open(fullPath, "r");
    if (!currentFile)
    {
        Serial.println("Failed to open file with full path, trying without...");
        currentFile = SPIFFS.open(filename, "r");
    }
    
    if (!currentFile)
    {
        Serial.println("Failed to open file");
        lv_label_set_text(reader_text, "无法打开文件");
        lv_obj_set_style_text_font(reader_text, &chinese_7500_char, 0);
        return;
    }
    
    Serial.println("File opened successfully!");
    size_t fileSize = currentFile.size();
    Serial.printf("File size: %d bytes\n", fileSize);
    pageCount = (fileSize + PAGE_SIZE - 1) / PAGE_SIZE;
    currentPage = 0;
    
    loadPageContent();
    updatePageLabel();
}

void fileSelectEvent(lv_event_t *e)
{
    Serial.println("fileSelectEvent called!");
    lv_obj_t *target = lv_event_get_target(e);
    Serial.printf("Target object: %p\n", target);
    
    const char *fileName = (const char *)lv_obj_get_user_data(target);
    Serial.printf("Selected file (user data): %s\n", fileName ? fileName : "NULL");
    
    if (fileName && spiffsAvailable)
    {
        String fnStr = fileName;
        Serial.printf("File name string: %s\n", fnStr.c_str());
        
        if (fnStr.endsWith(".txt"))
        {
            currentBook = fileName;
            Serial.printf("Loading book: %s\n", fileName);
            loadBookContent(fileName);
            currentState = STATE_READING;
            lv_scr_load(reader_screen);
        }
        else
        {
            Serial.println("Not a valid e-book file");
        }
    }
    else
    {
        Serial.println("No file name or SPIFFS not available");
    }
}

void backEvent(lv_event_t *e)
{
    if (currentFile)
    {
        currentFile.close();
    }
    
    if (spiffsAvailable)
    {
        currentState = STATE_FILE_SELECT;
        listFiles(file_list);
        lv_scr_load(main_screen);
    }
    else
    {
        currentState = STATE_WELCOME;
        lv_scr_load(welcome_screen);
    }
}

void prevPageEvent(lv_event_t *e)
{
    if (currentPage > 0)
    {
        currentPage--;
        currentFile.seek(currentPage * PAGE_SIZE);
        loadPageContent();
        updatePageLabel();
    }
}

void nextPageEvent(lv_event_t *e)
{
    if (currentPage < pageCount - 1)
    {
        currentPage++;
        loadPageContent();
        updatePageLabel();
    }
}

void saveBookmarkEvent(lv_event_t *e)
{
    saveBookmark();
}

void saveBookmark()
{
    if (!spiffsAvailable || currentBook.isEmpty())
    {
        return;
    }
    
    fs::File file = SPIFFS.open("/bookmark.txt", "w");
    if (file)
    {
        file.println(currentBook);
        file.println(currentPage);
        file.close();
        Serial.printf("Bookmark saved: %s, page %d\n", currentBook.c_str(), currentPage);
    }
}

bool loadBookmark()
{
    if (!spiffsAvailable)
    {
        return false;
    }
    
    fs::File file = SPIFFS.open("/bookmark.txt", "r");
    if (!file)
    {
        return false;
    }
    
    String bookmarkFile = file.readStringUntil('\n');
    bookmarkFile.trim();
    String bookmarkPageStr = file.readStringUntil('\n');
    file.close();
    
    if (bookmarkFile.isEmpty())
    {
        return false;
    }
    
    int bookmarkPage = bookmarkPageStr.toInt();
    Serial.printf("Loading bookmark: %s, page %d\n", bookmarkFile.c_str(), bookmarkPage);
    
    if (SPIFFS.exists(bookmarkFile) || SPIFFS.exists("/" + bookmarkFile))
    {
        String fullPath = bookmarkFile;
        if (!fullPath.startsWith("/"))
        {
            fullPath = "/" + fullPath;
        }
        
        currentFile = SPIFFS.open(fullPath, "r");
        if (currentFile)
        {
            currentBook = bookmarkFile;
            size_t fileSize = currentFile.size();
            pageCount = (fileSize + PAGE_SIZE - 1) / PAGE_SIZE;
            currentPage = bookmarkPage;
            
            if (currentPage >= pageCount)
            {
                currentPage = 0;
            }
            
            currentFile.seek(currentPage * PAGE_SIZE);
            loadPageContent();
            updatePageLabel();
            return true;
        }
    }
    
    return false;
}

void startReadingEvent(lv_event_t *e)
{
    Serial.println("startReadingEvent called!");
    if (spiffsAvailable)
    {
        Serial.println("Switching to file select screen");
        currentState = STATE_FILE_SELECT;
        listFiles(file_list);
        lv_scr_load(main_screen);
    }
    else
    {
        Serial.println("SPIFFS not available");
    }
}

void createWelcomeScreen()
{
    welcome_screen = lv_obj_create(NULL);
    
    lv_obj_t *title = lv_label_create(welcome_screen);
    lv_label_set_text(title, "电子书阅读器");
    lv_obj_set_style_text_font(title, &chinese_7500_char, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);
    
    lv_obj_t *subtitle = lv_label_create(welcome_screen);
    if (spiffsAvailable)
    {
        lv_label_set_text(subtitle, "点击开始阅读");
    }
    else
    {
        lv_label_set_text(subtitle, "请上传文件");
    }
    lv_obj_set_style_text_font(subtitle, &chinese_7500_char, 0);
    lv_obj_align(subtitle, LV_ALIGN_CENTER, 0, -10);
    
    lv_obj_t *btn_start = lv_btn_create(welcome_screen);
    lv_obj_set_size(btn_start, 110, 45);
    lv_obj_align(btn_start, LV_ALIGN_BOTTOM_MID, 0, -35);
    lv_obj_add_event_cb(btn_start, startReadingEvent, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *label_btn = lv_label_create(btn_start);
    if (spiffsAvailable)
    {
        lv_label_set_text(label_btn, "开始");
    }
    else
    {
        lv_label_set_text(label_btn, "查看");
    }
    lv_obj_set_style_text_font(label_btn, &chinese_7500_char, 0);
    lv_obj_center(label_btn);
}

void createMainScreen()
{
    main_screen = lv_obj_create(NULL);
    
    lv_obj_t *title = lv_label_create(main_screen);
    lv_label_set_text(title, "电子书");
    lv_obj_set_style_text_font(title, &chinese_7500_char, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);
    
    file_list = lv_list_create(main_screen);
    lv_obj_set_size(file_list, 180, 150);
    lv_obj_align(file_list, LV_ALIGN_CENTER, 0, 5);
}

void createReaderScreen()
{
    reader_screen = lv_obj_create(NULL);
    
    lv_obj_t *back_btn = lv_btn_create(reader_screen);
    lv_obj_set_size(back_btn, 55, 30);
    lv_obj_align(back_btn, LV_ALIGN_TOP_LEFT, 12, 12);
    lv_obj_add_event_cb(back_btn, backEvent, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese_7500_char, 0);
    lv_obj_center(back_label);
    
    lv_obj_t *bookmark_btn = lv_btn_create(reader_screen);
    lv_obj_set_size(bookmark_btn, 55, 30);
    lv_obj_align(bookmark_btn, LV_ALIGN_TOP_RIGHT, -12, 12);
    lv_obj_add_event_cb(bookmark_btn, saveBookmarkEvent, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *bookmark_label = lv_label_create(bookmark_btn);
    lv_label_set_text(bookmark_label, "书签");
    lv_obj_set_style_text_font(bookmark_label, &chinese_7500_char, 0);
    lv_obj_center(bookmark_label);
    
    reader_text = lv_label_create(reader_screen);
    lv_label_set_long_mode(reader_text, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(reader_text, 190);
    lv_obj_align(reader_text, LV_ALIGN_TOP_MID, 0, 55);
    lv_obj_set_style_text_line_space(reader_text, 4, 0);
    lv_obj_clear_flag(reader_text, LV_OBJ_FLAG_SCROLLABLE);
    
    page_label = lv_label_create(reader_screen);
    lv_label_set_text(page_label, "第 1 页 / 共 1 页");
    lv_obj_set_style_text_font(page_label, &chinese_7500_char, 0);
    lv_obj_align(page_label, LV_ALIGN_BOTTOM_MID, 0, -18);
}

void setup()
{
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== BookReader Started ===");
    
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH);
    
    lv_init();
    
    tft.init();
    tft.setRotation(0);
    
    touch.begin();
    
    spiffsAvailable = initSPIFFS();
    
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
    
    lv_theme_set_parent(lv_theme_default_get(), NULL);
    
    createWelcomeScreen();
    createMainScreen();
    createReaderScreen();
    createScreensaverScreen();
    
    lastActivityTime = millis();
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    
    if (loadBookmark())
    {
        currentState = STATE_READING;
        lv_scr_load(reader_screen);
        Serial.println("Loaded bookmark successfully!");
    }
    else
    {
        lv_scr_load(welcome_screen);
        Serial.println("No bookmark found, showing welcome screen.");
    }
    
    Serial.println("Setup complete!");
}

void createScreensaverScreen()
{
    screensaver_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screensaver_screen, lv_color_black(), LV_STATE_DEFAULT);
}

void checkScreensaver()
{
    if (currentState == STATE_SCREENSAVER)
    {
        return;
    }
    
    unsigned long currentTime = millis();
    if (currentTime - lastActivityTime > SCREENSAVER_TIMEOUT)
    {
        currentState = STATE_SCREENSAVER;
        lv_scr_load(screensaver_screen);
    }
}

void handleScreensaverTouch()
{
    lastActivityTime = millis();
    
    if (spiffsAvailable)
    {
        currentState = STATE_FILE_SELECT;
        listFiles(file_list);
        lv_scr_load(main_screen);
    }
    else
    {
        currentState = STATE_WELCOME;
        lv_scr_load(welcome_screen);
    }
}

void loop()
{
    lv_timer_handler();
    checkScreensaver();
    delay(5);
}

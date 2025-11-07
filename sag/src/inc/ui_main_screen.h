/* 文件: inc/ui_main_screen.h */

#ifndef INC_UI_MAIN_SCREEN_H_
#define INC_UI_MAIN_SCREEN_H_

#include "../../lvgl/lvgl.h"
#include "weather_service.h" // 包含数据结构定义
#include "greenhouse_screen.h"
#include <time.h>                // 包含时间处理相关函数
#include <stdlib.h>              // 包含标准库函数
#include <stdio.h>               // 包含标准输入输出库
// 主界面 UI 结构体：集中管理所有需要跨模块访问的 UI 指针
typedef struct {
    lv_obj_t *label_time;
    lv_obj_t *label_date;
    lv_obj_t *label_weather;
    lv_obj_t *label_humidity;
    lv_obj_t *label_temp;
    lv_obj_t *label_pm25;
    lv_obj_t *label_loc;
    lv_obj_t *img_weather;
    lv_obj_t *img_advertise;
} main_ui_t;

// 全局 UI 指针（在 main_screen.c 中定义并初始化）
extern main_ui_t *main_ui;
// extern greenhouse_ui_t *gh_ui;
// 主屏幕对象指针（用于从其他屏幕返回）
extern lv_obj_t * main_screen_obj;
// 函数声明
void led_switch_callback(lv_event_t * e);
void goto_gh_screen(lv_event_t * e);
void create_main_screen(lv_obj_t * parent);
void start_ui_timers(void);;
// 声明UI更新函数
void update_weather_ui(const weather_info_t *data);

#endif // INC_UI_MAIN_SCREEN_H_

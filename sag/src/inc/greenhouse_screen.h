/* 文件: inc/greenhouse_screen.h */
#ifndef INC_GREENHOUSE_SCREEN_H_
#define INC_GREENHOUSE_SCREEN_H_
#include "../../lvgl/lvgl.h"
#include "weather_service.h" // 包含数据结构定义
#include "stdio.h"
// 主界面 UI 结构体：集中管理所有需要跨模块访问的 UI 指针
typedef struct {
    lv_obj_t *label_time;
    lv_obj_t *label_date;
    lv_obj_t *label_weather;
    lv_obj_t *label_humidity;
    lv_obj_t *label_temp;
    lv_obj_t *label_pm25;
    lv_obj_t *label_loc;
    lv_obj_t *img_advertise;
} greenhouse_ui_t;

// 全局 UI 指针（在 main_screen.c 中定义并初始化）
extern lv_obj_t *gh_screen;   // 大棚屏幕对象
extern greenhouse_ui_t gh_ui; // 大棚UI控件集合
void create_greenhouse_screen(lv_obj_t * parent);
LV_FONT_DECLARE(chinese_ziku);

/* 外部触发：若大棚屏幕处于激活状态，则依据模型刷新当前棚的指标与右侧开关 */
void greenhouse_screen_refresh_ui_from_model(void);

#endif

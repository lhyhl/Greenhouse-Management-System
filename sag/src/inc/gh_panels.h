/* 文件: src/inc/gh_panels.h */
#ifndef INC_GH_PANELS_H_
#define INC_GH_PANELS_H_

#include "../../lvgl/lvgl.h"
#include "gh_model.h"

typedef struct {
    /* 左侧 */
    lv_obj_t *left_box;
    lv_obj_t *left_title;
    lv_obj_t *gh_btns[6];

    /* 中部灰色容器 */
    lv_obj_t *center_box;
    lv_obj_t *data_box;
    /* 卡片值与状态标签 */
    lv_obj_t *soil_value;
    lv_obj_t *soil_status;
    lv_obj_t *co2_value;
    lv_obj_t *co2_status;
    lv_obj_t *light_value;
    lv_obj_t *light_status;
    lv_obj_t *th_value;     /* 温湿度组合值 */
    lv_obj_t *th_status;
    /* 心知天气：空气湿度卡片 */
    lv_obj_t *airhum_value;
    lv_obj_t *airhum_status;
    /* 图片区域 */
    lv_obj_t *img_box;
    lv_obj_t *img_obj;

    /* 右侧控制 */
    lv_obj_t *right_box;
    lv_obj_t *sw_irrigation;
    lv_obj_t *sw_light;
    lv_obj_t *sw_ventilation;
    lv_obj_t *back_btn;
} gh_panels_t;

/* 构建左侧按钮面板 */
void gh_panels_create_left(lv_obj_t *parent, gh_panels_t *ui, int gh_count, lv_event_cb_t on_select_cb);
/* 构建中间灰色展示面板 */
void gh_panels_create_center(lv_obj_t *parent, gh_panels_t *ui);
/* 更新中间面板的数据卡片 */
void gh_panels_update_metrics(gh_panels_t *ui, const greenhouse_data_t *d);
/* 仅更新某一项数据卡片（用于开关事件的局部刷新） */
void gh_panels_update_soil(gh_panels_t *ui, const greenhouse_data_t *d);
void gh_panels_update_light(gh_panels_t *ui, const greenhouse_data_t *d);
void gh_panels_update_co2(gh_panels_t *ui, const greenhouse_data_t *d);
/* 构建右侧控制面板 */
void gh_panels_create_right(lv_obj_t *parent, gh_panels_t *ui, lv_event_cb_t sw_irri_cb, lv_event_cb_t sw_light_cb, lv_event_cb_t sw_vent_cb, lv_event_cb_t back_cb);
/* 更新右侧开关状态 */
void gh_panels_update_switches(gh_panels_t *ui, const greenhouse_data_t *d);
/* 更新顶部数据盒中的空气湿度（心知天气） */
void gh_panels_update_air_humidity(gh_panels_t *ui, const char *air_hum_text);

LV_FONT_DECLARE(chinese_ziku);

#endif // INC_GH_PANELS_H_
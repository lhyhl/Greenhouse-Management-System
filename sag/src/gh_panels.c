/* 文件: src/gh_panels.c */ // 界面面板：负责构建左/中/右区域以及数据/状态的展示与局部刷新
#include "inc/gh_panels.h"
#include <stdio.h>
#include <string.h>

LV_IMG_DECLARE(Background); // 声明图片资源（背景），由其他 .c 文件提供定义

static lv_obj_t * create_card(lv_obj_t * parent, const char * title, lv_obj_t ** value_label, lv_obj_t ** status_label)
{                                            // 创建一个数据卡片，含标题、数值与状态
    lv_obj_t * card = lv_obj_create(parent); // 在父容器下新建卡片对象
    /* 两列布局下的卡片尺寸，配合列间距2与容器内边距6 */
    lv_obj_set_size(card, 185, 90);                                 // 设置卡片尺寸（宽 185，高 90）
    lv_obj_set_style_bg_color(card, lv_color_white(), 0);           // 设置背景为白色
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);                 // 背景不透明
    lv_obj_set_style_radius(card, 16, 0);                           // 圆角半径 16
    lv_obj_set_style_border_width(card, 0, 0);                      // 无边框
    lv_obj_set_style_shadow_width(card, 8, 0);                      // 阴影宽度 8
    lv_obj_set_style_shadow_color(card, lv_color_hex(0xC0C0C0), 0); // 阴影颜色灰色
    lv_obj_set_style_pad_all(card, 10, 0);                          // 内边距统一为 10
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);                // 禁止滚动标志

    lv_obj_t * title_label = lv_label_create(card);                      // 在卡片中创建标题标签
    lv_label_set_text(title_label, title);                               // 设置标题文本
    lv_obj_set_style_text_font(title_label, &chinese_ziku, 0);           // 设置中文字体
    lv_obj_set_style_text_color(title_label, lv_color_hex(0x2D6A4F), 0); // 设置标题文字颜色
    lv_obj_align(title_label, LV_ALIGN_TOP_LEFT, 0, 0);                  // 左上角对齐

    *value_label = lv_label_create(card);                                 // 创建数值标签，并通过指针返回
    lv_obj_set_style_text_font(*value_label, &chinese_ziku, 0);           // 设置数值标签字体
    lv_obj_set_style_text_color(*value_label, lv_color_hex(0x1B4332), 0); // 设置数值文字颜色
    lv_obj_align(*value_label, LV_ALIGN_TOP_RIGHT, -2, 0);                // 右上角对齐，略微左移
    lv_label_set_text(*value_label, "--");                                // 初始文本为占位符

    *status_label = lv_label_create(card);                                 // 创建状态标签，并通过指针返回
    lv_obj_set_style_bg_color(*status_label, lv_color_hex(0xE7F5E6), 0);   // 状态标签背景色（浅绿）
    lv_obj_set_style_bg_opa(*status_label, LV_OPA_COVER, 0);               // 背景不透明
    lv_obj_set_style_radius(*status_label, 10, 0);                         // 圆角半径 10
    lv_obj_set_style_pad_hor(*status_label, 8, 0);                         // 水平内边距 8
    lv_obj_set_style_pad_ver(*status_label, 4, 0);                         // 垂直内边距 4
    lv_obj_set_style_text_font(*status_label, &chinese_ziku, 0);           // 状态文字使用中文字体
    lv_obj_set_style_text_color(*status_label, lv_color_hex(0x2D6A4F), 0); // 状态文字颜色
    lv_label_set_text(*status_label, "--");                                // 初始状态为占位文本
    lv_obj_align(*status_label, LV_ALIGN_BOTTOM_LEFT, 0, -2);              // 底部左侧对齐，略微上移

    return card; // 返回卡片对象指针
}

/* 根据状态文本为状态标签设置颜色风格：
   - "正常"或"适宜"显示绿色
   - "偏高"或"偏低"显示黄色
   - "天气"视为绿色
*/
static void apply_status_style(lv_obj_t * label, const char * status_text)
{                                      // 根据状态内容应用不同的颜色样式
    if(!label || !status_text) return; // 若参数无效则直接返回
    bool good = strstr(status_text, "正常") || strstr(status_text, "适宜") || strstr(status_text, "天气") ||
                strstr(status_text, "稳定");                                // 绿色条件
    bool warn = strstr(status_text, "偏高") || strstr(status_text, "偏低"); // 黄色条件

    if(good) { // 适宜/正常/天气/稳定 → 绿色
        /* 使用与大棚按钮一致的绿色体系 */
        lv_obj_set_style_bg_color(label, lv_color_hex(0x7FFFAA), 0);   /* 按钮背景绿 */
        lv_obj_set_style_text_color(label, lv_color_hex(0x0E3B2C), 0); /* 按钮文字绿 */
    } else if(warn) {                                                  // 偏高/偏低 → 黄色
        lv_obj_set_style_bg_color(label, lv_color_hex(0xFFF7C2), 0);   // 背景黄色
        lv_obj_set_style_text_color(label, lv_color_hex(0x8A6D00), 0); // 文字深黄
    } else {                                                           // 其他 → 灰色
        lv_obj_set_style_bg_color(label, lv_color_hex(0xEEEEEE), 0);   // 背景灰色
        lv_obj_set_style_text_color(label, lv_color_hex(0x333333), 0); // 文字深灰
    }
}

void gh_panels_create_left(lv_obj_t * parent, gh_panels_t * ui, int gh_count, lv_event_cb_t on_select_cb)
{                                                                 // 创建左侧选择面板（大棚按钮列表）
    ui->left_box = lv_obj_create(parent);                         // 左侧容器
    lv_obj_set_size(ui->left_box, 200, 400);                      // 固定尺寸：宽 200，高 400
    lv_obj_set_pos(ui->left_box, 0, 80);                          // 位置：左上角起点向下偏移 80
    lv_obj_set_style_bg_color(ui->left_box, lv_color_white(), 0); // 背景白色
    lv_obj_set_style_border_width(ui->left_box, 0, 0);            // 无边框
    lv_obj_clear_flag(ui->left_box, LV_OBJ_FLAG_SCROLLABLE);      // 禁止滚动
    lv_obj_set_style_radius(ui->left_box, 0, 0);                  // 直角容器
    lv_obj_set_style_pad_all(ui->left_box, 8, 0);                 // 内边距 8
    lv_obj_set_style_pad_row(ui->left_box, 10, 0);                // 行间距 10
    lv_obj_set_flex_flow(ui->left_box, LV_FLEX_FLOW_COLUMN);      // 列布局

    ui->left_title = lv_label_create(ui->left_box);                         // 创建标题标签
    lv_label_set_text(ui->left_title, "大棚管理");                          // 标题文本
    lv_obj_set_style_text_font(ui->left_title, &chinese_ziku, 0);           // 中文字体
    lv_obj_set_style_text_color(ui->left_title, lv_color_hex(0x006400), 0); // 深绿文字

    for(int i = 0; i < gh_count && i < 6; ++i) {                                   // 限制最多显示 6 个按钮
        lv_obj_t * btn = lv_btn_create(ui->left_box);                              // 创建按钮
        lv_obj_set_size(btn, 160, 60);                                             // 按钮尺寸
        lv_obj_set_style_radius(btn, 12, 0);                                       // 圆角 12
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x7FFFAA), 0);                 // 默认背景绿
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x1B5E20), LV_STATE_PRESSED);  // 按下态深绿
        lv_obj_set_style_border_width(btn, 0, 0);                                  // 无边框
        lv_obj_set_style_shadow_width(btn, 8, 0);                                  // 阴影宽度 8
        lv_obj_set_style_shadow_opa(btn, LV_OPA_40, 0);                            // 阴影透明度 40%
        lv_obj_set_style_shadow_color(btn, lv_color_hex(0x1B5E20), 0);             // 阴影颜色深绿
        lv_obj_add_event_cb(btn, on_select_cb, LV_EVENT_CLICKED, (void *)(long)i); // 点击事件回调，携带索引

        lv_obj_t * lbl = lv_label_create(btn);                       // 按钮文字标签
        char text[16];                                               // 文本缓冲区
        snprintf(text, sizeof(text), "大棚%d", i + 1);               // 生成 "大棚X" 文本
        lv_label_set_text(lbl, text);                                // 设置按钮文字
        lv_obj_set_style_text_font(lbl, &chinese_ziku, 0);           // 中文字体
        lv_obj_set_style_text_color(lbl, lv_color_hex(0x0E3B2C), 0); // 文字深绿
        lv_obj_center(lbl);                                          // 居中显示
        ui->gh_btns[i] = btn;                                        // 保存按钮指针到数组
    }
}

void gh_panels_create_center(lv_obj_t * parent, gh_panels_t * ui)
{                                                                         // 创建中间面板（上：数据卡片，下：图片）
    ui->center_box = lv_obj_create(parent);                               // 中间容器
    lv_obj_set_size(ui->center_box, 400, 400);                            // 固定尺寸：宽 400，高 400
    lv_obj_set_pos(ui->center_box, 200, 80);                              // 位置：相对屏幕左上角，右移 200，下移 80
    lv_obj_set_style_bg_color(ui->center_box, lv_color_hex(0xDDDDDD), 0); // 背景浅灰
    lv_obj_set_style_bg_opa(ui->center_box, LV_OPA_COVER, 0);             // 不透明
    lv_obj_set_style_border_width(ui->center_box, 0, 0);                  // 无边框
    lv_obj_set_style_radius(ui->center_box, 12, 0);                       // 圆角 12
    lv_obj_clear_flag(ui->center_box, LV_OBJ_FLAG_SCROLLABLE);            // 禁止滚动
    lv_obj_set_style_pad_all(ui->center_box, 8, 0);                       // 内边距 8

    /* 上半部分：数据卡片 */
    ui->data_box = lv_obj_create(ui->center_box);                       // 数据区容器
    lv_obj_set_size(ui->data_box, LV_PCT(100), 208);                    // 宽度 100%，高度 208
    lv_obj_set_style_bg_color(ui->data_box, lv_color_hex(0xEEEEEE), 0); // 背景更浅的灰
    lv_obj_set_style_border_width(ui->data_box, 0, 0);                  // 无边框
    lv_obj_set_style_radius(ui->data_box, 8, 0);                        // 圆角 8
    /* 将数据区左右内边距从8降到6，释放水平空间 */
    lv_obj_set_style_pad_all(ui->data_box, 6, 0);              // 内边距 6
    lv_obj_clear_flag(ui->data_box, LV_OBJ_FLAG_SCROLLABLE);   // 禁止滚动
    lv_obj_set_flex_flow(ui->data_box, LV_FLEX_FLOW_ROW_WRAP); // 行内换行布局，适合两列卡片
    /* 收紧行/列间距以保证两列完整显示 */
    lv_obj_set_style_pad_row(ui->data_box, 6, 0);    // 行间距 6
    lv_obj_set_style_pad_column(ui->data_box, 2, 0); // 列间距 2

    /* 第一行：土壤湿度、光照强度 */
    (void)create_card(ui->data_box, "土壤湿度", &ui->soil_value, &ui->soil_status);   // 卡片1：土壤湿度
    (void)create_card(ui->data_box, "光照强度", &ui->light_value, &ui->light_status); // 卡片2：光照强度
    /* 第二行：二氧化碳、空气湿度 */
    (void)create_card(ui->data_box, "二氧化碳", &ui->co2_value, &ui->co2_status);       // 卡片3：二氧化碳
    (void)create_card(ui->data_box, "空气湿度", &ui->airhum_value, &ui->airhum_status); // 卡片4：空气湿度（天气）

    /* 下半部分：图片 */
    ui->img_box = lv_obj_create(ui->center_box);                       // 图片区容器
    lv_obj_set_size(ui->img_box, LV_PCT(100), 190);                    // 宽度 100%，高度 190
    lv_obj_set_style_bg_color(ui->img_box, lv_color_hex(0xCCCCCC), 0); // 背景更深的灰
    lv_obj_set_style_border_width(ui->img_box, 0, 0);                  // 无边框
    lv_obj_set_style_radius(ui->img_box, 8, 0);                        // 圆角 8
    lv_obj_align(ui->img_box, LV_ALIGN_BOTTOM_MID, 0, 0);              // 底部居中对齐
    lv_obj_clear_flag(ui->img_box, LV_OBJ_FLAG_SCROLLABLE);            // 禁止滚动

    ui->img_obj = lv_img_create(ui->img_box); // 创建图片对象
    lv_img_set_src(ui->img_obj, &Background); // 默认设置背景图片
    lv_obj_center(ui->img_obj);               // 居中显示图片
}

void gh_panels_update_metrics(gh_panels_t * ui, const greenhouse_data_t * d)
{                                                           // 刷新中间数据卡片的数值与状态
    if(!ui || !d) return;                                   // 参数校验
    char buf[64];                                           // 文本缓冲区（可容纳两行）
    snprintf(buf, sizeof(buf), "%d%%", d->soil_moisture);   // 拼接土壤湿度百分比
    lv_label_set_text(ui->soil_value, buf);                 // 更新土壤湿度数值
    const char * soil_status = gh_model_soil_status_ctx(d); // 计算土壤状态（考虑灌溉）
    lv_label_set_text(ui->soil_status, soil_status);        // 更新状态标签
    apply_status_style(ui->soil_status, soil_status);       // 应用状态颜色样式

    /* 单位下移为第二行，避免与数据重合 */
    snprintf(buf, sizeof(buf), "%d\nPPM", d->co2_ppm);         // 二氧化碳数值与单位换行显示
    lv_label_set_text(ui->co2_value, buf);                     // 更新 CO2 数值
    const char * co2_status = gh_model_co2_status(d->co2_ppm); // 计算 CO2 状态
    lv_label_set_text(ui->co2_status, co2_status);             // 更新状态标签
    apply_status_style(ui->co2_status, co2_status);            // 应用状态颜色样式

    snprintf(buf, sizeof(buf), "%d\nLUX", d->light_lux);             // 光照强度数值与单位换行显示
    lv_label_set_text(ui->light_value, buf);                         // 更新光照数值
    const char * light_status = gh_model_light_status(d->light_lux); // 计算光照状态
    lv_label_set_text(ui->light_status, light_status);               // 更新状态标签
    apply_status_style(ui->light_status, light_status);              // 应用状态颜色样式
}

/* 局部刷新：仅更新土壤湿度卡片 */
void gh_panels_update_soil(gh_panels_t * ui, const greenhouse_data_t * d)
{                                                           // 仅刷新土壤相关的数值与状态
    if(!ui || !d) return;                                   // 参数校验
    char buf[32];                                           // 文本缓冲区
    snprintf(buf, sizeof(buf), "%d%%", d->soil_moisture);   // 拼接百分比文本
    lv_label_set_text(ui->soil_value, buf);                 // 更新数值标签
    const char * soil_status = gh_model_soil_status_ctx(d); // 计算状态文本
    lv_label_set_text(ui->soil_status, soil_status);        // 更新状态标签
    apply_status_style(ui->soil_status, soil_status);       // 应用对应样式
}

/* 局部刷新：仅更新光照强度卡片 */
void gh_panels_update_light(gh_panels_t * ui, const greenhouse_data_t * d)
{                                                                    // 仅刷新光照相关的数值与状态
    if(!ui || !d) return;                                            // 参数校验
    char buf[32];                                                    // 文本缓冲区
    snprintf(buf, sizeof(buf), "%d\nLUX", d->light_lux);             // 拼接数据与单位（换行）
    lv_label_set_text(ui->light_value, buf);                         // 更新数值标签
    const char * light_status = gh_model_light_status(d->light_lux); // 计算状态文本
    lv_label_set_text(ui->light_status, light_status);               // 更新状态标签
    apply_status_style(ui->light_status, light_status);              // 应用对应样式
}

/* 局部刷新：仅更新二氧化碳卡片 */
void gh_panels_update_co2(gh_panels_t * ui, const greenhouse_data_t * d)
{                                                              // 仅刷新 CO2 相关的数值与状态
    if(!ui || !d) return;                                      // 参数校验
    char buf[32];                                              // 文本缓冲区
    snprintf(buf, sizeof(buf), "%d\nPPM", d->co2_ppm);         // 拼接数据与单位（换行）
    lv_label_set_text(ui->co2_value, buf);                     // 更新数值标签
    const char * co2_status = gh_model_co2_status(d->co2_ppm); // 计算状态文本
    lv_label_set_text(ui->co2_status, co2_status);             // 更新状态标签
    apply_status_style(ui->co2_status, co2_status);            // 应用对应样式
}

void gh_panels_create_right(lv_obj_t * parent, gh_panels_t * ui, lv_event_cb_t sw_irri_cb, lv_event_cb_t sw_light_cb,
                            lv_event_cb_t sw_vent_cb, lv_event_cb_t back_cb)
{                                                                  // 创建右侧面板（系统开关与返回）
    ui->right_box = lv_obj_create(parent);                         // 右侧容器
    lv_obj_set_size(ui->right_box, 200, 400);                      // 固定尺寸：宽 200，高 400
    lv_obj_set_pos(ui->right_box, 600, 80);                        // 位置：右侧偏移 600，下移 80
    lv_obj_set_style_bg_color(ui->right_box, lv_color_white(), 0); // 背景白色
    lv_obj_set_style_border_width(ui->right_box, 0, 0);            // 无边框
    lv_obj_clear_flag(ui->right_box, LV_OBJ_FLAG_SCROLLABLE);      // 禁止滚动
    lv_obj_set_style_radius(ui->right_box, 0, 0);                  // 直角容器
    lv_obj_set_style_pad_all(ui->right_box, 8, 0);                 // 内边距 8
    lv_obj_set_style_pad_row(ui->right_box, 10, 0);                // 行间距 10
    lv_obj_set_flex_flow(ui->right_box, LV_FLEX_FLOW_COLUMN);      // 列布局

    lv_obj_t * title = lv_label_create(ui->right_box);             // 标题标签
    lv_label_set_text(title, "智能控制系统");                      // 标题文本
    lv_obj_set_style_text_font(title, &chinese_ziku, 0);           // 中文字体
    lv_obj_set_style_text_color(title, lv_color_hex(0x006400), 0); // 深绿文字

    /* 每个功能一行：标签 + 开关 */
    lv_obj_t * row1 = lv_obj_create(ui->right_box);                                               // 行1：灌溉系统
    lv_obj_set_width(row1, LV_PCT(100));                                                          // 行宽 100%
    lv_obj_set_height(row1, 60);                                                                  // 行高 60
    lv_obj_set_style_radius(row1, 12, 0);                                                         // 圆角 12
    lv_obj_set_style_bg_color(row1, lv_color_hex(0xE1FFFF), 0);                                   // 背景浅青
    lv_obj_set_style_border_width(row1, 0, 0);                                                    // 无边框
    lv_obj_set_style_pad_hor(row1, 10, 0);                                                        // 水平内边距 10
    lv_obj_set_style_pad_ver(row1, 8, 0);                                                         // 垂直内边距 8
    lv_obj_set_flex_flow(row1, LV_FLEX_FLOW_ROW);                                                 // 行内排列
    lv_obj_set_flex_align(row1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); // 左对齐，垂直居中
    lv_obj_t * lbl1 = lv_label_create(row1);                                                      // 行1标签
    lv_label_set_text(lbl1, "灌溉系统");                                                          // 标签文本
    lv_obj_set_style_text_font(lbl1, &chinese_ziku, 0);                                           // 中文字体
    lv_obj_set_flex_grow(lbl1, 1);                                                                // 标签占据剩余空间
    ui->sw_irrigation = lv_switch_create(row1);                                                   // 灌溉开关
    lv_obj_add_event_cb(ui->sw_irrigation, sw_irri_cb, LV_EVENT_VALUE_CHANGED, NULL);             // 值变化回调

    lv_obj_t * row2 = lv_obj_create(ui->right_box);                                               // 行2：补光系统
    lv_obj_set_width(row2, LV_PCT(100));                                                          // 行宽 100%
    lv_obj_set_height(row2, 60);                                                                  // 行高 60
    lv_obj_set_style_radius(row2, 12, 0);                                                         // 圆角 12
    lv_obj_set_style_bg_color(row2, lv_color_hex(0xE1FFFF), 0);                                   // 背景浅青
    lv_obj_set_style_border_width(row2, 0, 0);                                                    // 无边框
    lv_obj_set_style_pad_hor(row2, 10, 0);                                                        // 水平内边距 10
    lv_obj_set_style_pad_ver(row2, 8, 0);                                                         // 垂直内边距 8
    lv_obj_set_flex_flow(row2, LV_FLEX_FLOW_ROW);                                                 // 行内排列
    lv_obj_set_flex_align(row2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); // 左对齐，垂直居中
    lv_obj_t * lbl2 = lv_label_create(row2);                                                      // 行2标签
    lv_label_set_text(lbl2, "补光系统");                                                          // 标签文本
    lv_obj_set_style_text_font(lbl2, &chinese_ziku, 0);                                           // 中文字体
    lv_obj_set_flex_grow(lbl2, 1);                                                                // 标签占据剩余空间
    ui->sw_light = lv_switch_create(row2);                                                        // 补光开关
    lv_obj_add_event_cb(ui->sw_light, sw_light_cb, LV_EVENT_VALUE_CHANGED, NULL);                 // 值变化回调

    lv_obj_t * row3 = lv_obj_create(ui->right_box);                                               // 行3：通风系统
    lv_obj_set_width(row3, LV_PCT(100));                                                          // 行宽 100%
    lv_obj_set_height(row3, 60);                                                                  // 行高 60
    lv_obj_set_style_radius(row3, 12, 0);                                                         // 圆角 12
    lv_obj_set_style_bg_color(row3, lv_color_hex(0xE1FFFF), 0);                                   // 背景浅青
    lv_obj_set_style_border_width(row3, 0, 0);                                                    // 无边框
    lv_obj_set_style_pad_hor(row3, 10, 0);                                                        // 水平内边距 10
    lv_obj_set_style_pad_ver(row3, 8, 0);                                                         // 垂直内边距 8
    lv_obj_set_flex_flow(row3, LV_FLEX_FLOW_ROW);                                                 // 行内排列
    lv_obj_set_flex_align(row3, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); // 左对齐，垂直居中
    lv_obj_t * lbl3 = lv_label_create(row3);                                                      // 行3标签
    lv_label_set_text(lbl3, "通风系统");                                                          // 标签文本
    lv_obj_set_style_text_font(lbl3, &chinese_ziku, 0);                                           // 中文字体
    lv_obj_set_flex_grow(lbl3, 1);                                                                // 标签占据剩余空间
    ui->sw_ventilation = lv_switch_create(row3);                                                  // 通风开关
    lv_obj_add_event_cb(ui->sw_ventilation, sw_vent_cb, LV_EVENT_VALUE_CHANGED, NULL);            // 值变化回调

    /* 移除右侧额外数据行，将光照强度与空气湿度展示迁移到中间数据区 */ // 说明：简化右侧，仅保留开关与返回

    /* 返回主屏幕 */
    ui->back_btn = lv_btn_create(ui->right_box);                        // 返回按钮
    lv_obj_set_width(ui->back_btn, LV_PCT(100));                        // 按钮宽度 100%
    lv_obj_set_height(ui->back_btn, 50);                                // 按钮高度 50
    lv_obj_set_style_radius(ui->back_btn, 12, 0);                       // 圆角 12
    lv_obj_set_style_bg_color(ui->back_btn, lv_color_hex(0x1B5E20), 0); // 背景深绿
    lv_obj_add_event_cb(ui->back_btn, back_cb, LV_EVENT_CLICKED, NULL); // 点击返回回调
    lv_obj_t * back_lbl = lv_label_create(ui->back_btn);                // 返回按钮文字
    lv_label_set_text(back_lbl, "返回主屏幕");                          // 文字内容
    lv_obj_set_style_text_font(back_lbl, &chinese_ziku, 0);             // 中文字体
    lv_obj_set_style_text_color(back_lbl, lv_color_white(), 0);         // 白色文字
    lv_obj_center(back_lbl);                                            // 居中显示文字
}

void gh_panels_update_switches(gh_panels_t * ui, const greenhouse_data_t * d)
{                         // 根据模型同步右侧开关状态
    if(!ui || !d) return; // 参数校验
    /* 同步开关状态为当前大棚 */
    if(d->irrigation_on)
        lv_obj_add_state(ui->sw_irrigation, LV_STATE_CHECKED); // 灌溉：打开 → 勾选
    else
        lv_obj_clear_state(ui->sw_irrigation, LV_STATE_CHECKED); // 灌溉：关闭 → 取消勾选

    if(d->light_on)
        lv_obj_add_state(ui->sw_light, LV_STATE_CHECKED); // 补光：打开 → 勾选
    else
        lv_obj_clear_state(ui->sw_light, LV_STATE_CHECKED); // 补光：关闭 → 取消勾选

    if(d->ventilation_on)
        lv_obj_add_state(ui->sw_ventilation, LV_STATE_CHECKED); // 通风：打开 → 勾选
    else
        lv_obj_clear_state(ui->sw_ventilation, LV_STATE_CHECKED); // 通风：关闭 → 取消勾选
}

void gh_panels_update_air_humidity(gh_panels_t * ui, const char * air_hum_text)
{                                                              // 更新空气湿度（天气）卡片的数值与状态
    if(!ui || !ui->airhum_value || !ui->airhum_status) return; // 参数校验
    lv_label_set_text(ui->airhum_value,
                      air_hum_text && air_hum_text[0] ? air_hum_text : "--%"); // 更新数值，空则显示占位
    /* 天气空气湿度不参与状态计算，展示占位状态 */
    lv_label_set_text(ui->airhum_status, "天气");  // 状态固定为 "天气"
    apply_status_style(ui->airhum_status, "天气"); // 应用绿色样式
}
/* 文件: inc/greenhouse_screen.c */ // 大棚屏幕：包含左侧选择、中间数据与图片、右侧控制开关
#include "inc/greenhouse_screen.h" 
#include "inc/ui_main_screen.h" 
#include "inc/gh_model.h" 
#include "inc/gh_panels.h" 
#include "inc/function.h"
#include "inc/net_client.h" 
#include <string.h> 
/* 声明图片资源（.c 文件内定义的 lv_img_dsc_t 变量） */
LV_IMG_DECLARE(Background); // 背景图
LV_IMG_DECLARE(greenhouse1); // 大棚1图片
LV_IMG_DECLARE(greenhouse2); // 大棚2图片
LV_IMG_DECLARE(greenhouse3); // 大棚3图片
LV_IMG_DECLARE(greenhouse4); // 大棚4图片
// 定义全局变量
lv_obj_t * gh_screen = NULL; // 屏幕对象（用于 lv_scr_load 切换）
greenhouse_ui_t gh_ui; // 屏幕顶栏 UI 控件集合（时间等）
static gh_panels_t s_panels; // 三个区域的控件集合（左、中、右）
static lv_timer_t * s_refresh_timer = NULL; // 数据随机刷新定时器指针
static lv_timer_t * s_weather_timer = NULL; // 天气湿度更新定时器指针
static char s_air_hum_text[16] = "--%"; /* 天气空气湿度（心知天气，展示在中间数据区） */
// 返回主屏幕按钮事件回调
static void back_to_main_btn_cb(lv_event_t * e) // 返回主屏幕按钮事件回调
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) { // 仅处理点击事件
        if(main_screen_obj) { // 主屏幕对象有效
            // 直接切换回主屏幕，避免动画状态机干扰
            lv_scr_load(main_screen_obj); // 加载主屏幕
        }
    }
}

/* 左侧大棚选择按钮事件：切换数据并同步右侧开关 */
static void select_greenhouse_cb(lv_event_t * e) // 左侧大棚选择按钮事件：切换数据并同步右侧开关
{
    if(lv_event_get_code(e) != LV_EVENT_CLICKED) return; // 非点击事件直接返回
    int index = (int)(long)lv_event_get_user_data(e); // 获取按钮绑定的棚索引
    gh_model_select(index); // 切换当前选中的大棚
    /* 切换时仅显示该棚的当前数据与开关，不刷新随机数据 */
    const greenhouse_data_t *d = gh_model_current(); // 取当前棚数据
    gh_panels_update_metrics(&s_panels, d); // 刷新中间数据卡片
    gh_panels_update_switches(&s_panels, d); // 同步右侧开关状态
    gh_panels_update_air_humidity(&s_panels, s_air_hum_text); // 同步天气空气湿度

    /* 根据所选大棚，切换下方图片到对应资源 */
    switch(index) { // 选择对应图片资源
        case 0: lv_img_set_src(s_panels.img_obj, &greenhouse1); break; // 棚1
        case 1: lv_img_set_src(s_panels.img_obj, &greenhouse2); break; // 棚2
        case 2: lv_img_set_src(s_panels.img_obj, &greenhouse3); break; // 棚3
        case 3: lv_img_set_src(s_panels.img_obj, &greenhouse4); break; // 棚4
        default: lv_img_set_src(s_panels.img_obj, &Background); break; // 其他 → 背景
    }
}

/* 右侧开关事件：更新模型并触发设备控制 */
static void sw_irrigation_cb(lv_event_t * e) // 右侧开关事件：灌溉系统开关联动
{
    if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) return; // 非值变化事件不处理
    lv_obj_t *obj = lv_event_get_target(e); // 获取事件目标对象（开关）
    bool on = lv_obj_has_state(obj, LV_STATE_CHECKED); // 判断是否勾选
    gh_model_set_switch_irrigation(on); // 更新模型中的灌溉开关状态
    /* 只调整土壤湿度，避免其他指标联动更新 */
    gh_model_adjust_soil_current(); // 根据开关调整土壤湿度
    const greenhouse_data_t *d = gh_model_current(); // 取当前棚数据
    gh_panels_update_soil(&s_panels, d); // 仅刷新土壤卡片
    /* 上报灌溉系统状态 */
    client_send_system_state(gh_model_current_index(), "irrigation", on); // 发送状态到服务器
}
static void sw_light_cb(lv_event_t * e) // 右侧开关事件：补光系统开关联动
{
    if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) return; // 非值变化事件不处理
    lv_obj_t *obj = lv_event_get_target(e); // 获取事件目标对象（开关）
    bool on = lv_obj_has_state(obj, LV_STATE_CHECKED); // 判断是否勾选
    gh_model_set_switch_light(on); // 更新模型中的补光开关状态
    control_light_for_current(on); // 按当前选中棚控制对应补光灯
    /* 只调整光照强度，避免其他指标联动更新 */
    gh_model_adjust_light_current(); // 根据开关调整光照强度
    const greenhouse_data_t *d = gh_model_current(); // 取当前棚数据
    gh_panels_update_light(&s_panels, d); // 仅刷新光照卡片
    /* 上报补光系统状态 */
    client_send_system_state(gh_model_current_index(), "light", on); // 发送状态到服务器
}
static void sw_vent_cb(lv_event_t * e) // 右侧开关事件：通风系统开关联动
{
    if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) return; // 非值变化事件不处理
    lv_obj_t *obj = lv_event_get_target(e); // 获取事件目标对象（开关）
    bool on = lv_obj_has_state(obj, LV_STATE_CHECKED); // 判断是否勾选
    gh_model_set_switch_ventilation(on); // 更新模型中的通风开关状态
    /* 只调整二氧化碳，避免其他指标联动更新 */
    gh_model_adjust_co2_current(); // 根据开关调整 CO2 值
    const greenhouse_data_t *d = gh_model_current(); // 取当前棚数据
    gh_panels_update_co2(&s_panels, d); // 仅刷新 CO2 卡片
    /* 上报通风系统状态 */
    client_send_system_state(gh_model_current_index(), "ventilation", on); // 发送状态到服务器
}

/* 屏幕定时器：按固定周期刷新当前大棚随机数据 */
static void refresh_timer_cb(lv_timer_t * timer) // 屏幕定时器：按固定周期刷新当前大棚随机数据
{
    LV_UNUSED(timer); // 未使用参数，避免编译警告
    const greenhouse_data_t *d0 = gh_model_current(); // 获取当前选中棚的数据指针
    /* 遍历找到当前指针对应的索引，然后随机刷新该棚数据 */
    int cur = 0; // 默认索引为 0
    for(int i=0;i<gh_model_count();++i) { // 遍历所有棚
        if(gh_model_get(i) == d0) { cur = i; break; } // 指针匹配则得到当前索引
    }
    gh_model_randomize(cur); // 刷新该棚的随机数据
    const greenhouse_data_t *d = gh_model_current(); // 再次取当前棚数据
    gh_panels_update_metrics(&s_panels, d); // 刷新中间数据卡片
    gh_panels_update_air_humidity(&s_panels, s_air_hum_text); // 同步天气空气湿度
    /* 上报当前棚指标到服务器 */
    client_send_metrics(gh_model_current_index(), // 大棚索引
                        d->soil_moisture, // 土壤湿度
                        d->co2_ppm, // 二氧化碳
                        d->light_lux, // 光照强度
                        d->temp_c, // 温度
                        d->humidity); // 空气湿度
}

/* 天气定时器：获取心知天气的空气湿度并更新中间数据卡片 */
static void weather_timer_cb(lv_timer_t * timer) // 天气定时器：获取心知天气的空气湿度并更新中间数据卡片
{
    LV_UNUSED(timer); // 未使用参数，避免编译警告
    weather_info_t info; // 天气信息结构体
    if(get_guangzhou_weather(&info) == 0) { // 获取广州天气成功
        /* 构造百分比文本 */
        char buf[16]; // 文本缓冲区
        if(info.humidity[0]) snprintf(buf, sizeof(buf), "%s%%", info.humidity); // 有值 → 拼接 %
        else snprintf(buf, sizeof(buf), "--%%"); // 无值 → 占位 --%
        strncpy(s_air_hum_text, buf, sizeof(s_air_hum_text)-1); // 拷贝到全局文本
        s_air_hum_text[sizeof(s_air_hum_text)-1] = '\0'; // 确保结尾为 \0
        /* 同步中间数据区卡片显示 */
        gh_panels_update_air_humidity(&s_panels, s_air_hum_text); // 刷新天气空气湿度卡片
    }
}
void create_greenhouse_screen(lv_obj_t * parent) // 创建并初始化温室屏幕
{
    LV_UNUSED(parent); // 目前不使用传入父对象（屏幕父应为 NULL）
    // 已创建则直接返回，避免重复创建
    if(gh_screen != NULL) return; // 防止重复构建屏幕

    // 创建独立屏幕对象（父为 NULL 即为屏幕）
    gh_screen = lv_obj_create(NULL); // 新建屏幕对象
    lv_obj_clear_flag(gh_screen, LV_OBJ_FLAG_SCROLLABLE); // 屏幕不可滚动
    lv_obj_set_style_bg_color(gh_screen, lv_color_hex(0x888888), 0); // 背景灰色
    lv_obj_set_style_bg_opa(gh_screen, LV_OPA_COVER, 0); // 背景不透明
    lv_obj_set_style_border_width(gh_screen, 0, 0); // 无边框

    // 最上方的容器(深绿色)
    lv_obj_t * top_box = lv_obj_create(gh_screen); // 顶栏容器
    lv_obj_set_size(top_box, 800, 80); // 容器大小
    lv_obj_set_pos(top_box, 0, 0); // 位置左上角
    lv_obj_set_style_bg_color(top_box, lv_color_hex(0x006400), 0); // 深绿色背景
    lv_obj_set_style_border_width(top_box, 0, 0);                  // 无边框
    lv_obj_clear_flag(top_box, LV_OBJ_FLAG_SCROLLABLE);            // 禁止滚动
    lv_obj_set_style_radius(top_box, 0, 0);                        // 四个角设置成直角
    // 给最上方的容器增加标签
    lv_obj_t * label_name = lv_label_create(top_box);                 // 创建标题标签
    lv_label_set_text(label_name, "大棚监控");                        // 初始占位文本
    lv_obj_set_style_text_font(label_name, &chinese_ziku, 0);         // 使用中文字体
    lv_obj_set_style_text_color(label_name, lv_color_white(), 0);     // 白色文字
    lv_obj_set_style_text_align(label_name, LV_TEXT_ALIGN_CENTER, 0); // 居中对齐
    lv_obj_align(label_name, LV_ALIGN_LEFT_MID, 0, 0);                // 左侧中线对齐

    // 顶栏右侧时间（白色字体）
    lv_obj_t * label_time_top = lv_label_create(top_box); // 创建时间标签
    lv_label_set_text(label_time_top, "00:00:00"); // 初始时间占位
    lv_obj_set_style_text_font(label_time_top, &chinese_ziku, 0); // 中文字体
    lv_obj_set_style_text_color(label_time_top, lv_color_white(), 0); // 白色文字
    lv_obj_align(label_time_top, LV_ALIGN_RIGHT_MID, -10, 0); // 右侧中线对齐，向左偏移 10
    gh_ui.label_time = label_time_top; // 保存到全局 UI 结构

    /* 初始化数据模型（4个大棚） */
    gh_model_init(4); // 初始化 4 个大棚的模型数据

    /* 左侧面板：大棚1/2/3 */
    gh_panels_create_left(gh_screen, &s_panels, gh_model_count(), select_greenhouse_cb); // 构建左侧选择面板
    /* 中间面板：上半部分数据卡片，下半部分图片 */
    gh_panels_create_center(gh_screen, &s_panels); // 构建中间数据与图片面板
    /* 默认显示大棚1图片 */
    lv_img_set_src(s_panels.img_obj, &greenhouse1); // 默认图片为棚1
    /* 右侧面板：智能控制系统 */
    gh_panels_create_right(gh_screen, &s_panels, sw_irrigation_cb, sw_light_cb, sw_vent_cb, back_to_main_btn_cb); // 构建右侧开关面板

    /* 默认选中大棚1，初始刷新数据与开关状态 */
    gh_model_select(0); // 选中棚1
    const greenhouse_data_t *d = gh_model_current(); // 获取当前棚数据
    gh_panels_update_metrics(&s_panels, d); // 刷新中间数据卡片
    gh_panels_update_switches(&s_panels, d); // 同步右侧开关状态
    gh_panels_update_air_humidity(&s_panels, s_air_hum_text); // 同步天气空气湿度

    /* 创建周期刷新定时器（例如每5秒刷新一次） */
    s_refresh_timer = lv_timer_create(refresh_timer_cb, 5000, NULL); // 屏幕数据定时刷新
    /* 天气湿度定时器：每60秒更新一次 */
    s_weather_timer = lv_timer_create(weather_timer_cb, 60000, NULL); // 天气数据定时刷新
    /* 立即触发一次天气更新，填充初值 */
    weather_timer_cb(NULL); // 先更新一次天气空气湿度
}

/* 若大棚屏幕可见，则根据模型刷新当前棚的指标与右侧开关，确保外部控制后UI即时同步 */
void greenhouse_screen_refresh_ui_from_model(void)
{
    if(!gh_screen) return;
    /* 仅当当前激活屏幕为大棚屏幕时执行刷新 */
    if(lv_scr_act() != gh_screen) return;
    const greenhouse_data_t *d = gh_model_current();
    gh_panels_update_metrics(&s_panels, d);
    gh_panels_update_switches(&s_panels, d);
}
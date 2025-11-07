/* 文件: src/main_screen.c */

#include "inc/ui_main_screen.h"
#include "inc/weather_service.h"
#include "inc/time_service.h"
#include "inc/greenhouse_screen.h"
#include "inc/gh_model.h"
#include "inc/function.h"
#include "inc/net_client.h"
#include "inc/kernel_list.h"
LV_IMG_DECLARE(Background);     // 声明背景图片资源（需要实际图片文件支持）
LV_IMG_DECLARE(Location);       // 声明位置图标图片资源（Location.c 定义）
LV_IMG_DECLARE(qingtian);       // 晴天图标
LV_IMG_DECLARE(duoyun);         // 多云/阴天图标
LV_IMG_DECLARE(Rain);           // 雨天图标
LV_IMG_DECLARE(thunder_shower); // 雷/雷阵雨图标
/* 广告图片资源（由 img/Advertisement*.c 生成） */
LV_IMG_DECLARE(Advertisement1);
LV_IMG_DECLARE(Advertisement2);
LV_IMG_DECLARE(Advertisement3);
static const char * TAG = "UI_MAIN_SCREEN";       // 定义日志标签
LV_FONT_DECLARE(lv_font_source_han_sans_bold_20); // 声明思源黑体粗体20px字体
LV_FONT_DECLARE(chinese_ziku);                    // 声明自定义中文字库

// 主界面 UI 指针
main_ui_t * main_ui = NULL;
// 主屏幕对象指针定义
lv_obj_t * main_screen_obj = NULL;

/*
 * 右下角广告轮播：基于内核链表 kernel_list.h 管理三张图片，定时切换
 */
typedef struct ad_item
{
    struct list_head link;    // 链表节点
    const lv_img_dsc_t * img; // 图片资源指针
} ad_item_t;

static LIST_HEAD(s_ad_list);                  // 广告图片链表头（哨兵）
static struct list_head * s_ad_cursor = NULL; // 当前游标（链表节点指针）
static lv_timer_t * s_ad_timer        = NULL; // 轮播定时器

/* 定时器回调：切换到链表中的下一张图片 */
static void advertise_timer_cb(lv_timer_t * t)
{
    LV_UNUSED(t);
    // 如果广告链表为空、主界面未创建或广告图片控件不存在，则直接返回
    if(list_empty(&s_ad_list) || main_ui == NULL || main_ui->img_advertise == NULL) return;

    // 初始化或推进游标到下一节点（跳过哨兵）
    if(s_ad_cursor == NULL) {
        s_ad_cursor = s_ad_list.next;
        if(s_ad_cursor == &s_ad_list) return; // 链表只有哨兵，直接返回
    } else {
        s_ad_cursor = s_ad_cursor->next;
        // 如果游标已经到达哨兵节点（链表末尾），则回绕到第一个实际节点
        if(s_ad_cursor == &s_ad_list) s_ad_cursor = s_ad_cursor->next; // 回绕到首节点
    }
    // 通过游标获取对应的广告项结构体
    ad_item_t * item = list_entry(s_ad_cursor, ad_item_t, link);
    if(item && item->img) {
        lv_img_set_src(main_ui->img_advertise, item->img);
    }
}

/* 初始化广告图片链表与定时轮播 */
static void init_advertise_carousel(void)
{
    static ad_item_t a1, a2, a3; // 静态节点，避免动态分配

    // 初始化链表头与各节点自循环指针
    INIT_LIST_HEAD(&s_ad_list);
    INIT_LIST_HEAD(&a1.link);
    INIT_LIST_HEAD(&a2.link);
    INIT_LIST_HEAD(&a3.link);

    // 绑定图片资源
    a1.img = &Advertisement1;
    a2.img = &Advertisement2;
    a3.img = &Advertisement3;

    // 依次插入到链表（尾插维持顺序 1->2->3）
    list_add_tail(&a1.link, &s_ad_list);
    list_add_tail(&a2.link, &s_ad_list);
    list_add_tail(&a3.link, &s_ad_list);

    // 重置游标，并立即显示第一张
    s_ad_cursor = NULL;
    advertise_timer_cb(NULL);

    // 创建轮播定时器：每 5 秒切换一次
    s_ad_timer = lv_timer_create(advertise_timer_cb, 5000, NULL);
}
// --- UI更新函数的实现 ---
void update_weather_ui(const weather_info_t * data)
{
    if(!data) return;                                               // 如果数据指针为空则直接返回
    printf("[UI_MAIN_SCREEN]Updating UI with new weather data.\n"); // 开始更新UI
    // 更新位置标签
    lv_label_set_text_fmt(main_ui->label_loc, "%s", data->city);
    // 更新天气现象标签
    lv_label_set_text(main_ui->label_weather, data->weather_text);
    // 更新温度标签
    lv_label_set_text_fmt(main_ui->label_temp, "%s C", data->temperature);
    // 更新湿度标签）
    lv_label_set_text_fmt(main_ui->label_humidity, "%s%%", data->humidity);

    // PM2.5
    lv_label_set_text(main_ui->label_pm25, "--");

    // 根据天气文本切换图标
    const lv_img_dsc_t * icon = &duoyun; // 默认：多云
    const char * t            = data->weather_text;
    if(t && t[0]) {
        if(strstr(t, "雷")) {
            icon = &thunder_shower;
        } else if(strstr(t, "雨")) {
            icon = &Rain;
        } else if(strstr(t, "晴")) {
            icon = &qingtian;
        } else if(strstr(t, "云") || strstr(t, "阴")) {
            icon = &duoyun;
        }
    }
    if(main_ui->img_weather) {
        lv_img_set_src(main_ui->img_weather, icon);
    }
}

// 开关状态改变的事件回调函数
void led_switch_callback(lv_event_t * e)
{
    Open_Close_led(e);
    /* 同步到服务器：主界面灯光总开关状态 */
    lv_obj_t * obj = lv_event_get_target(e);
    bool on        = lv_obj_has_state(obj, LV_STATE_CHECKED);
    /* 同步模型：主屏幕总开关控制所有大棚的补光状态 */
    gh_model_set_switch_light_all(on);
    gh_model_adjust_light_all();
    /* 若当前激活屏幕为大棚屏幕，刷新当前棚UI展示 */
    greenhouse_screen_refresh_ui_from_model();
    client_send_system_state(-1, "main_light", on);
}

void goto_gh_screen(lv_event_t * e)
{
    if(gh_screen == NULL) {
        // 传入当前活动屏幕作为父对象
        create_greenhouse_screen(lv_scr_act());
    }
    lv_scr_load(gh_screen); // 正确加载屏幕对象
}

// 服务器命令轮询回调：定期接收并处理入站指令
static void server_command_poll_cb(lv_timer_t * t)
{
    LV_UNUSED(t);
    client_poll_commands();
}

// === UI创建函数 ===
void create_main_screen(lv_obj_t * parent)
{
    // 记录主屏幕对象，便于其他界面返回
    main_screen_obj = parent;
    // 初始化主界面 UI 结构体指针
    static main_ui_t g_main_ui;
    main_ui = &g_main_ui;
    // 屏幕禁止滑动 & 设置背景图片
    // lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
    // lv_obj_t *bg = lv_img_create(parent);
    // lv_img_set_src(bg, &Background);
    // lv_obj_center(bg);
    // lv_obj_move_background(bg);

    // 清除父对象的可滚动标志，防止背景可以滚动
    lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);

    // 创建一个对象作为背景，而不是使用图片
    lv_obj_t * bg = lv_obj_create(parent); // 创建背景对象
    // 设置背景对象的尺寸与父对象相同（填满整个父容器）
    lv_obj_set_size(bg, lv_obj_get_width(parent), lv_obj_get_height(parent));
    // 设置背景颜色为绿色（使用十六进制颜色值 0x00FF00）
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x00FF00), 0);
    // 设置背景完全不透明（100%不透明）
    lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, 0);
    // 移除背景对象的边框（保持简洁）
    lv_obj_set_style_border_width(bg, 0, 0);
    // 将背景对象移动到最底层，确保其他内容显示在上面
    lv_obj_move_background(bg);

    // === 左上：位置信息 ===
    lv_obj_t * loc_box = lv_obj_create(parent);                                 // 创建位置信息容器
    lv_obj_set_size(loc_box, 200, 180);                                         // 调整为宽200px，释放20px水平空间
    lv_obj_set_pos(loc_box, 20, 20);                                            // 设置容器位置（x=20, y=20）
    lv_obj_set_style_bg_color(loc_box, lv_color_white(), 0);                    // 设置容器背景色为白色
    lv_obj_set_style_border_width(loc_box, 0, 0);                               // 去除容器边框
    lv_obj_set_style_pad_all(loc_box, 15, 0);                                   // 设置容器内边距为15px
    lv_obj_clear_flag(loc_box, LV_OBJ_FLAG_SCROLLABLE);                         // 禁止容器内部滚动
    main_ui->label_loc = lv_label_create(loc_box);                              // 在容器内创建位置标签
    lv_label_set_text(main_ui->label_loc, "加载中...");                         // 设置标签初始文本
    lv_obj_set_style_text_font(main_ui->label_loc, &chinese_ziku, 0);           // 设置标签使用中文字体
    lv_obj_set_style_text_color(main_ui->label_loc, lv_color_hex(0x2E7D32), 0); // 设置文本颜色为深绿色
    lv_obj_set_style_text_align(main_ui->label_loc, LV_TEXT_ALIGN_CENTER, 0);   // 设置文本居中对齐
    lv_obj_align(main_ui->label_loc, LV_ALIGN_CENTER, 0, 0);                    // 将标签在容器内居中

    // 位置图标：在“广州”标签上方，水平居中
    lv_obj_t * img_loc = lv_img_create(loc_box);
    lv_img_set_src(img_loc, &Location);
    lv_obj_align_to(img_loc, main_ui->label_loc, LV_ALIGN_OUT_TOP_MID, 0, -6);

    // === 中上：时间 ===
    lv_obj_t * time_box = lv_obj_create(parent);              // 创建时间信息容器
    lv_obj_set_size(time_box, 180, 180);                      // 设置容器尺寸
    lv_obj_set_pos(time_box, 240, 20);                        // 整体左移20px，保持与左容器间距
    lv_obj_set_style_bg_color(time_box, lv_color_white(), 0); // 白色背景
    lv_obj_set_style_border_width(time_box, 0, 0);            // 无边框
    lv_obj_set_style_pad_all(time_box, 15, 0);                // 内边距
    lv_obj_clear_flag(time_box, LV_OBJ_FLAG_SCROLLABLE);      // 禁止滚动
    // 日期（上方，中文格式）
    main_ui->label_date = lv_label_create(time_box);                             // 创建日期标签
    lv_label_set_text(main_ui->label_date, "0000年00月00日");                    // 初始占位文本
    lv_obj_set_style_text_font(main_ui->label_date, &chinese_ziku, 0);           // 使用中文字体
    lv_obj_set_style_text_color(main_ui->label_date, lv_color_hex(0x2E7D32), 0); // 深绿色
    lv_obj_set_style_text_align(main_ui->label_date, LV_TEXT_ALIGN_CENTER, 0);   // 居中对齐
    // 时间（居中，HH:MM:SS）
    main_ui->label_time = lv_label_create(time_box);                                        // 创建时间标签
    lv_label_set_text(main_ui->label_time, "00:00:00");                                     // 初始占位文本
    lv_obj_set_style_text_font(main_ui->label_time, &lv_font_montserrat_20, 0);             // 字体
    lv_obj_set_style_text_color(main_ui->label_time, lv_color_hex(0x2E7D32), 0);            // 深绿色
    lv_obj_set_style_text_align(main_ui->label_time, LV_TEXT_ALIGN_CENTER, 0);              // 居中对齐
    lv_obj_align(main_ui->label_time, LV_ALIGN_CENTER, 0, 0);                               // 时间完全居中
    lv_obj_align_to(main_ui->label_date, main_ui->label_time, LV_ALIGN_OUT_TOP_MID, 0, -8); // 日期在时间上方

    // === 右上：天气数据===
    lv_obj_t * weather_box = lv_obj_create(parent);              // 创建天气信息总容器
    lv_obj_set_size(weather_box, 340, 180);                      // 设置尺寸
    lv_obj_set_pos(weather_box, 440, 20);                        // 左移20px，右侧留出20px屏幕边距（800-440-340=20）
    lv_obj_set_style_bg_color(weather_box, lv_color_white(), 0); // 白色背景
    lv_obj_set_style_border_width(weather_box, 0, 0);            // 无边框
    lv_obj_set_style_pad_all(weather_box, 10, 0);                // 内边距
    lv_obj_clear_flag(weather_box, LV_OBJ_FLAG_SCROLLABLE);      // 禁止滚动

    // 左侧：天气图标（根据天气动态切换）
    main_ui->img_weather = lv_img_create(weather_box);
    lv_obj_align(main_ui->img_weather, LV_ALIGN_LEFT_MID, 12, 0);
    lv_img_set_src(main_ui->img_weather, &duoyun); // 初始默认显示多云

    // 右侧：2x2 卡片区域（放置4个数据卡片）
    lv_obj_t * cards = lv_obj_create(weather_box);    // 创建卡片容器
    lv_obj_set_size(cards, 250, 180);                 // 设置尺寸
    lv_obj_set_style_bg_opa(cards, LV_OPA_TRANSP, 0); // 设置背景完全透明
    lv_obj_set_style_border_width(cards, 0, 0);       // 无边框
    lv_obj_clear_flag(cards, LV_OBJ_FLAG_SCROLLABLE); // 禁止滚动
    lv_obj_set_pos(cards, 60, 0);                     // 设置位置（相对于天气容器）

    // 统一卡片风格（定义颜色变量便于维护）
    lv_color_t card_bg     = lv_color_hex(0xE8F5E9); // 淡绿色背景
    lv_color_t title_color = lv_color_hex(0x2E7D32); // 深绿标题

    // 卡片1：天气状况
    lv_obj_t * card_weather = lv_obj_create(cards);             // 创建天气状况卡片
    lv_obj_set_size(card_weather, 110, 68);                     // 设置卡片尺寸
    lv_obj_set_pos(card_weather, 0, 0);                         // 设置位置（第一行第一列）
    lv_obj_set_style_bg_color(card_weather, card_bg, 0);        // 设置背景色
    lv_obj_set_style_border_width(card_weather, 0, 0);          // 无边框
    lv_obj_set_style_radius(card_weather, 12, 0);               // 设置圆角半径12px
    lv_obj_set_style_pad_all(card_weather, 10, 0);              // 设置内边距
    lv_obj_clear_flag(card_weather, LV_OBJ_FLAG_SCROLLABLE);    // 禁止滚动
    lv_obj_t * title_weather = lv_label_create(card_weather);   // 创建标题标签
    lv_label_set_text(title_weather, "天气状况");               // 设置标题文本
    lv_obj_set_style_text_color(title_weather, title_color, 0); // 设置标题颜色
    lv_obj_set_style_text_font(title_weather, &chinese_ziku, 0);
    lv_obj_set_style_text_align(title_weather, LV_TEXT_ALIGN_CENTER, 0); // 居中对齐
    lv_obj_align(title_weather, LV_ALIGN_TOP_MID, 0, 0);                 // 对齐到卡片顶部中间
    main_ui->label_weather = lv_label_create(card_weather);              // 创建数据标签
    lv_label_set_text(main_ui->label_weather, "加载中...");              // 初始文本
    lv_obj_set_style_text_font(main_ui->label_weather, &chinese_ziku, 0);
    lv_obj_set_style_text_color(main_ui->label_weather, lv_color_hex(0x000000), 0); // 黑色数据
    lv_obj_set_style_text_align(main_ui->label_weather, LV_TEXT_ALIGN_CENTER, 0);   // 居中对齐
    lv_obj_align(main_ui->label_weather, LV_ALIGN_BOTTOM_MID, 0, 0);                // 对齐到卡片底部中间

    // 卡片2：空气湿度（结构类似卡片1）
    lv_obj_t * card_hum = lv_obj_create(cards);
    lv_obj_set_size(card_hum, 110, 68);
    lv_obj_set_pos(card_hum, 120, 0); // 位置：第一行第二列
    lv_obj_set_style_bg_color(card_hum, card_bg, 0);
    lv_obj_set_style_border_width(card_hum, 0, 0);
    lv_obj_set_style_radius(card_hum, 12, 0);
    lv_obj_set_style_pad_all(card_hum, 10, 0);
    lv_obj_clear_flag(card_hum, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t * title_hum = lv_label_create(card_hum);
    lv_label_set_text(title_hum, "空气湿度");
    lv_obj_set_style_text_color(title_hum, title_color, 0);
    lv_obj_set_style_text_font(title_hum, &chinese_ziku, 0);
    lv_obj_set_style_text_align(title_hum, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title_hum, LV_ALIGN_TOP_MID, 0, 0);
    main_ui->label_humidity = lv_label_create(card_hum);
    lv_label_set_text(main_ui->label_humidity, "--%"); // 初始占位符
    lv_obj_set_style_text_font(main_ui->label_humidity, &chinese_ziku, 0);
    lv_obj_set_style_text_color(main_ui->label_humidity, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_align(main_ui->label_humidity, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(main_ui->label_humidity, LV_ALIGN_BOTTOM_MID, 0, 0);

    // 卡片3：当前温度（结构类似卡片1）
    lv_obj_t * card_temp = lv_obj_create(cards);
    lv_obj_set_size(card_temp, 110, 68);
    lv_obj_set_pos(card_temp, 0, 70); // 位置：第二行第一列
    lv_obj_set_style_bg_color(card_temp, card_bg, 0);
    lv_obj_set_style_border_width(card_temp, 0, 0);
    lv_obj_set_style_radius(card_temp, 12, 0);
    lv_obj_set_style_pad_all(card_temp, 10, 0);
    lv_obj_clear_flag(card_temp, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t * title_temp = lv_label_create(card_temp);
    lv_label_set_text(title_temp, "当前温度");
    lv_obj_set_style_text_color(title_temp, title_color, 0);
    lv_obj_set_style_text_font(title_temp, &chinese_ziku, 0);
    lv_obj_set_style_text_align(title_temp, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title_temp, LV_ALIGN_TOP_MID, 0, 0);
    main_ui->label_temp = lv_label_create(card_temp);
    lv_label_set_text(main_ui->label_temp, "--°C"); // 初始占位符，带单位
    lv_obj_set_style_text_font(main_ui->label_temp, &chinese_ziku, 0);
    lv_obj_set_style_text_color(main_ui->label_temp, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_align(main_ui->label_temp, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(main_ui->label_temp, LV_ALIGN_BOTTOM_MID, 0, 0);

    // 卡片4：PM2.5（结构类似卡片1）
    lv_obj_t * card_pm25 = lv_obj_create(cards);
    lv_obj_set_size(card_pm25, 110, 68);
    lv_obj_set_pos(card_pm25, 120, 70); // 位置：第二行第二列
    lv_obj_set_style_bg_color(card_pm25, card_bg, 0);
    lv_obj_set_style_border_width(card_pm25, 0, 0);
    lv_obj_set_style_radius(card_pm25, 12, 0);
    lv_obj_set_style_pad_all(card_pm25, 10, 0);
    lv_obj_clear_flag(card_pm25, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t * title_pm = lv_label_create(card_pm25);
    lv_label_set_text(title_pm, "PM2.5"); // 标题为英文/数字
    lv_obj_set_style_text_color(title_pm, title_color, 0);
    lv_obj_set_style_text_font(title_pm, &chinese_ziku, 0);
    lv_obj_set_style_text_align(title_pm, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title_pm, LV_ALIGN_TOP_MID, 0, 0);
    main_ui->label_pm25 = lv_label_create(card_pm25);
    lv_label_set_text(main_ui->label_pm25, "--"); // 初始占位符
    lv_obj_set_style_text_font(main_ui->label_pm25, &chinese_ziku, 0);
    lv_obj_set_style_text_color(main_ui->label_pm25, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_align(main_ui->label_pm25, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(main_ui->label_pm25, LV_ALIGN_BOTTOM_MID, 0, 0);

    // 创建右下角广告轮播
    main_ui->img_advertise = lv_img_create(parent);
    lv_obj_set_style_bg_color(main_ui->img_advertise, lv_color_hex(0xDDDDDD), 0); // 设置灰色背景（占位）
    lv_obj_set_size(main_ui->img_advertise, 440, 220);                            // 设置尺寸
    lv_obj_set_pos(main_ui->img_advertise, 340, 220);                             // 设置位置
    // 初始化链表与轮播定时器（使用 Advertisement1/2/3）
    init_advertise_carousel();

    // 左下方长方形灯光开关
    lv_obj_t * rect1 = lv_obj_create(parent);
    lv_obj_set_size(rect1, 300, 100);                                // 设置尺寸：宽200px，高80px
    lv_obj_set_pos(rect1, 20, 220);                                  // 设置位置：x=50, y=50
    lv_obj_set_style_bg_color(rect1, lv_color_hex(0x2E7D32), 0);     // 设置背景颜色：深绿色
    lv_obj_set_style_bg_opa(rect1, LV_OPA_COVER, 0);                 // 设置背景不透明度：完全不透明
    lv_obj_set_style_radius(rect1, 12, 0);                           // 设置圆角半径：12px（四个角都圆滑）
    lv_obj_set_style_border_width(rect1, 1, 0);                      // 设置边框宽度：1px
    lv_obj_set_style_border_color(rect1, lv_color_hex(0x1B5E20), 0); // 边框颜色：更深的绿色
    lv_obj_set_style_pad_all(rect1, 15, 0);                          // 设置内边距：15px
    lv_obj_clear_flag(rect1, LV_OBJ_FLAG_SCROLLABLE);                // 禁止容器内部滚动
    // 在rect1内创建文本标签
    lv_obj_t * label_rect1 = lv_label_create(rect1);               // 在容器内创建位置标签
    lv_label_set_text(label_rect1, "灯光控制");                    // 设置标签
    lv_obj_set_style_text_font(label_rect1, &chinese_ziku, 0);     // 设置字体
    lv_obj_set_style_text_color(label_rect1, lv_color_white(), 0); // 文字颜色：白色
    lv_obj_center(label_rect1);                                    // 居中
    // 在第一个长方形内创建开关按钮
    lv_obj_t * switch_obj = lv_switch_create(rect1);
    lv_obj_set_size(switch_obj, 50, 25);                                         // 设置开关尺寸
    lv_obj_set_style_bg_color(switch_obj, lv_color_hex(0xE0E0E0), LV_PART_MAIN); // 关闭状态背景色：浅灰色
    lv_obj_set_style_bg_color(switch_obj, lv_color_hex(0x4CAF50),
                              LV_PART_MAIN | LV_STATE_CHECKED);                         // 开启状态背景色：亮绿色
    lv_obj_set_style_bg_opa(switch_obj, LV_OPA_COVER, LV_PART_MAIN);                    // 背景不透明
    lv_obj_set_style_radius(switch_obj, LV_RADIUS_CIRCLE, LV_PART_MAIN);                // 圆形滑块
    lv_obj_align(switch_obj, LV_ALIGN_RIGHT_MID, 0, 0);                                 // 右对齐居中
    lv_obj_add_event_cb(switch_obj, led_switch_callback, LV_EVENT_VALUE_CHANGED, NULL); // 定义处理事件
    // 第二个长方形：本身就是按钮
    lv_obj_t * rect2 = lv_btn_create(parent);                                   // 直接创建为按钮对象
    lv_obj_set_size(rect2, 300, 100);                                           // 设置尺寸：宽200px，高60px
    lv_obj_set_pos(rect2, 20, 340);                                             // 设置位置：x=50, y=150（在第一个下方）
    lv_obj_set_style_radius(rect2, 12, 0);                                      // 设置圆角半径：12px（四个角都圆滑）
    lv_obj_set_style_bg_color(rect2, lv_color_hex(0x2E7D32), 0);                // 默认状态背景色：深绿色
    lv_obj_set_style_bg_color(rect2, lv_color_hex(0x1B5E20), LV_STATE_PRESSED); // 按下状态背景色：更深的绿色
    lv_obj_set_style_border_width(rect2, 0, 0);                                 // 移除边框
    lv_obj_set_style_shadow_width(rect2, 8, 0);                                 // 添加阴影宽度
    lv_obj_set_style_shadow_opa(rect2, LV_OPA_40, 0);                           // 阴影不透明度：40%
    lv_obj_set_style_shadow_color(rect2, lv_color_hex(0x1B5E20), 0);            // 阴影颜色：深绿色

    // 为第二个长方形按钮添加文字
    lv_obj_t * rect2_label = lv_label_create(rect2);
    lv_label_set_text(rect2_label, "大棚监控");                    // 设置按钮文字
    lv_obj_set_style_text_color(rect2_label, lv_color_white(), 0); // 文字颜色：白色
    lv_obj_set_style_text_font(rect2_label, &chinese_ziku, 0);     // 设置字体
    lv_obj_center(rect2_label);                                    // 文字居中

    lv_obj_add_event_cb(rect2, goto_gh_screen, LV_EVENT_CLICKED, NULL);
}

// === 启动UI定时器的函数 ===
void start_ui_timers(void)
{
    // 创建时间更新定时器 (每1秒执行一次回调函数)
    lv_timer_create(update_time_timer_cb, 1000, NULL);

    // 创建天气更新定时器 (每30秒钟执行一次回调函数)
    lv_timer_create(weather_update_timer_cb, 30000, NULL);

    // 立即执行一次天气更新（避免初始10秒的空白）
    weather_update_timer_cb(NULL);

    // 启动时进行一次简单HTTP校时（尝试同步网络时间）
    time_t t_utc = simple_get_http_time(); // 调用时间服务函数获取UTC时间
    set_http_time_sync_base(t_utc);

    // 创建服务器命令轮询定时器 (每200ms检查一次)
    lv_timer_create(server_command_poll_cb, 200, NULL);
}

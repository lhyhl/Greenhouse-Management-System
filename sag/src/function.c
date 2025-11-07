#include "../lvgl/lvgl.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "inc/function.h"
#include "inc/ui_main_screen.h"
#include "inc/weather_service.h"
#include "inc/time_service.h"
#include <time.h>
#include "inc/greenhouse_screen.h"
#include "inc/net_client.h"
#include "inc/gh_model.h"
#include <errno.h>
#define TEST_MAGIC 'x'

#define LED1 _IO(TEST_MAGIC, 0) // 定义 LED1 的 ioctl 命令码
#define LED2 _IO(TEST_MAGIC, 1) // 定义 LED2 的 ioctl 命令码
#define LED3 _IO(TEST_MAGIC, 2) // 定义 LED3 的 ioctl 命令码
#define LED4 _IO(TEST_MAGIC, 3) // 定义 LED4 的 ioctl 命令码

#define LED_ON 0  // 设备层约定：参数 0 表示灯亮
#define LED_OFF 1 // 设备层约定：参数 1 表示灯灭
// 开关状态改变的事件回调函数（供其他模块调用）
void Open_Close_led(lv_event_t * e) // LVGL 事件回调：处理开关的开/关并操作设备
{
    int fd = open("/dev/Led", O_RDWR);   // 尝试以读写方式打开 LED 设备节点
    if(fd < 0) {                         // 若读写打开失败（权限或驱动限制）
        fd = open("/dev/Led", O_WRONLY); // 回退为只写方式打开
    }
    lv_event_code_t code = lv_event_get_code(e);   // 读取触发的事件类型（值变化等）
    lv_obj_t * obj       = lv_event_get_target(e); // 获取触发事件的控件对象（开关）

    if(code == LV_EVENT_VALUE_CHANGED) { // 仅当控件值改变时处理（开关切换）
        // 获取开关当前状态
        bool is_on = lv_obj_has_state(obj, LV_STATE_CHECKED); // 检查是否为选中（ON）状态

        if(is_on) {                 // 如果开关打开
            printf("开关已打开\n"); // 打印调试输出
            // 开关打开时的操作
            if(fd >= 0) {                                                      // 设备文件打开成功
                if(ioctl(fd, LED1, LED_ON) < 0) perror("ioctl LED1 开启失败"); // 发送 LED1 亮命令
                if(ioctl(fd, LED2, LED_ON) < 0) perror("ioctl LED2 开启失败"); // 发送 LED2 亮命令
                if(ioctl(fd, LED3, LED_ON) < 0) perror("ioctl LED3 开启失败"); // 发送 LED3 亮命令
                if(ioctl(fd, LED4, LED_ON) < 0) perror("ioctl LED4 开启失败"); // 发送 LED4 亮命令
            } else {                                                           // 设备文件打开失败
                perror("打开 /dev/Led 失败");                                  // 打印错误原因（errno）
            }
        } else {                    // 如果开关关闭
            printf("开关已关闭\n"); // 打印调试输出
            // 开关关闭时的操作
            if(fd >= 0) {                                                       // 设备文件打开成功
                if(ioctl(fd, LED1, LED_OFF) < 0) perror("ioctl LED1 关闭失败"); // 发送 LED1 灭命令
                if(ioctl(fd, LED2, LED_OFF) < 0) perror("ioctl LED2 关闭失败"); // 发送 LED2 灭命令
                if(ioctl(fd, LED3, LED_OFF) < 0) perror("ioctl LED3 关闭失败"); // 发送 LED3 灭命令
                if(ioctl(fd, LED4, LED_OFF) < 0) perror("ioctl LED4 关闭失败"); // 发送 LED4 灭命令
            } else {                                                            // 设备文件打开失败
                perror("打开 /dev/Led 失败");                                   // 打印错误原因（errno）
            }
        }
    }
    if(fd >= 0) close(fd); // 若设备已成功打开，关闭文件描述符以释放资源
}

// ============ 新增：按索引/当前棚/全部的补光灯控制 ============
static int open_led_dev(void)
{
    int fd = open("/dev/Led", O_RDWR);
    if(fd < 0) fd = open("/dev/Led", O_WRONLY);
    return fd;
}

static int led_cmd_by_index(int index)
{
    // 使用switch-case进行索引映射
    switch(index) {
        case 0: return LED1;
        case 1: return LED2;
        case 2: return LED3;
        case 3: return LED4;
        default: return -1;
    }
}
// 控制指定索引LED灯
void control_light_index(int index, bool on)
{
    int fd = open_led_dev();
    if(fd < 0) {
        perror("打开 /dev/Led 失败");
        return;
    }
    int cmd = led_cmd_by_index(index);
    // 如果获取到有效的命令字
    if(cmd != -1) {
        if(ioctl(fd, cmd, on ? LED_ON : LED_OFF) < 0) perror("ioctl LED 控制失败");
    }
    close(fd);
}
//// 控制当前选中的LED灯
void control_light_for_current(bool on)
{
    // 获取当前选中模型的索引
    int idx = gh_model_current_index();
    // 使用control_light_index函数控制指定LED
    control_light_index(idx, on);
}
// 同时控制所有4个LED灯
void control_light_all(bool on)
{
    int fd = open_led_dev();
    if(fd < 0) {
        perror("打开 /dev/Led 失败");
        return;
    }
    (void)ioctl(fd, LED1, on ? LED_ON : LED_OFF);
    (void)ioctl(fd, LED2, on ? LED_ON : LED_OFF);
    (void)ioctl(fd, LED3, on ? LED_ON : LED_OFF);
    (void)ioctl(fd, LED4, on ? LED_ON : LED_OFF);
    close(fd);
}

// ============ 时间/天气回调（从 main_screen.c 迁移） ============ // 说明：以下为定时器相关回调，用于更新时间与天气

// HTTP 时间同步基准（UTC）与同步时刻的系统 tick（用于精确计时）
static time_t g_http_time_utc_base  = 0; // 保存最近一次从 HTTP 获取的 UTC 基准时间
static uint32_t g_http_sync_tick_ms = 0; // 保存基准时间对应的 LVGL 毫秒计数，用于增量计算

void set_http_time_sync_base(time_t t_utc)
{                                                                        // 设置 HTTP 时间同步基准（若有效）
    if(t_utc > 0) {                                                      // 正常获取到 UTC 时间
        g_http_time_utc_base = t_utc;                                    // 记录基准时间
        g_http_sync_tick_ms  = lv_tick_get();                            // 记录设置时刻的 LVGL tick（毫秒）
        printf("[FUNCTION][INFO] HTTP time synced: %ld\n", (long)t_utc); // 打印同步成功日志
    } else {                                                             // 未获取到有效时间
        printf("[FUNCTION][WARN] HTTP time sync failed.\n");             // 打印同步失败警告
    }
}

void update_time_timer_cb(lv_timer_t * timer) // 定时器回调：更新主界面与大棚界面的时间显示
{
    LV_UNUSED(timer);   // 未使用 timer 参数，避免编译器警告
    time_t now;         // 当前时间（秒）
    struct tm timeinfo; // 本地时间结构体（分解为 年/月/日/时/分/秒）

    if(g_http_time_utc_base > 0) {                                                // 若存在 HTTP 同步的基准时间
        uint32_t elapsed_ms = lv_tick_get() - g_http_sync_tick_ms;                // 计算基准设置后的毫秒增量
        now                 = g_http_time_utc_base + (time_t)(elapsed_ms / 1000); // 基于增量推算当前 UTC 时间
    } else {                                                                      // 否则使用系统本地时间
        time(&now);                                                               // 获取系统当前时间（秒）
    }

    setenv("TZ", "CST-8", 1);     // 设置时区为中国标准时间（UTC+8）
    tzset();                      // 使时区设置生效
    localtime_r(&now, &timeinfo); // 将时间转换为本地时间结构体（线程安全）

    lv_label_set_text_fmt(main_ui->label_time, "%02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min,
                          timeinfo.tm_sec); // 更新主界面时间
    lv_label_set_text_fmt(main_ui->label_date, "%04d年%02d月%02d日", timeinfo.tm_year + 1900, timeinfo.tm_mon + 1,
                          timeinfo.tm_mday); // 更新主界面日期

    // 同步更新大棚界面顶部时间（若已创建）
    if(gh_ui.label_time) { // 若大棚界面的时间标签已存在
        lv_label_set_text_fmt(gh_ui.label_time, "%02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min,
                              timeinfo.tm_sec); // 更新大棚界面时间
    }
}

void weather_update_timer_cb(lv_timer_t * timer) // 定时器回调：获取天气并更新 UI，同时上报到服务器
{
    LV_UNUSED(timer);                                             // 未使用 timer 参数，避免编译器警告
    printf("[FUNCTION]Weather update timer triggered.\n"); // 打印触发日志，便于调试

    weather_info_t current_weather;                    // 天气信息结构体（城市、描述、温度、湿度等）
    if(get_guangzhou_weather(&current_weather) == 0) { // 从心知天气获取广州天气成功
        update_weather_ui(&current_weather);           // 更新主界面的天气显示内容
        /* 发送天气数据到服务器 */
        client_send_weather(&current_weather); // 通过客户端将天气数据上报到服务器

        char pm25_buf[12] = {0}; // PM2.5 文本缓冲区（最多 11 字符 + 终止符）
        const char * city =
            current_weather.city[0] ? current_weather.city : "guangzhou"; // 城市名：优先使用返回值，否则默认广州
        if(get_pm25_value(city, pm25_buf, sizeof(pm25_buf)) == 0) {       // 获取 PM2.5 成功
            lv_label_set_text(main_ui->label_pm25, pm25_buf);             // 更新 PM2.5 显示
        } else {                                                          // 获取 PM2.5 失败
            lv_label_set_text(main_ui->label_pm25, "--");                 // 显示占位符
        }

        printf("[FUNCTION][INFO] UI: city=%s, text=%s, temp=%s°C, hum=%s%%, pm25=%s\n",
               current_weather.city,                                                // 城市名称
               current_weather.weather_text,                                        // 天气文本描述
               current_weather.temperature,                                         // 温度（字符串）
               current_weather.humidity,                                            // 空气湿度（字符串）
               lv_label_get_text(main_ui->label_pm25));                             // 当前 UI 显示的 PM2.5 文本
    } else {                                                                        // 天气获取失败
        printf("[FUNCTION][WARN] Failed to fetch weather data, UI not updated.\n"); // 打印警告日志
        lv_label_set_text(main_ui->label_weather, "获取失败");                      // 天气文本设置为失败
        lv_label_set_text(main_ui->label_loc, "位置未知");                          // 位置文本设置为未知
        lv_label_set_text(main_ui->label_temp, "--°C");                             // 温度占位
        lv_label_set_text(main_ui->label_humidity, "--%");                          // 湿度占位
    }
}
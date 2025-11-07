#include "../../lvgl/lvgl.h"
#include <time.h>
#include <stdio.h> // 包含标准输入输出库
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

void Open_Close_led(lv_event_t * e);

// 新增：补光灯控制（按索引/当前棚/全部）
void control_light_index(int index, bool on);
void control_light_for_current(bool on);
void control_light_all(bool on);

// 从 main_screen.c 迁移的定时器回调声明
void update_time_timer_cb(lv_timer_t * timer);
void weather_update_timer_cb(lv_timer_t * timer);

// 设置HTTP时间同步基准（供启动时初始化使用）
void set_http_time_sync_base(time_t t_utc);
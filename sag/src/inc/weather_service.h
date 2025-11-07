/* 文件: inc/weather_service.h */

#ifndef INC_WEATHER_SERVICE_H_
#define INC_WEATHER_SERVICE_H_

#include <stddef.h>

// 定义天气信息的数据结构（对齐 weather_app/src/weather.h）
typedef struct {
    char city[32];        // 始终会是 "广州"
    char weather_text[64];
    char temperature[8];
    char humidity[8];
} weather_info_t;

/**
 * @brief 获取广州的天气信息（与 weather_app 保持一致）。
 *
 * @param weather_data 用于存储获取到的天气信息的结构体指针
 * @return int 0 表示成功，-1 表示失败
 */
int get_guangzhou_weather(weather_info_t *weather_data);

// 新增：获取指定地点 PM2.5 值（字符串，单位值，不带单位）
int get_pm25_value(const char *location, char *pm25_buf, size_t buf_size);

#endif // INC_WEATHER_SERVICE_H_

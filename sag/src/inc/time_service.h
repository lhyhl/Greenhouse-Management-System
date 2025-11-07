/* 文件: src/inc/time_service.h */

#ifndef INC_TIME_SERVICE_H_
#define INC_TIME_SERVICE_H_

#include <time.h>

/**
 * 简单HTTP时间获取：解析响应头中的 Date 字段为UTC时间戳。
 * 成功返回UTC秒，失败返回0。
 */
time_t simple_get_http_time(void);

#endif // INC_TIME_SERVICE_H_
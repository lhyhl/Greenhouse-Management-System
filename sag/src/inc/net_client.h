/* 文件: src/inc/net_client.h */
#ifndef INC_NET_CLIENT_H_
#define INC_NET_CLIENT_H_

#include <stdint.h>
#include <stdbool.h>
#include "weather_service.h"

/** 初始化客户端，使用提供的主机与端口（可为 NULL/0） */
void client_init(const char *host, uint16_t port);
/** 读取环境变量 SERVER_HOST/SERVER_PORT 并初始化；若无则使用默认 */
void client_init_env(void);
/** 发送原始 JSON 文本（末尾自动追加换行） */
void client_send_json(const char *json_str);
/** 发送天气数据到服务器 */
void client_send_weather(const weather_info_t *info);
/** 发送系统开关状态（补光/灌溉/通风） */
void client_send_system_state(int greenhouse_index, const char *subsystem, bool on);
/** 发送当前大棚的环境与设备指标 */
void client_send_metrics(int greenhouse_index,
                         int soil_moisture,
                         int co2_ppm,
                         int light_lux,
                         int temp_c,
                         int humidity);
/** 关闭连接（可选） */
void client_close(void);

/** 非阻塞轮询接收服务器命令（按行解析） */
void client_poll_commands(void);

#endif // INC_NET_CLIENT_H_
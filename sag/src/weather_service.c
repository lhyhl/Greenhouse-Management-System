/* 文件: src/weather_service.c */
/*
 * 模块说明：
 * - 通过心知天气（Seniverse）HTTP API 获取当前天气与 PM2.5 数据。
 * - 为了保持示例代码的简单易懂，采用“直连 TCP + 手写 HTTP 报文”的方式：
 *   1) 使用 IPv4/TCP 建立连接；
 *   2) 构造最基本的 HTTP 请求文本；
 *   3) 读取完整响应后，按 "\r\n\r\n" 分隔头部与正文；
 *   4) 使用 cJSON 解析 JSON 字段并填充到输出结构或缓冲区。
 * - 错误处理：尽量打印可读的错误信息并返回失败码，便于上层判断是否重试。
 */

#include <stdio.h>      // 标准输入输出库
#include <stdlib.h>     // 标准库：内存/转换等
#include <string.h>     // 字符串处理函数库
#include <unistd.h>     // 系统调用（close/read/write 等）
#include <arpa/inet.h>  // IP/端口转换 inet_addr/htons
#include <netdb.h>      // 域名解析（gethostbyname）
#include <sys/socket.h> // socket/连接/收发
#include <netinet/in.h> // IPv4 地址结构体

#include "inc/weather_service.h" // 天气服务接口头文件
#include "inc/cJSON.h"           // cJSON 解析库头文件

// --- 内部辅助函数（按 weather_app 逻辑实现） ---
/*
 * 连接到指定主机与端口（明文 HTTP）：
 * - 通过 gethostbyname 解析主机名为 IPv4 地址；
 * - 使用 socket + connect 建立 TCP 会话；
 * - 成功返回可用的 sockfd（>=0），失败返回 -1。
 */
static int connect_to_server(const char * hostname, const char * port)
{                                                  // 解析主机并建立 TCP 连接
    struct hostent * he = gethostbyname(hostname); // DNS 解析主机名
    if(he == NULL) {                               // 解析失败
        perror("DNS查询失败");                     // 打印错误
        return -1;                                 // 返回失败
    }
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);                      // 创建 TCP 套接字
    if(sockfd < 0) return -1;                                          // 创建失败返回 -1
    struct sockaddr_in addr;                                           // 服务器地址结构
    memset(&addr, 0, sizeof(addr));                                    // 清零结构体
    addr.sin_family = AF_INET;                                         // IPv4 协议族
    addr.sin_addr   = *(struct in_addr *)((he->h_addr_list)[0]);       // 取首个 IPv4 地址
    addr.sin_port   = htons(atoi(port));                               // 端口转网络字节序
    if(connect(sockfd, (struct sockaddr *)&addr, sizeof(addr)) != 0) { // 发起连接
        perror("连接服务器失败");                                      // 连接失败提示
        close(sockfd);                                                 // 关闭套接字
        return -1;                                                     // 返回失败
    }
    return sockfd; // 返回已连接的套接字
}

static char * send_http_request(const char * hostname, const char * port, const char * request)
{ // 发送 HTTP 请求并收集完整响应
    /*
     * 发送原始 HTTP 请求并收集完整响应：
     * - request 是完整的请求文本（包含首行与必要头部）。
     * - read 循环将所有收到的数据累积到 response（调用者负责释放）。
     */
    int sockfd = connect_to_server(hostname, port); // 建立连接
    if(sockfd < 0) return NULL;                     // 失败返回 NULL

    if(write(sockfd, request, strlen(request)) < 0) { // 发送请求文本
        perror("发送HTTP请求失败");                   // 发送失败提示
        close(sockfd);                                // 关闭连接
        return NULL;                                  // 返回 NULL
    }

    char buffer[4096] = {0};  // 临时接收缓冲
    char * response   = NULL; // 累积响应指针
    size_t total_size = 0;    // 当前累积长度
    ssize_t n;                // 每次读取的字节数

    while((n = read(sockfd, buffer, sizeof(buffer) - 1)) > 0) {              // 循环读取直到服务器关闭连接
        buffer[n]           = '\0';                                          // 以字符串处理
        char * new_response = realloc(response, total_size + (size_t)n + 1); // 扩容
        if(new_response == NULL) {                                           // 扩容失败
            perror("内存分配失败");                                          // 打印错误
            free(response);                                                  // 释放已有数据
            close(sockfd);                                                   // 关闭连接
            return NULL;                                                     // 返回 NULL
        }
        response = new_response;                          // 更新指针
        memcpy(response + total_size, buffer, (size_t)n); // 追加新数据
        total_size += (size_t)n;                          // 增加长度
        response[total_size] = '\0';                      // 末尾加终止符
    }

    close(sockfd);   // 关闭连接
    return response; // 返回完整响应字符串
}

// --- 对外接口：获取广州天气 ---
/*
 * 获取广州的“当前天气”数据并填充到 weather_info_t：
 * - 使用 HTTP/1.0，避免 chunked 传输以简化正文提取；
 * - 解析字段：城市名（location.name）、天气文本（now.text）、温度（now.temperature）、湿度（now.humidity）。
 * - 字段缺失时填充默认值，以保障调用方能显示。
 */
int get_guangzhou_weather(weather_info_t * weather_data)
{                                       // 获取广州当前天气并填充到结构体
    if(weather_data == NULL) return -1; // 参数检查

    const char * hostname = "api.seniverse.com"; // 心知天气域名
    const char * port     = "80";                // 明文 HTTP 端口
    const char * api_key  = "xxxxxxxxxx";        // 心知天气API密钥（与 weather_app 保持一致）

    char request[512]; // 请求缓冲
    // 使用 HTTP/1.0 可避免服务器使用 chunked 传输，便于直接解析
    snprintf(request, sizeof(request), // 构造请求
             "GET /v3/weather/now.json?key=%s&location=guangzhou&language=zh-Hans&unit=c HTTP/1.0\r\n"
             "Host: %s\r\n"
             "Accept: application/json\r\n"
             "User-Agent: sag-lvgl/1.0\r\n"
             "Connection: close\r\n\r\n",
             api_key, hostname);

    char * response = send_http_request(hostname, port, request); // 发送请求并得到响应
    if(response == NULL) {                                        // 失败处理
        printf("无法获取响应\n");                                 // 打印提示
        return -1;                                                // 返回失败
    }

    char * json_start = strstr(response, "\r\n\r\n"); // 分离响应头与正文的分隔符
    if(json_start == NULL) {                          // 未找到分隔符
        printf("无法找到JSON数据\n");                 // 打印提示
        free(response);                               // 释放内存
        return -1;                                    // 返回失败
    }
    json_start += 4; // 跳过分隔符，定位到正文起始

    cJSON * json = cJSON_Parse(json_start);                   // 解析 JSON 正文
    if(json == NULL) {                                        // 解析失败
        const char * error_ptr = cJSON_GetErrorPtr();         // 获取错误位置
        if(error_ptr != NULL) {                               // 若可用
            fprintf(stderr, "JSON解析错误: %s\n", error_ptr); // 打印错误
        }
        free(response); // 释放响应
        return -1;      // 返回失败
    }

    cJSON * results = cJSON_GetObjectItem(json, "results");                              // 取 results 数组
    if(results == NULL || !cJSON_IsArray(results) || cJSON_GetArraySize(results) == 0) { // 校验数组
        printf("无法找到results字段\n");                                                 // 提示
        cJSON_Delete(json);                                                              // 释放 JSON
        free(response);                                                                  // 释放响应
        return -1;                                                                       // 返回失败
    }

    cJSON * result   = cJSON_GetArrayItem(results, 0);          // 取第一个结果
    cJSON * location = cJSON_GetObjectItem(result, "location"); // 取 location
    cJSON * now      = cJSON_GetObjectItem(result, "now");      // 取 now

    if(location && now) {                                                                   // 两者都存在
        cJSON * city = cJSON_GetObjectItem(location, "name");                               // 城市名
        if(city && cJSON_IsString(city)) {                                                  // 字符串城市
            strncpy(weather_data->city, city->valuestring, sizeof(weather_data->city) - 1); // 拷贝
            weather_data->city[sizeof(weather_data->city) - 1] = '\0';                      // 终止符
        } else {                                                                            // 缺失则默认广州
            strncpy(weather_data->city, "广州", sizeof(weather_data->city) - 1);            // 默认
            weather_data->city[sizeof(weather_data->city) - 1] = '\0';                      // 终止符
        }

        cJSON * text = cJSON_GetObjectItem(now, "text"); // 天气文本
        if(text && cJSON_IsString(text)) {               // 字符串文本
            strncpy(weather_data->weather_text, text->valuestring, sizeof(weather_data->weather_text) - 1); // 拷贝
            weather_data->weather_text[sizeof(weather_data->weather_text) - 1] = '\0';                      // 终止符
        } else {                                                                                 // 缺失则默认未知
            strncpy(weather_data->weather_text, "未知", sizeof(weather_data->weather_text) - 1); // 默认
            weather_data->weather_text[sizeof(weather_data->weather_text) - 1] = '\0';           // 终止符
        }

        cJSON * temperature = cJSON_GetObjectItem(now, "temperature"); // 温度字段
        if(temperature && cJSON_IsString(temperature)) {               // 字符串温度
            strncpy(weather_data->temperature, temperature->valuestring, sizeof(weather_data->temperature) - 1); // 拷贝
        } else if(temperature && cJSON_IsNumber(temperature)) { // 数值温度
            snprintf(weather_data->temperature, sizeof(weather_data->temperature), "%d",
                     temperature->valueint);                                                  // 转字符串
        } else {                                                                              // 缺失则 N/A
            strncpy(weather_data->temperature, "N/A", sizeof(weather_data->temperature) - 1); // 默认
        }
        weather_data->temperature[sizeof(weather_data->temperature) - 1] = '\0'; // 终止符

        cJSON * humidity = cJSON_GetObjectItem(now, "humidity");                                        // 湿度字段
        if(humidity && cJSON_IsString(humidity)) {                                                      // 字符串湿度
            strncpy(weather_data->humidity, humidity->valuestring, sizeof(weather_data->humidity) - 1); // 拷贝
        } else if(humidity && cJSON_IsNumber(humidity)) {                                               // 数值湿度
            snprintf(weather_data->humidity, sizeof(weather_data->humidity), "%d", humidity->valueint); // 转字符串
        } else {                                                                                        // 缺失则 N/A
            strncpy(weather_data->humidity, "N/A", sizeof(weather_data->humidity) - 1);                 // 默认
        }
        weather_data->humidity[sizeof(weather_data->humidity) - 1] = '\0'; // 终止符

        printf("[WEATHER_SERVICE][INFO] city=%s, text=%s, temp=%s, hum=%s\n", // 调试日志
               weather_data->city, weather_data->weather_text, weather_data->temperature, weather_data->humidity);
    } else {                                                                                 // 字段缺失的回退
        printf("无法找到location或now字段\n");                                               // 提示
        strncpy(weather_data->city, "广州", sizeof(weather_data->city) - 1);                 // 默认城市
        weather_data->city[sizeof(weather_data->city) - 1] = '\0';                           // 终止符
        strncpy(weather_data->weather_text, "未知", sizeof(weather_data->weather_text) - 1); // 默认天气文本
        weather_data->weather_text[sizeof(weather_data->weather_text) - 1] = '\0';           // 终止符
        strncpy(weather_data->temperature, "N/A", sizeof(weather_data->temperature) - 1);    // 默认温度
        weather_data->temperature[sizeof(weather_data->temperature) - 1] = '\0';             // 终止符
        strncpy(weather_data->humidity, "N/A", sizeof(weather_data->humidity) - 1);          // 默认湿度
        weather_data->humidity[sizeof(weather_data->humidity) - 1] = '\0';                   // 终止符
    }

    cJSON_Delete(json); // 释放 JSON 对象
    free(response);     // 释放响应缓冲
    return 0;           // 成功返回 0（数据已写入 weather_data）
}

// --- 新增接口：获取 PM2.5 数值 ---
/*
 * 查询指定地点的 PM2.5 数值并写入 pm25_buf：
 * - location 为地点（如 "guangzhou"）。
 * - 返回 0 表示成功，-1 表示失败（但仍可能写入 "N/A" 作为占位）。
 */
int get_pm25_value(const char * location, char * pm25_buf, size_t buf_sz)
{                                                        // 查询 PM2.5 值
    if(!location || !pm25_buf || buf_sz == 0) return -1; // 参数校验

    const char * hostname = "api.seniverse.com"; // 心知天气域名
    const char * port     = "80";                // HTTP 端口
    const char * api_key  = "SYBooN0SvEMJUZPHJ"; // API 密钥

    char request[512];                 // 请求缓冲
    snprintf(request, sizeof(request), // 构造空气质量查询请求
             "GET /v3/air/now.json?key=%s&location=%s&language=zh-Hans HTTP/1.0\r\n"
             "Host: %s\r\n"
             "Accept: application/json\r\n"
             "User-Agent: sag-lvgl/1.0\r\n"
             "Connection: close\r\n\r\n",
             api_key, location, hostname);

    char * response = send_http_request(hostname, port, request); // 发送并接收响应
    if(response == NULL) {                                        // 接收失败
        printf("无法获取空气质量响应\n");                         // 提示
        return -1;                                                // 返回失败
    }

    char * json_start = strstr(response, "\r\n\r\n"); // 分离出 JSON 部分
    if(json_start == NULL) {                          // 未找到分隔符
        printf("无法找到空气质量JSON数据\n");         // 提示
        free(response);                               // 释放内存
        return -1;                                    // 返回失败
    }
    json_start += 4; // 跳过分隔符

    cJSON * json = cJSON_Parse(json_start);                           // 解析 JSON
    if(json == NULL) {                                                // 解析失败
        const char * error_ptr = cJSON_GetErrorPtr();                 // 错误位置
        if(error_ptr != NULL) {                                       // 若可用
            fprintf(stderr, "空气质量JSON解析错误: %s\n", error_ptr); // 打印错误
        }
        free(response); // 释放响应
        return -1;      // 返回失败
    }

    int ret = -1; // 默认失败
    /* 结构示例：{"results": [{"air": {"city": {"pm25": "xx"}, "station": [{"pm25": "yy"}, ...]}}]} */
    cJSON * results = cJSON_GetObjectItem(json, "results");                                // 取 results
    if(results && cJSON_IsArray(results) && cJSON_GetArraySize(results) > 0) {             // 校验数组
        cJSON * result = cJSON_GetArrayItem(results, 0);                                   // 取第一个元素
        cJSON * air    = cJSON_GetObjectItem(result, "air");                               // 取 air 对象
        if(air) {                                                                          // 若存在
            cJSON * city = cJSON_GetObjectItem(air, "city");                               // 优先从 city 读取
            cJSON * pm25 = city ? cJSON_GetObjectItem(city, "pm25") : NULL;                // city.pm25
            if(pm25 && cJSON_IsString(pm25)) {                                             // 字符串 PM2.5
                strncpy(pm25_buf, pm25->valuestring, buf_sz - 1);                          // 拷贝值
                pm25_buf[buf_sz - 1] = '\0';                                               // 终止符
                ret                  = 0;                                                  // 标记成功
            } else if(pm25 && cJSON_IsNumber(pm25)) {                                      // 数值 PM2.5
                snprintf(pm25_buf, buf_sz, "%d", pm25->valueint);                          // 转字符串
                ret = 0;                                                                   // 标记成功
            } else {                                                                       // 尝试从 station 列表读取
                cJSON * station = cJSON_GetObjectItem(air, "station");                     // 站点列表
                if(station && cJSON_IsArray(station) && cJSON_GetArraySize(station) > 0) { // 校验
                    cJSON * s0     = cJSON_GetArrayItem(station, 0);                       // 取第一个站点
                    cJSON * pm25_s = cJSON_GetObjectItem(s0, "pm25");                      // station[0].pm25
                    if(pm25_s && cJSON_IsString(pm25_s)) {                                 // 字符串值
                        strncpy(pm25_buf, pm25_s->valuestring, buf_sz - 1);                // 拷贝
                        pm25_buf[buf_sz - 1] = '\0';                                       // 终止符
                        ret                  = 0;                                          // 标记成功
                    } else if(pm25_s && cJSON_IsNumber(pm25_s)) {                          // 数值值
                        snprintf(pm25_buf, buf_sz, "%d", pm25_s->valueint);                // 转字符串
                        ret = 0;                                                           // 标记成功
                    }
                }
            }
        }
    }

    if(ret != 0) {                            // 若仍失败
        strncpy(pm25_buf, "N/A", buf_sz - 1); // 写入占位值
        pm25_buf[buf_sz - 1] = '\0';          // 终止符
    }

    printf("[WEATHER_SERVICE][INFO] pm25=%s\n", pm25_buf); // 调试日志

    cJSON_Delete(json); // 释放 JSON
    free(response);     // 释放响应
    return ret;         // 返回结果码
}
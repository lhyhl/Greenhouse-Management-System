/* 文件: src/net_client.c */
#if 0
/**
 * 模块概述
 * - 这是一个“朴素”的 TCP 客户端实现，逻辑尽量保持简单易读：
 *   1) 使用固定的服务器 IP 与端口进行连接（AF_INET/IPv4 + SOCK_STREAM/TCP）。
 *   2) 发送的数据为“按行”的纯文本（末尾自动追加一个换行 \n）。
 *   3) 保留对外 API 名称以兼容其他模块（weather/system/metrics 的发送函数）。
 * - 约定：服务器按行解析文本，每行是一条完整消息。
 * - 连接策略：首次发送时若尚未连接，会尝试连接；发送失败不做复杂重试，只打印错误。
 */
#endif // 模块概述注释块结束
#include "inc/net_client.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <ctype.h>
#include "inc/function.h"
#include "inc/gh_model.h"
#include "inc/greenhouse_screen.h"

/*
 * 固定服务器地址与端口（可按需直接修改）
 * - SERVER_IP  ：服务器的 IPv4 地址（字符串形式）
 * - SERVER_PORT：服务器的端口号（整数）
 */
#define SERVER_IP "xxxxx" // 服务器 IP
#define SERVER_PORT 60000          // 服务器端口

/* 全局客户端套接字；-1 表示尚未连接或已关闭 */
static int s_fd = -1; // 全局客户端套接字；-1 表示未连接或已关闭

/* 连接到服务器（若已连接则直接返回） */
/*
 * 建立到服务器的 TCP 连接。
 * 参数：
 *   - ip   ：服务器 IPv4 字符串（例如 "192.168.171.83"）
 *   - port ：服务器端口（例如 60000）
 * 返回：
 *   - 成功：套接字 fd（>= 0），且保存到 s_fd；
 *   - 失败：-1。
 */
static int client_connect(const char * ip, uint16_t port)
{                               // 建立到服务器的 TCP 连接（若已连接则直接返回）
    if(s_fd != -1) return s_fd; // 已有连接则复用

    int fd = socket(AF_INET, SOCK_STREAM, 0); // 创建 TCP 套接字
    if(fd < 0) {                              // 创建失败
        perror("创建套接字失败");             // 打印错误原因
        return -1;                            // 返回失败
    }

    struct sockaddr_in server_addr;               // 服务器地址结构
    memset(&server_addr, 0, sizeof(server_addr)); // 清零结构体
    server_addr.sin_family      = AF_INET;        // 使用 IPv4
    server_addr.sin_port        = htons(port);    // 端口转网络字节序
    server_addr.sin_addr.s_addr = inet_addr(ip);  // 字符串 IP 转二进制

    if(connect(fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) { // 发起连接
        perror("连接到服务器失败");                                             // 连接失败提示
        close(fd);                                                              // 关闭临时套接字
        return -1;                                                              // 返回失败
    }

    s_fd = fd;                    // 保存全局套接字
    printf("成功连接到服务器\n"); // 打印成功信息
    return s_fd;                  // 返回套接字
}

/* 对外初始化：若未提供参数，则使用固定的 IP 与端口 */
/*
 * 对外初始化函数：
 * - 若提供 host/port 则使用其值；否则使用固定的 SERVER_IP/SERVER_PORT。
 * - 立即尝试连接一次，失败不退出，后续发送时仍会再次尝试连接。
 */
void client_init(const char * host, uint16_t port)
{                                                           // 对外初始化：若未提供参数，则使用固定的 IP 与端口
    const char * ip = (host && host[0]) ? host : SERVER_IP; // 选择 IP（参数或默认）
    uint16_t pr     = port ? port : SERVER_PORT;            // 选择端口（参数或默认）
    (void)client_connect(ip, pr);                           // 尝试连接（忽略返回值）
}

/* 兼容旧接口：直接使用固定 IP/端口进行初始化 */
/*
 * 兼容旧接口：保留函数名，但不再读取环境变量，直接用固定 IP/端口。
 */
void client_init_env(void)
{                         // 兼容旧接口：不读取环境变量，直接使用固定 IP/端口
    client_init(NULL, 0); // 使用默认 IP/端口
}

/* 发送一行文本（自动追加换行） */
/*
 * 发送一行文本：自动在末尾追加换行（\n）。
 * - 若尚未连接则尝试连接一次。
 * - 发送失败只记录错误，不做重试回退。
 */
static void client_send_line(const char * text)
{                                                                // 发送一行文本（自动追加换行），失败仅记录错误
    if(!text) return;                                            // 空指针直接返回
    if(s_fd == -1) {                                             // 若未连接
        if(client_connect(SERVER_IP, SERVER_PORT) == -1) return; // 尝试连接失败则返回
    }

    char line[1024];                                    // 发送缓冲区
    int n = snprintf(line, sizeof(line), "%s\n", text); // 构造行（追加换行）
    if(n <= 0) return;                                  // 格式化失败保护
    ssize_t ret = send(s_fd, line, (size_t)n, 0);       // 发送数据
    if(ret < 0) perror("发送数据失败");                 // 发送失败提示
}

/* 保留原名以兼容其他模块的调用 */
/*
 * 保留原始接口名，方便其它模块直接复用：
 * - 参数名仍叫 json_str，但内容实际是“中文可读文本”。
 * - 行协议：每次调用视为发送一条完整消息。
 */
void client_send_json(const char * json_str)
{                               // 保留原名以兼容其他模块的调用（参数名仍为 json_str）
    client_send_line(json_str); // 实际发送为纯文本行
}

/*
 * 发送天气信息（中文）：
 * 格式示例：
 *   "天气更新 城市:广州 天气:晴 温度:30°C 湿度:65%"\n
 */
void client_send_weather(const weather_info_t * info)
{                                // 发送天气信息（中文）
    if(!info) return;            // 参数检查
    char line[256];              // 文本缓冲区
    snprintf(line, sizeof(line), // 拼接中文信息
             "天气更新 城市:%s 天气:%s 温度:%s°C 湿度:%s%%", info->city, info->weather_text, info->temperature,
             info->humidity);
    client_send_line(line); // 发送一行
}

/*
 * 发送系统开关状态（中文）：
 * - greenhouse_index >= 0：表示某个大棚（索引从 0 开始，显示为 +1）。
 * - greenhouse_index < 0：表示主屏幕总开关。
 * - subsystem 可选值（英文）："irrigation"/"light"/"ventilation"/"main_light"。
 * 格式示例：
 *   "大棚1的通风系统已打开"\n 或 "主屏幕灯光总开关已关闭"\n
 */
void client_send_system_state(int greenhouse_index, const char * subsystem, bool on)
{                                                     // 发送系统开关状态（中文）
    if(!subsystem || !subsystem[0]) return;           // 子系统名为空则返回
    const char * state_cn = on ? "已打开" : "已关闭"; // 打开/关闭文案
    const char * name_cn  = subsystem;                // 初始使用原名
    if(strcmp(subsystem, "irrigation") == 0)
        name_cn = "灌溉系统"; // 映射为中文
    else if(strcmp(subsystem, "light") == 0)
        name_cn = "补光系统"; // 映射为中文
    else if(strcmp(subsystem, "ventilation") == 0)
        name_cn = "通风系统"; // 映射为中文
    else if(strcmp(subsystem, "main_light") == 0)
        name_cn = "灯光总开关"; // 映射为中文

    char line[128];                                                                            // 文本缓冲区
    if(greenhouse_index >= 0) {                                                                // 针对某个大棚
        snprintf(line, sizeof(line), "大棚%d的%s%s", greenhouse_index + 1, name_cn, state_cn); // 拼接
    } else {                                                                                   // 主屏幕总开关
        snprintf(line, sizeof(line), "主屏幕%s%s", name_cn, state_cn);                         // 拼接
    }
    client_send_line(line); // 发送一行
}

/*
 * 发送大棚指标数据（中文）：
 * 格式示例：
 *   "大棚2 指标 土壤湿度:63% 二氧化碳:800ppm 光照强度:1200Lux 温度:26°C 空气湿度:60%"\n
 */
void client_send_metrics(int greenhouse_index, // 大棚索引（显示为 +1）
                         int soil_moisture,    // 土壤湿度（百分比）
                         int co2_ppm,          // 二氧化碳（ppm）
                         int light_lux,        // 光照强度（Lux）
                         int temp_c,           // 温度（摄氏度）
                         int humidity)
{                                // 空气湿度（百分比）
    char line[256];              // 文本缓冲区
    snprintf(line, sizeof(line), // 拼接中文指标行
             "大棚%d 指标 土壤湿度:%d%% 二氧化碳:%dppm 光照强度:%dLux 温度:%d°C 空气湿度:%d%%", greenhouse_index + 1,
             soil_moisture, co2_ppm, light_lux, temp_c, humidity);
    client_send_line(line); // 发送一行
}

/*
 * 关闭客户端连接：
 * - 若已连接则关闭并将 s_fd 置为 -1。
 */
void client_close(void)
{                    // 关闭客户端连接：若已连接则关闭并置 s_fd 为 -1
    if(s_fd != -1) { // 若当前已连接
        close(s_fd); // 关闭套接字
        s_fd = -1;   // 标记为未连接
    }
}

/* 解析并分发服务器命令：支持"打开lcd"/"关闭lcd"可选编号 */
static void dispatch_command_line(const char * line)
{
    // 如果输入为空或空字符串，直接返回
    if(!line || !line[0]) return;
    /* 去掉前后空白 */
    while(*line == ' ' || *line == '\t' || *line == '\r') ++line;
    // 计算去除首部空白后的字符串长度
    size_t len = strlen(line);
    // 从尾部开始去除空白字符（换行符、回车符、空格、制表符）
    while(len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t'))
        --len;
    // 如果去除空白后字符串长度为0，直接返回
    if(len == 0) return;

    /* 复制到可修改缓冲区 */
    char buf[256];
    if(len >= sizeof(buf)) len = sizeof(buf) - 1;
    // 复制处理后的字符串到缓冲区
    memcpy(buf, line, len);
    buf[len] = '\0';
    /* 仅支持英文格式：open/close lcd [n]（大小写不敏感） */
    char lbuf[256];
    // tolower将原字符串转换为全小写，便于大小写不敏感比较
    for(size_t i = 0; i <= len; i++) lbuf[i] = (char)tolower((unsigned char)buf[i]);
    // 使用指针p遍历小写字符串
    const char * p = lbuf;
    // 跳过转换后字符串开头的空白字符
    while(*p == ' ' || *p == '\t') ++p;
    // 定义控制开关状态变量
    bool turn_on = false;
    if(strncmp(p, "open", 4) == 0) {
        turn_on = true;
        p += 4;
    } else if(strncmp(p, "close", 5) == 0) {
        turn_on = false;
        p += 5;
    } else {
        return;
    }
    // 跳过open/close后面的空白字符
    while(*p == ' ' || *p == '\t') ++p;
    // 检查接下来是否是"lcd"关键字
    if(strncmp(p, "lcd", 3) != 0) return;
    // 跳过"lcd"关键字
    p += 3;
    // 跳过lcd后面的空白字符
    while(*p == ' ' || *p == '\t') ++p;
    int num = -1;
    if(isdigit((unsigned char)*p)) num = atoi(p);
    if(num >= 1 && num <= 4) {
        int idx = num - 1;
        // 控制指定索引的灯光
        control_light_index(idx, turn_on);
        // 更新模型中指定索引的开关状态
        gh_model_set_switch_light_index(idx, turn_on);
        // 调整指定索引的灯光参数
        gh_model_adjust_light_index(idx);
        // 向客户端发送系统状态更新
        client_send_system_state(idx, "light", turn_on);
        /* 若当前屏幕为大棚屏幕且当前棚即被控制的索引，则立即刷新UI */
        if(gh_model_current_index() == idx) {
            greenhouse_screen_refresh_ui_from_model();
        }
    } else {
        // 控制所有LCD灯光
        control_light_all(turn_on);
        // 更新模型中所有灯光的开关状态
        gh_model_set_switch_light_all(turn_on);
        // 调整所有灯光参数
        gh_model_adjust_light_all();
        // 向客户端发送系统状态更新（使用-1表示所有灯光）
        client_send_system_state(-1, "main_light", turn_on);
        /* 刷新当前棚UI展示 */
        greenhouse_screen_refresh_ui_from_model();
    }
}

/* 非阻塞轮询服务器的入站命令*/
void client_poll_commands(void)
{
    if(s_fd == -1) {
        if(client_connect(SERVER_IP, SERVER_PORT) == -1) return;
    }
    char buf[512];
    // 非阻塞接收数据
    ssize_t n = recv(s_fd, buf, sizeof(buf) - 1, MSG_DONTWAIT);
    if(n <= 0) return; // 无数据或错误则忽略
    // 确保字符串以null结尾
    buf[n] = '\0';
    // 准备字符串分割
    char * saveptr = NULL;
    char * line    = strtok_r(buf, "\n", &saveptr);
    // 逐行处理接收到的命令
    while(line) {
        dispatch_command_line(line);
        line = strtok_r(NULL, "\n", &saveptr);
    }
}
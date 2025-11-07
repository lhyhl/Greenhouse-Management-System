/* 文件: src/time_service.c */
/*
 * 模块说明：
 * - 通过向一个公共网站（这里选用 www.baidu.com）发起简单的 HTTP 请求，
 *   并从响应头中的 "Date:" 字段解析出服务器时间（UTC）。
 * - 此实现尽量保持“示例级”简单：直连 TCP、发送最基本的 GET 请求，
 *   仅接收一次响应并查找 Date 行，然后用 RFC1123 格式解析为时间戳。
 * - 返回值为 UTC 时间戳（time_t），失败时返回 0。
 *
 * 注意事项：
 * - 此方法依赖远端服务器正确返回 "Date:" 响应头；并不保证所有服务器都提供。
 * - 解析使用 C 语言的英文区域（setlocale(LC_TIME, "C"））以匹配英文星期与月份缩写。
 * - 使用 timegm 将解析出的 UTC tm 结构转换为时间戳；在某些平台上可能需要启用 GNU 扩展。
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <time.h>
#include <locale.h>           // 引入区域设置头
#include "inc/time_service.h" // 时间服务接口头文件

// 按用户示例的简单实现：GET / 并解析响应头中的 Date
/*
 * 从 HTTP 响应头提取 Date 字段并转为 UTC 时间戳。
 * 步骤：
 *  1) 创建 TCP 套接字并解析域名（www.baidu.com）。
 *  2) 连接到 80 端口后发送最基本的 HTTP/1.1 GET 请求。
 *  3) 接收响应数据，查找 "Date: " 行并截取其内容。
 *  4) 使用 RFC1123 模式解析英文日期字符串，得到 struct tm（UTC）。
 *  5) 使用 timegm 将 tm 转为 UTC 时间戳并返回。
 */
time_t simple_get_http_time(void)
{
    // 步骤1：创建 TCP 套接字                                       // 通过 HTTP Date 头获取 UTC 时间戳
    int sockfd = socket(AF_INET, SOCK_STREAM, 0); // 创建 TCP 套接字
    if(sockfd < 0)
        return 0;                                             // 创建失败返回 0
                                                              // 步骤2：解析目标服务器域名
    struct hostent * server = gethostbyname("www.baidu.com"); // 解析域名
    if(!server) {
        close(sockfd);
        return 0;
    } // 解析失败关闭并返回 0
    // 步骤3：设置服务器地址信息
    struct sockaddr_in addr;                                          // 服务器地址结构
    memset(&addr, 0, sizeof(addr));                                   // 清零结构体
    addr.sin_family = AF_INET;                                        // 使用 IPv4
    addr.sin_port   = htons(80);                                      // 目标端口 80
    addr.sin_addr   = *(struct in_addr *)server->h_addr_list[0];      // 取首个 IPv4 地址
                                                                      // 步骤4：连接到远程服务器
    if(connect(sockfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { // 连接服务器
        close(sockfd);                                                // 连接失败关闭套接字
        return 0;                                                     // 返回 0
    }
    // 步骤5：构造并发送 HTTP GET 请求
    const char request[] = "GET / HTTP/1.1\r\nHost: www.baidu.com\r\nConnection: close\r\n\r\n"; // 最简 GET 请求
    if(send(sockfd, request, strlen(request), 0) < 0) {                                          // 发送请求
        close(sockfd);                                                                           // 失败关闭
        return 0;                                                                                // 返回 0
    }
    // 步骤6：接收服务器响应数据
    char response[2048];                                         // 响应缓冲区
    ssize_t n = recv(sockfd, response, sizeof(response) - 1, 0); // 接收响应
    if(n <= 0) {                                                 // 接收失败
        close(sockfd);                                           // 关闭套接字
        return 0;                                                // 返回 0
    }
    response[n] = '\0';                       // 补字符串终止符
    close(sockfd);                            // 关闭连接
                                              // 步骤7：在响应头中查找 Date 字段
    char * date = strstr(response, "Date: "); // 查找 Date 头
    if(!date) return 0;                       // 未找到返回 0
    date += 6;
    // 步骤8：提取 Date 字段的值（截取到行尾）
    char * line_end = strstr(date, "\r\n"); // 查找该行结尾
    if(line_end) *line_end = '\0';          // 截断为单行
    // 步骤9：解析日期字符串为 tm 结构
    struct tm tm = (struct tm){0}; // 初始化 tm 结构

    setlocale(LC_TIME, "C");                               // 使用英文区域解析星期/月缩写
    if(strptime(date, "%a, %d %b %Y %H:%M:%S GMT", &tm)) { // RFC1123 解析日期
        return timegm(&tm);                                // tm -> UTC 时间戳
    }
    return 0; // 解析失败返回 0
}
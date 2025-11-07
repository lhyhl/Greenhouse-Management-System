#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

#define SERVER_IP "xxxxxxx"
#define SERVER_PORT 60000

// 定义客户端信息结构体
struct client_info {
    int socket_client;
    struct sockaddr_in client_addr;
};

// 声明接收客户端数据的线程函数
void *recv_client_routine(void *arg);

// === 新增：维护在线客户端并从stdin广播命令到所有客户端 ===
#define MAX_CLIENTS 64
static int g_clients[MAX_CLIENTS];
static int g_client_count = 0;
//互斥锁 g_clients_mtx
static pthread_mutex_t g_clients_mtx = PTHREAD_MUTEX_INITIALIZER;
// 添加客户端到全局列表
static void add_client(int fd)
{
    pthread_mutex_lock(&g_clients_mtx);// 加锁
    if(g_client_count < MAX_CLIENTS) {// 检查是否还有空位
        g_clients[g_client_count++] = fd;
    }
    pthread_mutex_unlock(&g_clients_mtx);// 加锁
}
// 从全局列表中移除客户端
static void remove_client(int fd)
{
    pthread_mutex_lock(&g_clients_mtx);// 加锁
    for(int i=0; i<g_client_count; ++i) {// 遍历查找要移除的客户端
        if(g_clients[i] == fd) {
            // 将后面的元素前移，覆盖当前元素
            for(int j=i+1; j<g_client_count; ++j) g_clients[j-1] = g_clients[j];
            g_client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&g_clients_mtx);// 解锁
}
// 向所有在线客户端广播消息
static void broadcast_line(const char *line)
{
    if(!line) return;
    pthread_mutex_lock(&g_clients_mtx);
    for(int i=0; i<g_client_count; ++i) {// 遍历所有客户端
        int fd = g_clients[i];
        if(fd >= 0) {
             // 发送消息到客户端
            ssize_t ret = send(fd, line, strlen(line), 0);
            if(ret < 0) {
                printf("发送到客户端[%d]失败\n", fd);
            }
        }
    }
    pthread_mutex_unlock(&g_clients_mtx);
}
// 标准输入广播线程函数：读取控制台输入并广播到所有客户端
void *stdin_broadcast_routine(void *arg)
{
    (void)arg;
    char buf[1024];
    while(fgets(buf, sizeof(buf), stdin)) {// 循环读取标准输入
        size_t n = strlen(buf);
        if(n == 0) continue;// 跳过空行
        if(buf[n-1] != '\n') {
            if(n+1 < sizeof(buf)) { buf[n] = '\n'; buf[n+1] = '\0'; }
        }
        broadcast_line(buf);// 广播到所有客户端
        printf("[SERVER] 广播命令: %s", buf);// 服务器端显示广播内容
    }
    return NULL;// 线程退出
}

int main(int argc, char const *argv[])
{
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0)
    {
        printf("socket fail\n");
        return -1;
    }

    // 设置端口号可以复用
    int optval = 1;
    setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    int ret = 0;
    // bind本机ip和port
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;                   // 地址族
    server_addr.sin_port = htons(SERVER_PORT);          // 本机端口转网络端口
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP); // 本机ip转网络ip
    // 绑定
    ret = bind(socket_fd, (struct sockaddr *)&server_addr, sizeof(struct sockaddr_in));
    if (ret != 0)
    {
        printf("bind fail \n");
        return -1;
    }
    printf("绑定本机成功[%s][%d][%d] \n", SERVER_IP, SERVER_PORT, socket_fd);

    // listen监听
    ret = listen(socket_fd, 20);
    if (ret != 0)
    {
        printf("listen fail \n");
        return -1;
    }

    // 启动stdin广播线程：读取服务器终端的每一行并广播到所有在线客户端
    pthread_t stdin_thread;
    ret = pthread_create(&stdin_thread, NULL, stdin_broadcast_routine, NULL);
    if (ret != 0) {
        printf("stdin 广播线程创建失败\n");
    } else {
        pthread_detach(stdin_thread);
    }

    // 接收目标
    int socket_client = -1;         // 文件描述符
    struct sockaddr_in client_addr; // 存储客户端地址
    socklen_t addrlen = sizeof(struct sockaddr_in);
    
    while (1)
    {
        socket_client = accept(socket_fd, (struct sockaddr *)&client_addr, &addrlen);
        if (socket_client < 0)
        {
            printf("accept fail \n");
            continue; // 继续等待下一个连接，而不是退出
        }
        int port = ntohs(client_addr.sin_port);
        char *ip = inet_ntoa(client_addr.sin_addr);
        printf("新的客户端上线 [%s][%d][%d] \n", ip, port, socket_client);

        // 记录客户端到在线列表
        add_client(socket_client);

        // 创建结构体变量存储客户端信息
        struct client_info *c_info = malloc(sizeof(struct client_info));
        c_info->socket_client = socket_client;
        c_info->client_addr = client_addr;

        // 创建子线程
        pthread_t thread;
        ret = pthread_create(&thread, NULL, recv_client_routine, (void *)c_info);
        if (ret != 0)
        {
            printf("pthread_create fail \n");
            free(c_info);
            continue; // 继续等待下一个连接
        }
        
        // 设置线程分离，避免需要join
        pthread_detach(thread);
    }

    close(socket_fd);
    return 0;
}

// 接收客户端数据的线程函数实现
void *recv_client_routine(void *arg)
{
    struct client_info *c_info = (struct client_info *)arg;
    int socket_client = c_info->socket_client;
    char buffer[1024] = {0};
    
    while (1)
    {
        memset(buffer, 0, sizeof(buffer));
        int recv_len = recv(socket_client, buffer, sizeof(buffer) - 1, 0);
        if (recv_len <= 0)
        {
            printf("客户端断开连接或接收失败\n");
            break;
        }
        
        printf("收到客户端消息: %s\n", buffer);
        
        // 这里可以添加处理逻辑，比如回复客户端
        // send(socket_client, "Received", 8, 0);
    }
    
    // 从在线列表移除该客户端
    remove_client(socket_client);
    close(socket_client);
    free(c_info); // 释放动态分配的内存
    pthread_exit(NULL);
}

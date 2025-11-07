// main.c
#include "lvgl/lvgl.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include <unistd.h>
#include <time.h>
#include <sys/time.h>
#include "src/inc/ui_main_screen.h"
#include "src/inc/net_client.h"


#define DISP_BUF_SIZE (800 * 480 )

int main(void)
{

    /* 初始化 LVGL 核心库 */
    lv_init();

    /* 初始化 Linux Framebuffer 显示设备 */
    fbdev_init();

    /* 分配 LVGL 显示缓冲区 */
    static lv_color_t buf[DISP_BUF_SIZE];

    /* 初始化显示缓冲区描述符 */
    static lv_disp_draw_buf_t disp_buf; //声明一个显示缓冲区描述符结构体
    lv_disp_draw_buf_init(&disp_buf, buf, NULL, DISP_BUF_SIZE);//初始化显示缓冲区：配置LVGL的绘图缓冲区

    /* 初始化并注册显示驱动 */
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);    // 设置绘图缓冲区
    disp_drv.draw_buf = &disp_buf;
    disp_drv.flush_cb = fbdev_flush;// 设置刷新回调函数
    disp_drv.hor_res  = 800;        // 设置水平分辨率
    disp_drv.ver_res  = 480;        // 设置垂直分辨率
    lv_disp_drv_register(&disp_drv);//将配置好的驱动注册到LVGL系统中

    /* 初始化输入设备 */
    evdev_init();
    static lv_indev_drv_t indev_drv_1;
    lv_indev_drv_init(&indev_drv_1);
    indev_drv_1.type         = LV_INDEV_TYPE_POINTER;
    indev_drv_1.read_cb      = evdev_read;
    lv_indev_t * mouse_indev = lv_indev_drv_register(&indev_drv_1);

    // 使用新的主界面
    lv_obj_t *screen = lv_scr_act();
    /* 初始化客户端连接（读取环境变量或默认值） */
    client_init_env();
    create_main_screen(screen);
    // 启动时间与天气更新定时器
    start_ui_timers();
    /* LVGL 主循环 */
    while(1) {
        lv_timer_handler();
        usleep(5000);
    }

    return 0;
}

/* 系统 Tick 获取函数 */
//自定义的系统时间戳获取函数
uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if(start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = (tv_start.tv_sec * 1000000 + tv_start.tv_usec) / 1000;
    }

    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms = (tv_now.tv_sec * 1000000 + tv_now.tv_usec) / 1000;

    uint32_t time_ms = now_ms - start_ms;
    return time_ms;
}
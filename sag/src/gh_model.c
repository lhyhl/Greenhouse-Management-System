/* 文件: src/gh_model.c */ // 模型层：维护各个大棚的指标与开关状态，提供查询与随机刷新
#include "inc/gh_model.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>

#define GH_MAX 6 // 支持的最大大棚数量上限

static greenhouse_data_t g_data[GH_MAX]; // 固定数组存储每个大棚的数据
static int g_count   = 0;                // 当前实际大棚数量
static int g_current = 0;                // 当前选中的大棚索引

static int rand_in_range(int min, int max)
{                                          // 生成 [min, max] 区间的随机整数
    if(max <= min) return min;             // 不合理区间时返回下限，避免除零
    return min + rand() % (max - min + 1); // 计算均匀分布的随机值
}

void gh_model_init(int count)
{                                      // 初始化模型，设置大棚数量并生成初始数据
    if(count < 1) count = 1;           // 至少一个大棚
    if(count > GH_MAX) count = GH_MAX; // 不超过最大上限
    g_count = count;                   // 记录实际数量
    /* 随机种子 */
    srand((unsigned)time(NULL));                                           // 使用当前时间作为伪随机种子
    for(int i = 0; i < g_count; i++) {                                     // 遍历初始化每个大棚的数据
        memset(&g_data[i], 0, sizeof(g_data[i]));                          // 清零结构体字段
        snprintf(g_data[i].name, sizeof(g_data[i].name), "大棚%d", i + 1); // 设置名称：大棚1/2/...
        gh_model_randomize(i);                                             // 填充一组随机的环境数据
        /* 默认开关状态 */
        g_data[i].irrigation_on  = false; // 默认关闭灌溉
        g_data[i].light_on       = false; // 默认关闭补光
        g_data[i].ventilation_on = false; // 默认关闭通风
    }
    g_current = 0; // 默认当前选中为第一个大棚
}

int gh_model_count(void)
{
    return g_count;
} // 返回当前大棚总数

const greenhouse_data_t * gh_model_get(int index)
{                                                  // 按索引返回指定大棚的数据指针
    if(index < 0 || index >= g_count) return NULL; // 越界则返回空指针
    return &g_data[index];                         // 返回有效指针
}

const greenhouse_data_t * gh_model_current(void)
{                              // 返回当前选中的大棚数据指针
    return &g_data[g_current]; // 直接返回当前索引对应的数据
}

int gh_model_current_index(void)
{                     // 返回当前选中的大棚索引
    return g_current; // 返回索引值
}

void gh_model_select(int index)
{                                             // 切换当前选中的大棚，不立即刷新数据
    if(index < 0 || index >= g_count) return; // 非法索引则忽略
    /* 仅切换当前选择，不立即刷新数据（由屏幕定时器刷新） */
    g_current = index; // 更新当前索引
}

void gh_model_randomize(int index)
{                                             // 随机刷新指定大棚的监测数据（受开关影响）
    if(index < 0 || index >= g_count) return; // 非法索引则忽略
    greenhouse_data_t * d = &g_data[index];   // 取出目标大棚数据
    /* 当相关系统开启时，将随机值约束到“适宜”区间，以体现控制效果 */
    int soil_min = 30, soil_max = 80; // 默认范围
    if(d->irrigation_on) {
        soil_min = 50;
        soil_max = 65;
    } // 灌溉开启：湿度趋稳在正常区间
    d->soil_moisture = rand_in_range(soil_min, soil_max); // % 土壤湿度随机值

    int co2_min = 380, co2_max = 1200; // 默认范围
    if(d->ventilation_on) {
        co2_min = 450;
        co2_max = 700;
    } // 通风开启：二氧化碳趋稳在适宜区间
    d->co2_ppm = rand_in_range(co2_min, co2_max); // CO2 随机值（ppm）

    int light_min = 3000, light_max = 20000; // 默认范围
    if(d->light_on) {
        light_min = 9000;
        light_max = 13000;
    } // 补光开启：光照趋稳在适宜区间
    d->light_lux = rand_in_range(light_min, light_max); // 光照强度随机值（lux）
    d->temp_c    = rand_in_range(18, 32);               // 温度随机值（℃）
    d->humidity  = rand_in_range(40, 85);               // 空气湿度随机值（%）
}

void gh_model_set_switch_irrigation(bool on)
{
    g_data[g_current].irrigation_on = on;
} // 设置当前棚的灌溉开关
void gh_model_set_switch_light(bool on)
{
    g_data[g_current].light_on = on;
} // 设置当前棚的补光开关
void gh_model_set_switch_ventilation(bool on)
{
    g_data[g_current].ventilation_on = on;
} // 设置当前棚的通风开关
bool gh_model_get_switch_irrigation(void)
{
    return g_data[g_current].irrigation_on;
} // 获取当前棚灌溉开关状态
bool gh_model_get_switch_light(void)
{
    return g_data[g_current].light_on;
} // 获取当前棚补光开关状态
bool gh_model_get_switch_ventilation(void)
{
    return g_data[g_current].ventilation_on;
} // 获取当前棚通风开关状态

const char * gh_model_soil_status(int soil)
{                                 // 根据土壤湿度数值返回状态标签
    if(soil < 40) return "偏低";  // 小于 40% 偏低
    if(soil <= 65) return "正常"; // 40%~65% 正常
    return "偏高";                // 大于 65% 偏高
}

/* 根据当前大棚开关状态计算土壤湿度标签 */
const char * gh_model_soil_status_ctx(const greenhouse_data_t * d)
{                       // 上下文相关土壤状态（考虑灌溉）
    if(!d) return "--"; // 空指针则返回占位
    /* 灌溉系统开启时不提示偏高/偏低，统一显示稳定 */
    if(d->irrigation_on) return "稳定";            // 灌溉开启时展示稳定
    return gh_model_soil_status(d->soil_moisture); // 否则基于数值判断
}

const char * gh_model_co2_status(int ppm)
{                                 // 根据 CO2 浓度返回状态标签
    if(ppm < 400) return "偏低";  // 小于 400ppm 偏低
    if(ppm <= 800) return "适宜"; // 400~800ppm 适宜
    return "偏高";                // 大于 800ppm 偏高
}

const char * gh_model_light_status(int lux)
{                                   // 根据光照强度返回状态标签
    if(lux < 5000) return "偏低";   // 小于 5000lux 偏低
    if(lux <= 15000) return "适宜"; // 5000~15000lux 适宜
    return "偏高";                  // 大于 15000lux 偏高
}

const char * gh_model_temp_hum_status(int temp, int hum)
{ // 根据温度/湿度返回状态（当前简化）
    (void)temp;
    (void)hum; // 未使用入参，避免编译器告警
    /* 简化：默认显示稳定 */
    return "稳定"; // 简化处理为稳定
}

/* 便捷函数：随机刷新当前选中大棚的数据 */
void gh_model_randomize_current(void)
{                                  // 刷新当前棚的数据
    gh_model_randomize(g_current); // 复用随机刷新逻辑
}

/* 仅调整当前棚的土壤湿度 */
void gh_model_adjust_soil_current(void)
{                                               // 基于灌溉状态调整土壤湿度到合理范围
    greenhouse_data_t * d = &g_data[g_current]; // 获取当前棚数据
    int soil_min = 30, soil_max = 80;           // 默认范围
    if(d->irrigation_on) {
        soil_min = 50;
        soil_max = 65;
    } // 灌溉开启：更稳定范围
    d->soil_moisture = rand_in_range(soil_min, soil_max); // 生成随机湿度值
}

/* 仅调整当前棚的光照强度 */
void gh_model_adjust_light_current(void)
{                                               // 基于补光状态调整光照强度到合理范围
    greenhouse_data_t * d = &g_data[g_current]; // 获取当前棚数据
    int light_min = 3000, light_max = 20000;    // 默认范围
    if(d->light_on) {
        light_min = 9000;
        light_max = 13000;
    } // 补光开启：更稳定范围
    d->light_lux = rand_in_range(light_min, light_max); // 生成随机光照值
}

/* 按索引调整某个大棚的光照强度（受其补光开关影响） */
void gh_model_adjust_light_index(int index)
{
    if(index < 0 || index >= g_count) return;
    greenhouse_data_t * d = &g_data[index];
    int light_min = 3000, light_max = 20000;
    if(d->light_on) {
        light_min = 9000;
        light_max = 13000;
    }
    d->light_lux = rand_in_range(light_min, light_max);
}

/* 调整全部大棚的光照强度（受各自补光开关影响） */
void gh_model_adjust_light_all(void)
{
    for(int i = 0; i < g_count; ++i) {
        gh_model_adjust_light_index(i);
    }
}

/* 仅调整当前棚的二氧化碳浓度 */
void gh_model_adjust_co2_current(void)
{                                               // 基于通风状态调整 CO2 浓度到合理范围
    greenhouse_data_t * d = &g_data[g_current]; // 获取当前棚数据
    int co2_min = 380, co2_max = 1200;          // 默认范围
    if(d->ventilation_on) {
        co2_min = 450;
        co2_max = 700;
    } // 通风开启：更稳定范围
    d->co2_ppm = rand_in_range(co2_min, co2_max); // 生成随机 CO2 值
}

/* 按索引设置补光开关状态（不改变当前选中棚） */
void gh_model_set_switch_light_index(int index, bool on)
{
    if(index < 0 || index >= g_count) return;
    g_data[index].light_on = on;
}

/* 设置全部棚的补光开关状态 */
void gh_model_set_switch_light_all(bool on)
{
    for(int i = 0; i < g_count; ++i) {
        g_data[i].light_on = on;
    }
}
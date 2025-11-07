/* 文件: src/inc/gh_model.h */
#ifndef INC_GH_MODEL_H_
#define INC_GH_MODEL_H_

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char name[16];
    int soil_moisture;   // %
    int co2_ppm;         // PPM
    int light_lux;       // LUX
    int temp_c;          // 摄氏度
    int humidity;        // %
    bool irrigation_on;  // 灌溉系统
    bool light_on;       // 补光系统
    bool ventilation_on; // 通风系统
} greenhouse_data_t;

/** 初始化模型并生成随机数据 */
void gh_model_init(int count);
/** 当前支持的大棚数量 */
int gh_model_count(void);
/** 获取指定索引的数据（只读指针） */
const greenhouse_data_t * gh_model_get(int index);
/** 获取当前选中大棚的数据 */
const greenhouse_data_t * gh_model_current(void);
/** 获取当前选中大棚的索引 */
int gh_model_current_index(void);
/** 选择大棚并刷新其随机数据 */
void gh_model_select(int index);
/** 为指定大棚重新生成随机数据 */
void gh_model_randomize(int index);
/** 随机刷新当前选中大棚的数据 */
void gh_model_randomize_current(void);
/** 仅调整当前大棚的土壤湿度（按开关状态约束范围） */
void gh_model_adjust_soil_current(void);
/** 仅调整当前大棚的光照强度（按开关状态约束范围） */
void gh_model_adjust_light_current(void);
/** 按索引调整某个大棚的光照强度（按其开关状态约束范围） */
void gh_model_adjust_light_index(int index);
/** 调整全部大棚的光照强度（按各自开关状态约束范围） */
void gh_model_adjust_light_all(void);
/** 仅调整当前大棚的二氧化碳浓度（按开关状态约束范围） */
void gh_model_adjust_co2_current(void);

/* 设置当前大棚的开关状态 */
void gh_model_set_switch_irrigation(bool on);
void gh_model_set_switch_light(bool on);
void gh_model_set_switch_ventilation(bool on);
bool gh_model_get_switch_irrigation(void);
bool gh_model_get_switch_light(void);
bool gh_model_get_switch_ventilation(void);

/* 新增：按索引/全部设置补光开关状态（不改变当前选中棚） */
void gh_model_set_switch_light_index(int index, bool on);
void gh_model_set_switch_light_all(bool on);

/* 简单状态标签 */
const char * gh_model_soil_status(int soil);
const char * gh_model_co2_status(int ppm);
const char * gh_model_light_status(int lux);
const char * gh_model_temp_hum_status(int temp, int hum);
/* 上下文版本：灌溉开启时固定为稳定 */
const char * gh_model_soil_status_ctx(const greenhouse_data_t *d);

#endif // INC_GH_MODEL_H_
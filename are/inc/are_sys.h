#ifndef _ARE_SYS_H_
#define _ARE_SYS_H_

#include "are_typedef.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*are_input_handler_f)(ARE_Bool state, ARE_WStr text);

/**
 * 默认输入法,。
 */
typedef UInt8 are_input_method_t;

#define ARE_INPUT_METHOD_TEXT		1
#define ARE_INPUT_METHOD_PASSWORD	2
#define ARE_INPUT_METHOD_NUMERIC	4
#define ARE_INPUT_METHOD_ALPHABETIC	8

/**
 * 模型控制参数
 */
typedef UInt8 are_model_opt_t;

enum
{
	ARE_MODEL_OPT_BASE = 100,
	ARE_MODEL_OPT_LOAD_TEXTURE,
	ARE_MODEL_OPT_CENTERSCALE,			//are_model_cubic_t
};

/**
 * 模型位置，跟ARE_MODEL_OPT_CENTERSCALE
 */
typedef struct
{
	float back, left, bottom;
	float longz, width, height;
}are_model_cubic_t;
typedef struct
{
	float centX, centY, centZ;
	float scaleX, scaleY, scaleZ;
}are_model_centscale_t;
/**
 * 模型接口标志
 */
typedef UInt8 are_model_inf_t;

enum //model interface
{
	ARE_MODEL_INF_DRAW,
	ARE_MODEL_INF_IOCTRL,
};

/**
 * 模型函数类型
 */
typedef int (*are_model_func_base_t)(void);
typedef int (*are_model_func_ioctrl_t)(int,void*,void*);
typedef int (*are_model_func_draw_t)(are_model_centscale_t*, float*);
typedef void *(*are_model_func_query_t)(int);
	
/**
 * 获得当前系统时间。
 *
 * @param time			指向结果的ARE_Date指针。
 *
 * @return				返回ARE_TRUE表示成功，否则为失败。
 */
ARE_Bool arf_sys_get_time(ARE_Date* time);

/**
 * 获得系统启动到现在流经的毫秒数，计数精度在不同平台上可能会有所不同。
 *
 * @return			系统启动到现在经过的毫秒数。
 */
Int32 arf_sys_get_tick_count(void);

/**
 * 获得当前执行程序的文件名。
 *
 * @param filename			保存执行程序名称的UCS2字符串数组。
 *
 * @return					返回0表示操作成功，结果保存在filename中，
 *							否则返回错误码，表示当前处于内核态，没有应用
 *							程序在运行。
 */
Int32 arf_sys_get_exec_filename(ARE_WStr filename);

ARE_Bool arf_sys_convert_time_from_seconds(UInt32 seconds,ARE_Date *pDate);

ARE_Bool arf_sys_convert_time_to_seconds(ARE_Date *pDate,UInt32* pSeconds);

void arf_sys_srand(UInt32 seed);
UInt32 arf_sys_rand(void);

#ifdef __cplusplus
}
#endif 

#endif 


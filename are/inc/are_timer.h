#ifndef _ARE_TIMER_H_
#define _ARE_TIMER_H_

#include "are_typedef.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*are_timer_proc_f)(Int32 tid);


/**
 * 创建定时器，该类定时器将在手机背光灯关闭状态下正常工作。
 * 当定时器被成功创建后，系统会定时回调定时器处理函数直到程序员
 * 调用arf_tm_close()删除定时器为止。当程序退出时，程序员必须删除程序所
 * 创建的所有定时器。
 *
 * @param millisec		定时器超时时间，以毫秒为单位。
 * @param cb		定时器超时后的回调函数。
 *
 * @return				返回定时器句柄，返回0表示失败。
 */
Int32 arf_tm_open(UInt32 millisec, are_timer_proc_f cb, Int32 param);


/**
 * 删除定时器。
 *
 * @param timerid		定时器标识号。
 *
 */
void arf_tm_close(Int32 timerid);

#ifdef __cplusplus
}
#endif

#endif

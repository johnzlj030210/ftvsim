#ifndef _ARE_OS_H_
#define _ARE_OS_H_

#include "are_typedef.h"

typedef void (*areos_proc_f)(Int32 param1, Int32 param2);

typedef enum
{
	AREOS_SysTask_MMI,
	AREOS_SysTask_Media,
}areos_taskid_e;

typedef struct
{
	Int32 id;
	areos_proc_f proc;
	Int32 param1;
	Int32 param2;
}areos_msg_s;

#ifdef __cplusplus
extern "C"
{
#endif

Int32	arf_os_task_open(areos_proc_f proc, void *param, Int32 stack_size);
void	arf_os_task_close(Int32 taskId);
Int32	arf_os_lock_open(ARE_Bool status); //ARE_TRUE: ½âËø×´Ì¬£¬ARE_FALSE: ¼ÓËø×´Ì¬
void	arf_os_lock_close(Int32 lock);
void	arf_os_lock_release(Int32 lock);
void	arf_os_lock_lock(Int32 lock);
void	arf_os_lock_wait(Int32 lock);
ARE_Bool arf_os_message_send(Int32 taskId, areos_msg_s *msg);
ARE_Bool arf_os_message_recv(Int32 taskId, areos_msg_s *msg);
void	arf_os_task_delay(Int32 ms);

#ifdef __cplusplus
}
#endif

#endif

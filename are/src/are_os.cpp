#include <windows.h>
#include "..\inc\are_typedef.h"
#include "..\inc\are_os.h"
#include "..\inc\are_io.h"

#define MSG_QUEUE_SIZE 100

enum{
	MSGID_Task_Work = 0xF0,
	MSGID_Task_Exit
};

typedef struct
{
	Int32 len;
	Int32 in, out;
	areos_msg_s q[MSG_QUEUE_SIZE];
	Int32 lock;
	Int32 ce;
}are_msg_queue_s;

typedef struct 
{
	void * handle;
	Int32 id;
	are_msg_queue_s msg_q;
	ARE_Bool exit;
}are_task_s;

static Int32 g_media_task_id = 0;

static ARE_Bool arf_os_task_isexit(Int32 taskId)
{
	are_task_s *task = (are_task_s *)taskId;
	return task->exit;
}

static void arf_os_media_task_proc( Int32 param1, Int32 param2 )
{
	Int32 taskid = *((Int32 *)param1);
	areos_msg_s msg;

	while(!arf_os_task_isexit(taskid))
	{
		arf_os_message_recv(taskid, &msg);
		switch(msg.id)
		{
		case MSGID_Task_Work:
			msg.proc( msg.param1, msg.param2 );
			break;
		case MSGID_Task_Exit:
			return;
		default:
			return;
		}
	}
	ARF_Trace("quit: arf_os_media_task_proc\n");
}
void arf_os_create_media_task(void)
{
   g_media_task_id = arf_os_task_open( arf_os_media_task_proc, (void *)&g_media_task_id, 4*1024 );
}

Int32 arf_os_task_open(areos_proc_f proc, void *param, Int32 stack_size)
{
	DWORD thread_id;
	are_task_s *task = (are_task_s *)ARF_Malloc( sizeof(are_task_s) );
	arf_io_memset(&task->msg_q, 0, sizeof(task->msg_q));
	task->msg_q.lock = arf_os_lock_open(ARE_FALSE);//缺省为加锁
	//task->msg_q.ce = arf_os_lock_open();
	//arf_os_lock_release(task->msg_q.ce);

	HANDLE hThread = CreateThread(NULL, stack_size, (LPTHREAD_START_ROUTINE)proc, param, 0, &thread_id); 
	task->handle = (void *)hThread;
	//SetThreadPriority(hThread, priority);
	ResumeThread(hThread);

	return (Int32)task;
}

void arf_os_task_close(Int32 taskId)
{
	are_task_s *task = (are_task_s *)taskId;
	task->exit = ARE_TRUE;
	arf_os_lock_release(task->msg_q.lock);
//	TerminateThread(task->handle, 0x1);//有时出错，故去掉-lijun
	WaitForSingleObject((HANDLE)task->handle,10);
	CloseHandle((HANDLE)task->handle);
	arf_os_lock_close(task->msg_q.lock);
	//arf_os_lock_close(task->msg_q.ce);
	ARF_Free( task );
}

Int32 arf_os_lock_open(ARE_Bool status)
{
	return (Int32)CreateSemaphore(NULL, status ? 1 : 0, 1, NULL);
}

void arf_os_lock_close(Int32 lock)
{
	CloseHandle((HANDLE)lock);
}

void arf_os_lock_release(Int32 lock)
{
	ReleaseSemaphore((HANDLE)lock, 1, NULL);
}

void arf_os_lock_lock(Int32 lock)
{
	WaitForSingleObject((HANDLE)lock, 0);
}

void arf_os_lock_wait(Int32 lock)
{
	WaitForSingleObject((HANDLE)lock, INFINITE);
}
ARE_Bool arf_os_message_send(Int32 taskId, areos_msg_s *msg)
{
	are_task_s *task = (are_task_s *)taskId;
	//CriticalEnter lock(task->msg_q.ce);
	if(task->msg_q.len<MSG_QUEUE_SIZE)
	{
		Int32 in = task->msg_q.in;
		arf_io_memcpy(&task->msg_q.q[in], msg, sizeof(areos_msg_s));
		in++;
		if(in>=MSG_QUEUE_SIZE)
			in = 0;
		task->msg_q.in = in;
		task->msg_q.len ++;
		arf_os_lock_release(task->msg_q.lock);		
	}
	else
	{
		ARF_Assert(0, "arf_os_message_send: queue overflow\n");
		return ARE_FALSE;
	}

	return ARE_TRUE;
}
ARE_Bool arf_os_message_recv(Int32 taskId, areos_msg_s *msg)
{
	are_task_s *task = (are_task_s *)taskId;
	if(task->msg_q.len==0)
	{
		arf_os_lock_lock(task->msg_q.lock);
		arf_os_lock_wait(task->msg_q.lock);
	}
	if( task->exit )
	{
		msg->id = MSGID_Task_Exit;
		return ARE_FALSE;
	}
	//临界区
	{
		//CriticalEnter lock(task->msg_q.ce);
		Int32 out = task->msg_q.out;
		arf_io_memcpy(msg, &task->msg_q.q[out], sizeof(areos_msg_s));
		out++;
		if(out>=MSG_QUEUE_SIZE)
			out = 0;
		task->msg_q.out = out;
		task->msg_q.len --;
	}
	return ARE_TRUE;
}

void arf_os_task_delay(Int32 ms)
{
	Sleep(ms);
}
typedef struct
{
	areos_proc_f cb;
	Int32 param1;
	Int32 param2;
}iyou_win_relay_s;



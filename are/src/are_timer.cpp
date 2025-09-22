#include <windows.h>
#include "..\inc\are_inc.h"

typedef struct _are_timer_s
{
	Int32				id;
	Int32				msticks;
	Int32				delta, delta0, tick0;
	are_timer_proc_f	func;
	Int32				param;
	struct _are_timer_s	*next;
}are_timer_s;
static are_timer_s *g_timer_list = 0;

static void timer_append(are_timer_s *s)
{
	s->next = g_timer_list;
	g_timer_list = s;
}

static void timer_remove(are_timer_s *s)
{
	are_timer_s *p;
	for(p = g_timer_list; p && p != s && p->next != s; p = p->next);
	if(p)
	{
		(p == s ? g_timer_list : p->next) = s->next;
	}
}

static ARE_Bool is_timer_available(are_timer_s *s)
{
	are_timer_s *p;
	for(p = g_timer_list; p && p != s; p = p->next);
	return p != 0;
}

static are_timer_s *get_timer(Int32 id)
{
	are_timer_s *p;
	for(p = g_timer_list; p && p->id != id; p = p->next);
	return p;
}

static void CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime)
{
	are_timer_s *timer = get_timer(idEvent);
	if(!is_timer_available(timer))
		return;

	Int32 tick0 = timer->tick0;
	Int32 tick1 = arf_sys_get_tick_count();
	Int32 delta0 = timer->delta0;
	if(tick1-tick0>timer->delta)
		delta0 -= 5;
	else if(tick1-tick0<timer->delta)
		delta0 += 2;
	if(delta0<=0)
		delta0 = 1;
	timer->delta0 = delta0;
	timer->tick0 = tick1;
	timer->id = (Int32)SetTimer(0, (UINT_PTR)timer, delta0, (TIMERPROC)TimerProc);
	timer->func(timer->param);
}

Int32 arf_tm_open(UInt32 millisec, are_timer_proc_f cb, Int32 param)
{
	are_timer_s *timer = (are_timer_s*)ARF_Malloc(sizeof(are_timer_s));
	timer->id = (Int32)SetTimer(0, (UINT_PTR)timer, millisec, (TIMERPROC)TimerProc);
	timer->delta = timer->delta0 = millisec;
	timer->tick0 = 0;
	timer->func = cb;
	timer->msticks = 0;
	timer->param = param;
	timer_append(timer);
	return (Int32)timer;
}

void arf_tm_close(Int32 timerid)
{
	are_timer_s *timer = (are_timer_s*)timerid;
	if(!is_timer_available(timer))
		return;
	timer_remove(timer);
	KillTimer(0, timer->id);
	ARF_Free(timer);
}

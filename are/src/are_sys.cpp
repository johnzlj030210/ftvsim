#include <windows.h>
#include "..\inc\are_typedef.h"
#include "..\inc\are_sys.h"
#include "..\inc\are_io.h"


ARE_Bool arf_sys_convert_time_from_seconds(UInt32 seconds,ARE_Date *pDate)
{
    ARF_Assert(0<(Int32)pDate, "[arf_sys_convert_time_from_seconds assert]pDate\n");

    return ARE_FALSE;        
}

typedef struct
{
	Int32 max;
	UInt16 msg[1000];
	are_input_handler_f callback;
}iyou_input_s;

ARE_Bool arf_sys_get_time(ARE_Date* time)
{
	ARF_Assert(time != 0, "arf_sys_get_times");
	SYSTEMTIME tm;
	GetLocalTime(&tm);
	time->year = tm.wYear;
	time->mon = tm.wMonth;
	time->day = tm.wDay;
	time->hour = tm.wHour;
	time->min = tm.wMinute;
	time->sec = tm.wSecond;
	return ARE_TRUE;
}

Int32 arf_sys_get_tick_count(void)
{
	return GetTickCount();
}

Int32 arf_sys_get_exec_filename(ARE_WStr filename)
{
	return !GetModuleFileNameW(NULL, filename, MAX_PATH);
}
void arf_sys_srand(UInt32 seed)
{
	srand(seed);
}

UInt32 arf_sys_rand(void)
{
    return rand();
}

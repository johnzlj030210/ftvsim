#include <stdio.h>
#include <stdarg.h>
#include "..\inc\are_inc.h"

#define ARG_MAX		32

static Int32 va_list_convert(ARE_Str fmt, va_list params, Int32 max_count, void **val)
{
	Int32 val_count = 0;
	Int32 mask = 0;
    
	while(*fmt)
	{
		if(*fmt == '%')
		{			
			if(fmt[1] == '%')
				fmt++;
			else if(fmt[1] != '\0')
			{
				if(fmt[1] == 's')
					mask |= 1 << val_count;
				val_count++;
			}
		}
		fmt++;
	}
    if(val_count > max_count)
		;//error
    
    for(Int32 i = 0; i < val_count; i++)
    {
    	val[i] = va_arg(params, void*);
    }
    return mask;
}

static void sprintf_trace_w(ARE_WStr s, ARE_WStr fmt, va_list params)
{
	static Int8 f[300];
	arf_ch_ucs2_to_utf8((UInt16*)fmt, 0, (UInt8*)f, 300);

	void *val[ARG_MAX] = {0};	
	Int32 mask = va_list_convert(f, params, ARG_MAX, val);

	for(Int32 i=0; i<ARG_MAX; i++)
	{
		if(mask & (1 << i))
		{
			Int32 len = arf_io_strlen_w((ARE_WStr)val[i]) + 1;
			Int8 *p = (Int8*)ARF_Malloc(len*3);
			arf_ch_ucs2_to_utf8((UInt16*)val[i], 0, (UInt8*)p, len*3);
			val[i] = p;
		}
	}

	static Int8 str[600];
	arf_io_sprintf_internal(str, f, val);
	if(s)
		arf_ch_utf8_to_ucs2((UInt8*)str, 0, (UInt16*)s, 1200);
	else
		arf_io_trace_w_internal(str);

	for(Int32 i=0; i<ARG_MAX; i++)
	{
		if(mask & (1 << i))
			ARF_Free(val[i]);
	}
}

void arf_io_trace(ARE_Str fmt, ...)
{
	static Int8 buf[500];
	va_list params;
	va_start(params, fmt);
	vsprintf(buf, fmt, params);
	arf_io_trace_internal(buf);
	va_end(params);
}

void arf_io_trace_w(ARE_WStr fmt, ...)
{
	va_list params;
	va_start(params, fmt);
	sprintf_trace_w(0, fmt, params);
	va_end(params);
}

void arf_io_assert(ARE_Bool exp, ARE_Str fmt/*=0*/, ...)
{
	if(!exp)
	{
		static Int8 buf[200] = {0};
		arf_io_strcpy((ARE_Str)buf, "Assertion - ");
		if(fmt)
		{
			Int32 len = arf_io_strlen((ARE_Str)buf);
			va_list params;
			va_start(params, fmt);
			vsprintf(buf+len, fmt, params);
			va_end (params);
		}
		else
			arf_io_strcat((ARE_Str)buf, "\n");
		arf_io_trace_internal(buf);
		arf_io_assert_internal();
	}
}

void arf_io_assert_w(ARE_Bool exp, ARE_WStr fmt, ...)
{
	if(!exp)
	{
		static UInt16 buf[200] = {0};
		if(fmt)
		{
			va_list params;
			va_start(params, fmt);
			arf_io_strcpy_w((ARE_WStr)buf, L"Assertion - ");
			arf_io_strcat_w((ARE_WStr)buf, fmt);
			sprintf_trace_w(0, (ARE_WStr)buf, params);
			va_end (params);
		}
		else
		{
			arf_io_trace_w(L"Assertion - \n");
		}
		arf_io_assert_internal();
	}
}

#include <stdio.h>
#include <windows.h>
#include <assert.h>
#include "..\inc\are_typedef.h"
#include "..\inc\are_inc.h"
#include "..\inc\are_stdplus.h"

void arf_io_trace_internal(ARE_Str msg)
{
	OutputDebugStringA((LPCSTR)msg);
}

void arf_io_trace_w_internal(ARE_Str msg)
{
	static UInt16 s[600];
	arf_ch_utf8_to_ucs2((UInt8*)msg, 0, s, sizeof(s));
	OutputDebugStringW((LPCWSTR)s);
}

void arf_io_assert_internal(void)
{
	//assert(0);
}

void arf_io_sprintf_internal(ARE_Str s, ARE_Str fmt, void **val)
{
	sprintf(s, fmt, val[0], val[1], val[2], val[3], val[4], val[5], val[6], val[7], val[8], val[9], val[10], 
		val[11], val[12], val[13], val[14], val[15], val[16], val[17], val[18], val[19], val[20], 
		val[21], val[22], val[23], val[24], val[25], val[26], val[27], val[28], val[29], val[30], val[31]);
}

static areio_malloc_stat_s g_ram_stat = {0};
static Int32 g_ram_lock = 0;

areio_malloc_stat_s* arf_io_get_malloc_stat(void)
{
	Int32 i;
	for(i = 0; i<sizeof(g_ram_stat.info)/sizeof(g_ram_stat.info[0]); i++)
	{
		if(g_ram_stat.info[i].ptr)
			ARF_Trace("Memory leakage: 0x%x, %s: ln-%d, size-%d\n",
			g_ram_stat.info[i].ptr,
			g_ram_stat.info[i].file,
			g_ram_stat.info[i].line,
			g_ram_stat.info[i].size);
	}
	return &g_ram_stat;
}

/*
 * 获得当前剩余RAM大小
 */
UInt32 arf_io_mem_leftsize(void)
{
	return 0x7fffffff;
}

void *arf_io_malloc(Int32 size, ARE_Str file, Int32 line)
{
	if(!size)
		return 0;
#ifdef ARE_DEBUG_VERSION
	size += 12;//header, tail
#endif
	Int32 leftsize = arf_io_mem_leftsize();
	if(size>leftsize)//内存不够
	{
		ARF_Assert(0, "arf_io_malloc memory not enough: %d-%d\n", size, leftsize);
		return 0;
	}
	void *buf = malloc(size);
	if(buf)
		memset(buf, 0, size);
#ifdef ARE_DEBUG_VERSION
	if(buf)
	{
		//防止线程冲突
		CriticalEnter lock(g_ram_lock);
		Int32 size1 = size-12;
		UInt8 *buf1 = (UInt8*)buf;//防过界标志
		UInt8 *buf2 = buf1 + 4;   //info index
		UInt8 *buf3 = buf2 + 4;   //返回指针
		UInt8 *buf4 = buf3 + size1;//防过界标志
		buf = (void*)buf3;
		//防过界标志
		arf_io_memcpy(buf1, (void*)"flag", 4);
		//info
		Int32 i;
		for(i=sizeof(g_ram_stat.info)/sizeof(g_ram_stat.info[0])-1; i>=0 && g_ram_stat.info[i].ptr; i--);
		if(i >= 0)
		{
			arf_io_strcpy(g_ram_stat.info[i].file, //file字符串可能为空
				file + arf_io_strlen(file) - ARE_MIN(arf_io_strlen(file), sizeof(g_ram_stat.info[i].file)-1));
			g_ram_stat.info[i].line = line;
			g_ram_stat.info[i].size = size1;
			g_ram_stat.info[i].ptr = buf3;
		}
		else
		{
			ARF_Assert(0, "RAM STAT ERROR: arf_io_malloc - g_ram_stat.info\n");
		}
		arf_io_memcpy(buf2, (void*)&i, 4);
		arf_io_memcpy(buf4, (void*)"flag", 4);	
		g_ram_stat.current += size1;//当前分配RAM
		g_ram_stat.malloc_count ++;//分配次数
		g_ram_stat.peak = ARE_MAX(g_ram_stat.peak, g_ram_stat.current);//内存峰值
	}
#endif
	return buf;
}

void arf_io_free(void* ptr)
{
#ifdef ARE_DEBUG_VERSION
	if(ptr)
	{
		//防止线程冲突
		CriticalEnter lock(g_ram_lock);
		Int32 size = 0;
		UInt8 *buf3 = (UInt8*)ptr;//返回指针
		UInt8 *buf2 = buf3 - 4;   //info index
		Int32 i;
		arf_io_memcpy((void*)&i, (void*)buf2, 4);
		ARF_Assert(i >= 0, "RAM STAT ERROR: arf_io_free - i\n");
		size = g_ram_stat.info[i].size;
		UInt8 *buf1 = buf2 - 4;   //防过界标志
		UInt8 *buf4 = buf3 + size;//防过界标志
		ptr = (void*)buf1;
		g_ram_stat.current -= size;//当前分配RAM
		g_ram_stat.free_count ++;		//释放次数
		if(i >= 0)
		{
			ARF_Assert(arf_io_streqln((ARE_Str)buf1, "flag", 4) && arf_io_streqln((ARE_Str)buf4, "flag", 4),
				"Memory overflow: 0x%x, %s, ln-%d, size-%d\n",
				buf3,
				g_ram_stat.info[i].file, 
				g_ram_stat.info[i].line, 
				g_ram_stat.info[i].size);
			arf_io_memset(&g_ram_stat.info[i], 0, sizeof(g_ram_stat.info[i]));
		}
	}
#endif
	if(ptr)
		free(ptr);
}

void *arf_io_realloc(void **p, Int32 copy_size, Int32 size, ARE_Str file, Int32 line)
{
	void *temp = ARF_Malloc(size, file, line);
	if(!temp)
		return 0;
	if(*p)
	{
		arf_io_memcpy(temp, *p, copy_size);
		ARF_Free(*p);
	}
	*p = temp;
	return temp;
}

void arf_io_memset(void *ptr, Int8 value, Int32 size)
{
	memset(ptr, value, size);
}

void arf_io_memcpy(void* dst, void* src, Int32 count)
{
	memcpy(dst, src, count);
}

Int32 arf_io_memcmp(const void *buf1,const void *buf2, UInt32 count)
{
    return memcmp(buf1, buf2, count);
}

void arf_io_memmove(void* dst, void* src, Int32 count)
{
	memmove( dst, src, count );
}

Int32 arf_io_atoi(ARE_Str s)
{
	return atoi(s);
}

Int32 arf_io_atoi_w(ARE_WStr s)
{
	return _wtoi(s);
}

void arf_io_upper_case(ARE_Str s)
{
	if(!s)
		return;
	_strupr_s(s, strlen(s));
}

void arf_io_upper_case_w(ARE_WStr s)
{
	if(!s)
		return;
	_wcsupr_s(s, wcslen(s));
}

void arf_io_lower_case(ARE_Str s)
{
	if(!s)
		return;
	_strlwr_s(s, strlen(s));
}

void arf_io_lower_case_w(ARE_WStr s)
{
	if(!s)
		return;
	_wcslwr_s(s, wcslen(s));
}

void arf_io_strcpy(ARE_Str dst, ARE_Str src)
{
	if(!dst || !src)
		return;
	strcpy(dst, src);
}

void arf_io_strcpy_w(ARE_WStr dst, ARE_WStr src)
{
	if(!dst || !src)
		return;
	wcscpy(dst, src);
}

void arf_io_strcpy_safe(ARE_Str dst, Int32 size, ARE_Str src)
{
	if(!dst || !src)
		return;
	strcpy_s(dst, size, src);
}

void arf_io_strcpy_safe_w(ARE_WStr dst, Int32 size, ARE_WStr src)
{
	if(!dst || !src)
		return;
	wcscpy_s(dst, size, src);
}

void arf_io_strncpy(ARE_Str dst, ARE_Str src, Int32 length)
{
	if(!dst || !src)
		return;
	strncpy(dst, src, length);
	dst[length] = 0;
}

void arf_io_strncpy_w(ARE_WStr dst, ARE_WStr src, Int32 length)
{
	if(!dst || !src)
		return;
	wcsncpy(dst, src, length);
	dst[length] = 0;
}

Int32 arf_io_strlen(ARE_Str s)
{
	if(!s)
		return 0;
	return strlen(s);
}

Int32 arf_io_strlen_w(ARE_WStr s)
{
	if(!s)
		return 0;
	return wcslen(s);
}

void arf_io_strcat(ARE_Str dst, ARE_Str src)
{
	if(!dst || !src)
		return;
	strcat(dst, src);
}

void arf_io_strcat_w(ARE_WStr dst, ARE_WStr src)
{
	if(!dst || !src)
		return;
	wcscat(dst, src);
}

ARE_Bool arf_io_streql(ARE_Str s1, ARE_Str s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return !strcmp(s1, s2);
}

ARE_Bool arf_io_streql_w(ARE_WStr s1, ARE_WStr s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return !wcscmp(s1, s2);
}

ARE_Bool arf_io_streqli(ARE_Str s1, ARE_Str s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return !_stricmp(s1, s2);
}

ARE_Bool arf_io_streqli_w(ARE_WStr s1, ARE_WStr s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return !_wcsicmp(s1, s2);
}

ARE_Bool arf_io_streqln(ARE_Str s1, ARE_Str s2, Int32 n)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return !strncmp(s1, s2, n);
}

ARE_Bool arf_io_streqln_w(ARE_WStr s1, ARE_WStr s2, Int32 n)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return !wcsncmp(s1, s2, n);
}

ARE_Bool arf_io_streqlni(ARE_Str s1, ARE_Str s2, Int32 n)
{
	if(!s1 || !s2)
		return 0;
	for(Int32 i=0; i<n; i++){
		Int8 str1 = s1[i];
		Int8 str2 = s2[i];
		if((str1<str2) && !(str1>='A' && str1<='Z' && (str2-str1 == 32)))
			return 0;
		else if((str1>str2) && !(str2>='A' && str2<='Z' && (str1-str2 == 32)))
			return 0;
	}
	return 1;
}

ARE_Bool arf_io_streqlni_w(ARE_WStr s1, ARE_WStr s2, Int32 n)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return !_wcsnicmp(s1, s2, n);
}

ARE_Bool arf_io_str_start_with(ARE_Str s1, ARE_Str s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return arf_io_streqln(s1, s2, strlen(s2));
}

ARE_Bool arf_io_str_start_with_w(ARE_WStr s1, ARE_WStr s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return arf_io_streqln_w(s1, s2, wcslen(s2));
}

ARE_Bool arf_io_str_end_with(ARE_Str s1, ARE_Str s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return arf_io_streql(s2, s1 + strlen(s1) - strlen(s2));
}

ARE_Bool arf_io_str_end_with_w(ARE_WStr s1, ARE_WStr s2)
{
	if(!s1 || !s2)
		return ARE_FALSE;
	return arf_io_streql_w(s2, s1 + wcslen(s1) - wcslen(s2));
}

Int32 arf_io_str_find(ARE_Str s1, ARE_Str s2)
{
	if(!s1 || !s2)
		return -1;
	Int8 *p = (Int8*)strstr(s1, s2);
	return p ? p - (Int8*)s1 : -1;
}

Int32 arf_io_str_find_w(ARE_WStr s1, ARE_WStr s2)
{
	if(!s1 || !s2)
		return -1;
	Int16 *p = (Int16*)wcsstr(s1, s2);
	return p ? p - (Int16*)s1 : -1;
}

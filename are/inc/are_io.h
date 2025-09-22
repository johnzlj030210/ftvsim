#ifndef _ARE_IO_H_
#define _ARE_IO_H_

#include <stdio.h>
#include "are_typedef.h"

#ifdef ARE_DEBUG_VERSION
#define ARF_Trace arf_io_trace
#define ARF_Assert arf_io_assert
#define ARF_TraceW arf_io_trace_w
#define ARF_AssertW arf_io_assert_w
#else
#define ARF_Trace(...) 
#define ARF_Assert(...) 
#define ARF_TraceW(...) 
#define ARF_AssertW(...)
#endif

#ifdef ARE_DEBUG_VERSION
#define ARF_Malloc(x)			arf_io_malloc(x, __FILE__, __LINE__)
#define ARF_Realloc(x, y, z)	arf_io_realloc(x, y, z, __FILE__, __LINE__)
#else
#define ARF_Malloc(x)			arf_io_malloc(x, 0, 0)
#define ARF_Realloc(x, y, z)	arf_io_realloc(x, y, z, 0, 0)
#endif
#define ARF_Free(x)				arf_io_free(x)

#define ARF_Sprintf			sprintf
#define ARF_Sscanf			sscanf
#define ARF_Swprintf		swprintf
#define ARF_Swscanf			swscanf

#ifdef __cplusplus
extern "C" {
#endif

void arf_io_trace_internal(ARE_Str msg);
void arf_io_trace_w_internal(ARE_Str msg);
void arf_io_assert_internal(void);
void arf_io_sprintf_internal(ARE_Str s, ARE_Str fmt, void **val);
	
/**
 * 输出调试信息。
 *
 * @param fmt		格式化字符串，使用C的printf格式。
 * @param ...		可变参数。
 */
void arf_io_trace(ARE_Str fmt, ...);
void arf_io_trace_w(ARE_WStr fmt, ...);

/**
 * 断言
 *
 * @param s			判断条件，不为0时打印。
 * @param fmt		格式化字符串，使用C的printf格式。
 * @param ...		可变参数。
 */
#ifdef __cplusplus
void arf_io_assert(ARE_Bool exp, ARE_Str fmt=0, ...);
void arf_io_assert_w(ARE_Bool exp, ARE_WStr fmt=0, ...);
#else
void arf_io_assert(ARE_Bool exp, ARE_Str fmt, ...);
void arf_io_assert_w(ARE_Bool exp, ARE_WStr fmt, ...);
#endif

/**
 * 内存分配的统计结果。
 */
typedef struct 
{
	Int32 malloc_count; //内存分配函数的总调用次数
	Int32 free_count; //内存释放函数的总调用次数。
	Int32 current; //当前内存占用量
	Int32 peak; //最大内存占用量
	Int32 fail_times; //内存分配失败次数
	Int32 max_fail_size; //最大内存分配失败的块
	Int32 avail_heap_size; //当前剩余堆的容量
	struct 
	{
		Int8 file[30];
		Int32 line;
		Int32 size;
		void *ptr;
	} info[4*256];
} areio_malloc_stat_s;


/**
 * 获得当前内存管理子系统的统计数据。当分区内存管理功能启用后，返回
 * 激活分区的内存统计数据。
 */
areio_malloc_stat_s* arf_io_get_malloc_stat(void);

/*
 * 获得当前剩余RAM大小
 */
UInt32 arf_io_mem_leftsize(void);

/**
 * 分配内存，并且将新分配到的内存清0。
 *
 * @param size			要分配的字节数。
 *
 * @return				新分配到的内存指针，返回NULL表示分配失败。
 */
void *arf_io_malloc(Int32 size, ARE_Str file, Int32 line);//, ARE_WStr file, UInt32 line);

/**
 * 重新分配内存，如果给定的内存长度小于原有内存长度，系统不做任何
 * 操作，否则把给定的内存扩大到给定长度，内存中的数据继续保留。
 *
 * @param p				要重新分配的内存指针。
 * @param size			新的长度。
 *
 * @return				返回NULL表示重新分配失败，给定的内存指针
 *						指向的内存不释放，否则返回扩展后的内存
 *						指针。
 */
void *arf_io_realloc(void **p, Int32 copy_size, Int32 size, ARE_Str file, Int32 line);//, ARE_WStr file, UInt32 line);

/**
 * 释放内存。
 *
 * @param ptr			被释放的内存指针，必须由arf_io_malloc()所分配。
 */
void arf_io_free(void* ptr);//, ARE_WStr file, UInt32 line);

/**
 * 清内存
 */
void arf_io_memset(void *ptr, Int8 value, Int32 size);

/**
 * 内存拷贝，类似于C库的memcpy函数。
 *
 * @param dst		目标地址。
 * @param src		源地址。
 * @param count		要拷贝的字节数。
 */
void arf_io_memcpy(void* dst, void* src, Int32 count);

void arf_io_memmove(void* dst, void* src, Int32 count);

/**
 * 比较两个字符串一定长度内是否相等。
 *
 * @param buf1     需要比较的第一个字符串。
 * @param buf2     需要比较的第二个字符串。
 * @param count    需要比较的长度。
 */
Int32 arf_io_memcmp(const void *buf1,const void *buf2, UInt32 count);

/**
 * 把数字格式字符串转换为整型数，如果字符串中出现a-f字符则
 * 执行十六进制格式数字转换，否则执行十进制格式数字转换。
 *
 * @param s			要转换的字符串。
 *
 * @return			返回-1表示转换失败，否则返回结果。
 */
Int32 arf_io_atoi(ARE_Str s);
Int32 arf_io_atoi_w(ARE_WStr s);

/**
 * 把源字符串中的小写字母转换为大写字母。
 *
 * @param s			字符串缓冲区
 */
void arf_io_upper_case(ARE_Str s);
void arf_io_upper_case_w(ARE_WStr s);

/**
 * 把源字符串的大写字母转换为小写字母。
 *
 * @param s			字符串缓冲区
 */
void arf_io_lower_case(ARE_Str s);
void arf_io_lower_case_w(ARE_WStr s);

/**
 * UCS2编码字符串拷贝。
 */
void arf_io_strcpy(ARE_Str dst, ARE_Str src);
void arf_io_strcpy_w(ARE_WStr dst, ARE_WStr src);

/**
 * 安全UCS2字符串拷贝。这是wstrcpy的保护版本，当目标串没有足够空间存放源串
 * 内容时则自动裁剪多出部分。
 *
 * @param dest			目标字符串指针。
 * @param size			目标字符串的最大长度，以UCS2字符为单位。
 * @param src			源字符串指针。
 *
 * @return				实际拷贝的UCS2字符个数。
 */
void arf_io_strcpy_safe(ARE_Str dst, Int32 size, ARE_Str src);
void arf_io_strcpy_safe_w(ARE_WStr dst, Int32 size, ARE_WStr src);

/**
 * 从源串拷贝n个字符到目标串，拷贝结束后自动在目标串尾部加上'\x0'，应用程序
 * 必须保证目标串有足够空间存放n+1个字符空间（包括尾部的'\x0'）。
 *
 * @param dst			目标串指针。
 * @param src			源串指针。
 * @param length		拷贝的字符个数。
 *
 * @return				拷贝的字符个数。
 */
void arf_io_strncpy(ARE_Str dst, ARE_Str src, Int32 length);
void arf_io_strncpy_w(ARE_WStr dst, ARE_WStr src, Int32 length);

/**
 * 计算以\0结尾的UCS2字符串长度。
 */
Int32 arf_io_strlen(ARE_Str s);
Int32 arf_io_strlen_w(ARE_WStr s);

/**
 * UCS2编码字符串追加。
 */
void arf_io_strcat(ARE_Str dst, ARE_Str src);
void arf_io_strcat_w(ARE_WStr dst, ARE_WStr src);

/**
 * UCS2字符串比较。
 *
 * @param str_1			字符串1。
 * @param str_2			字符串2。
 *
 * @return				返回ARE_TRUE表示两个字符串内容相同，否则返回ARE_FALSE。
 */
ARE_Bool arf_io_streql(ARE_Str s1, ARE_Str s2);
ARE_Bool arf_io_streql_w(ARE_WStr s1, ARE_WStr s2);

/**
 * 比较两个字符串内容是否一致，字符串中的字母大小写不敏感。
 *
 * @param s1			字符串一。
 * @param s2			字符串二。
 *
 * @return				返回ARE_TRUE表示两个字符串内容相同，否则返回ARE_FALSE。
 */
ARE_Bool arf_io_streqli(ARE_Str s1, ARE_Str s2);
ARE_Bool arf_io_streqli_w(ARE_WStr s1, ARE_WStr s2);

/**
 * 比较两个字符串前 n 个字符内容是否一致。
 *
 * @param s1			字符串一。
 * @param s2			字符串二。
 *
 * @return				返回ARE_TRUE表示两个字符串前 n 个字符内容相同，否则返回ARE_FALSE。
 */
ARE_Bool arf_io_streqln(ARE_Str s1, ARE_Str s2, Int32 n);
ARE_Bool arf_io_streqln_w(ARE_WStr s1, ARE_WStr s2, Int32 n);

/**
 * 比较两个字符串前 n 个字符内容是否一致，字符串中的字母大小写不敏感。
 *
 * @param s1			字符串一。
 * @param s2			字符串二。
 *
 * @return				返回ARE_TRUE表示两个字符串内容相同，否则返回ARE_FALSE。
 */
ARE_Bool arf_io_streqlni(ARE_Str s1, ARE_Str s2, Int32 n);
ARE_Bool arf_io_streqlni_w(ARE_WStr s1, ARE_WStr s2, Int32 n);

/**
 * 判断A串是否以B串开头。
 *
 * @param a				被检查字符串指针。
 * @param b				起始串指针。
 *
 * @return				返回ARE_TRUE表示两个字符串内容相同，否则返回ARE_FALSE。
 */
ARE_Bool arf_io_str_start_with(ARE_Str s1, ARE_Str s2);
ARE_Bool arf_io_str_start_with_w(ARE_WStr s1, ARE_WStr s2);

/**
 * 判断字符串是否以给定字符串结尾。
 *
 * @param s1			被检查的字符串。
 * @param s2			结尾字符串。
 *
 * @return				如果s1以s2结尾则返回ARE_TRUE，否则返回ARE_FALSE结果。
 */
ARE_Bool arf_io_str_end_with(ARE_Str s1, ARE_Str s2);
ARE_Bool arf_io_str_end_with_w(ARE_WStr s1, ARE_WStr s2);

/**
 * 判断A串是否包含B串。
 *
 * @param a				被检查字符串指针。
 * @param b				起始串指针。
 *
 * @return				a中出现b的位置，若返回-1则a中不含b。
 */
Int32 arf_io_str_find(ARE_Str s1, ARE_Str s2);
Int32 arf_io_str_find_w(ARE_WStr s1, ARE_WStr s2);

#ifdef __cplusplus
}
#endif

#endif

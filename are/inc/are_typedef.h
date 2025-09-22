#ifndef _ARE_TYPEDEFINE_H_
#define _ARE_TYPEDEFINE_H_

//基本数据类型
typedef char				Int8;
typedef short				Int16;
typedef int					Int32;
typedef long long			Int64;
typedef unsigned char		UInt8;
typedef unsigned short		UInt16;
typedef unsigned int		UInt32;
typedef unsigned long long	UInt64;

typedef Int8			*ARE_Str;//ascii
typedef wchar_t 		*ARE_WStr;//ucs2
typedef int				ARE_Bool;
#define	ARE_FALSE	0
#define ARE_TRUE	1

#define ARE_MIN(a, b)		((a)<(b)? (a) : (b))	
#define ARE_MAX(a, b)		((a)>(b)? (a) : (b))	
#define ARE_ABS(a)			((a)>=0? (a) : (-(a)))

typedef struct 
{
	Int32 year;		/* 年份。			*/
	Int32 mon;		/* 月份，从1开始。	*/
	Int32 day;		/* 天，从1开始。	*/
	Int32 hour;		/* 小时，24小时制。	*/
	Int32 min;		/* 分钟。			*/
	Int32 sec;		/* 秒。				*/
} ARE_Date;

#endif


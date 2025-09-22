#ifndef _ARE_STDLIB_H_
#define _ARE_STDLIB_H_

#include "are_typedef.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 把块读写模式转换为流读写模式的缓存结构。
 */
/*
typedef struct
{
	Int32 eof;					// 流结束标志。			
	Int32 avail;				// 流中还有数据标志。	
	Int32 count;				// 流剩余字节个数。		
	UInt8 buf[ARE_CACHE_SIZE];	// 缓冲区。				
}arestd_cache_s;
*/
/**
 * 创建流读写设备。
 */
Int32 arf_std_cache_create(Int32 cache_size);
/**
 * 释放流读写设备。
 */
void arf_std_cache_free(Int32 cacheHandle);
/**
 * 向流缓存中写入数据。arf_std_cache_write()和arf_std_cache_read()函数为应用程序提供了
 * 流读写模式，SOCKET和C的文件读写函数都提供了块读写模式，没有提供流读写模式。
 * 系统通过这两个缓存读写函数把内存块转换为流，应用程序把数据写入缓冲后，
 * arf_std_cache_read()函数可以以流的方式向应用程序提供数据。arf_std_cache_write()
 * 用于向缓冲写入数据，如果写入的数据块长度大于缓存可用内存长度，系统只读取
 * 缓存能够容纳的字节数，多余部分会自动丢弃，程序员应当使用
 * arf_std_cache_get_free_space()函数获取缓存可用空间长度。
 *
 * @param cache			流缓存指针。
 * @param buf			要写入的数据块指针。
 * @param buf_len		要写入的数据块字节长度，小于0则表示没有更多数据可以
 *						写入，此时流缓冲的EOF标志位会被自动置起，arf_std_cache_read()
 *						将一直返回-1表示流管道已经关闭。
 *
 * @return				实际写入的字节数。
 */
Int32 arf_std_cache_write(Int32 cacheHandle, void *buf, Int32 len);

/**
 * 从流缓冲中读入一定数量的字节。
 *
 * @param cache			流缓冲指针。
 * @param buf			读入数据的内存块指针。
 * @param buf_size		读入数据的内存块容量。
 * @param len			要读取的字节数。
 * 
 * @return				实际读入的字节数，返回0表示流管道已经关闭，缓冲之中没有
 *						更多数据可读。
 */
Int32 arf_std_cache_read(Int32 cacheHandle, void *buf, Int32 len);

/**
 * 从流缓冲中读入一个字符，指针不发生变化。
 *
 * @param cache			流缓冲指针。
 * @param ch			要读入的字符指针。
 *
 * @return				返回ARE_TRUE表示读成功，否则为失败。
 */
ARE_Bool arf_std_cache_read_char(Int32 cacheHandle, UInt8 *ch);

/**
* 从流缓冲中读入n个字符，指针不发生变化。
*
* @param cache			流缓冲指针。
* @param ch			要读入的字符指针。
* @param len        要读入的字符长度。
* @return				返回ARE_TRUE表示读成功，否则为失败。
*/
Int32 arf_std_cache_read_num(Int32 cacheHandle, UInt8 *buf, Int32 len);

/**
 * 获得流缓冲可用空间长度。
 * 
 * @param cache			流缓冲指针。
 *
 * @return				返回流缓冲可用空间的字节数。
 */
Int32 arf_std_cache_get_free_space(Int32 cacheHandle);

/**
 * 获得流缓冲数据长度。
 * 
 * @param cache			流缓冲指针。
 *
 * @return				返回流缓冲现有数据的字节数。
 */
Int32 arf_std_cache_get_count(Int32 cacheHandle);

/**
 * 清空流缓冲。
 * 
 * @param cache			流缓冲指针。
 *
 */
void arf_std_cache_reset(Int32 cacheHandle);

/**
 * 从流缓冲中获得当前可读/可写的连续内存。
 * 
 * @param size			返回连续内存的长度字节数。
 * @param rw			1-可读，2-可写。
 *
 * @return				返回可读/可写的连续内存的指针。
 */
UInt8 *arf_std_cache_get_buffer(Int32 cacheHandle, Int32* size, ARE_Bool rw);

/**
 * 从流缓冲当前可读数据丢弃指定数量的数据，或从当前可写数据增加指定字节数
 * 
 * @param size			丢弃的可读数据的字节数。
 * @param rw			1-可读，2-可写。
 *
 * @return				返回可读/可写的连续内存的指针。
 */
void arf_std_cache_pump(Int32 cacheHandle, Int32 size, ARE_Bool rw);

/**
 * 动态数组。
 */
/*
typedef struct 
{
	Int32 block_size;//数组中每个结构体的长度
	Int32 init_size;//初始数组长度
	Int32 inc_size;//每次增加的记录个数
	Int32 count;//数组中已有数据的下标个数
	Int32 capacity;//数组中的下标个数
	void  *ptr;//动态数组的开始指针
} arestd_dyn_array_s;
*/

/**
 * 创建动态数组。动态数组是一个不定长的数组，当程序员向其加入新的记录时能够自动增长。
 * 动态数组在创建时会有一个初始化容量，在需要增加内存以存放新纪录时，动态数据会自动
 * 按照一个固定增长量扩大。动态数组是一个结构数组，程序员必须指明存放其中的结构体尺寸。
 *
 * @param init_size			动态数组的初始化长度。
 * @param inc_size			动态数组需要扩大以存放新纪录时的固定增长量。
 * @param block_size		存放在动态数组中的结构体长度。
 *
 * @return			STACK句柄
 */
Int32 arf_std_dyn_array_create(Int32 init_size, Int32 inc_size, Int32 block_size);

/**
 * 向动态数组增加新数据，新的数据被追加到数组的尾部。
 *
 * @param arrayhandle		动态数组句柄。
 * @param data				要增加的数据指针。
 *
 * @return				返回ARE_TRUE表示成功，否则为失败。
 */
ARE_Bool arf_std_dyn_array_add(Int32 arrayhandle, void* data);

/**
 * 从动态数组中删除给定下标。
 *
 * @param arrayhandle		动态数组句柄。
 * @param idx				下标。
 *
 * @return				返回ARE_TRUE表示成功，否则为失败。
 */
ARE_Bool arf_std_dyn_array_del(Int32 arrayhandle, Int32 idx);

/**
 * 删除动态数组中所有的下标。
 *
 * @param arrayhandle		动态数组句柄。
 *
 * @return				返回ARE_TRUE表示成功，否则为失败。
 */
ARE_Bool arf_std_dyn_array_del_all(Int32 arrayhandle);

/**
 * 释放动态数组所占用的内存资源。
 *
 * @param arrayhandle		动态数组句柄。
 */
void arf_std_dyn_array_free(Int32 arrayhandle);

/**
 * 创建基于数组的栈结构，该栈的容量不能动态增长。在不使用堆栈的时候应该调用
 * arf_std_stack_destroy销毁该堆栈，释放资源。
 * 
 * @param capacity			栈的容量，基于数组的stack实现该容量是不会动态增加的。
 *							一旦创建了stack，那么该容量是不可变的，在入栈的元素
 *							已经达到了capability的值，再调用arf_std_stack_push将返回
 *							一个失败。
 * @param block_size		存放在栈中的结构体长度。
 * @return					STACK句柄，指向客户程序的一个Int32变量
 */
Int32 arf_std_array_stack_create(Int32 capacity, Int32 block_size);

/**
 * 创建一个基于链表的栈结构，该栈的容量是能够动态增加的。在不使用堆栈的时候应该调用
 * arf_std_stack_destroy销毁该堆栈，释放资源。
 * 
 * 
 * @param capacity			创建栈的时候初始容量。
 * @return					STACK句柄，指向客户程序的一个Int32变量
 */
Int32 arf_std_linked_stack_create(Int32 capacity, Int32 block_size);

/**
 * 测试STACK是否为空，栈是否有元素。
 * 
 * @param					stackHandle	创建栈的时候得到句柄。			
 * @return					TRUE 表示该栈结构是空。
 *							FALSE 表示该栈结构为非空。
 */
ARE_Bool arf_std_stack_is_empty(Int32 stackHandle);

/**
 * 元素入栈操作。
 * 
 * @return				STACK_OPERATE_SUCCESS表示入栈成功。
 *						ARE_FALSE表示入栈失败，堆栈已满了。
 */
ARE_Bool arf_std_stack_push(Int32 stackHandle, void* ptr);

/**
 * 元素出栈操作。
 *
 */
void *arf_std_stack_popup(Int32 stackHandle);

/**
 * 得到堆栈下一个出栈的元素，但是该元素还在堆栈内。
 *
 */
ARE_Bool arf_std_stack_peek(Int32 stackHandle, void** ptr);

/**
 * 清除现有堆栈内的所有内容，但是不销毁该堆栈。如果调用
 * 本函数后马上调用arf_std_stack_peek或arf_std_stack_popup将会发生
 * 错误。
 * 
 */
void arf_std_stack_reset(Int32 stackHandle);

/**
 * 在堆栈里是否存在指定的元素。
 * 
 * @return				TRUE 表示存在。
 *						FALSE 表示不存在。
 */
ARE_Bool arf_std_stack_is_exist(Int32 stackHandle, void* ptr);

/**
 * 销毁堆栈。释放堆栈占用的资源，如果堆栈里有元素，不会
 * 修改元素内容。对于不使用的堆栈都应该调用本函数来释放资源。
 * 如果在应用里创建了堆栈，在调用vm_exit_app退出出应用前都
 * 应该释放在应用程序里创建的堆栈来释放资源。
 *
 */
void arf_std_stack_destroy(Int32 stackHandle);

void arf_std_list_add(void *h, void *p);
void arf_std_list_del(void *h, void *p);
ARE_Bool arf_std_list_exist(void *h, void *p);
void *arf_std_list_next(void *p);

#ifdef __cplusplus
}
#endif

#endif

#include "..\inc\are_inc.h"

typedef struct
{
    UInt8   *buffer;
	Int32	size;
    Int32   write;           
    Int32   read;   
	Int32	count;
	Int32	lock;
}are_fifo_s;


Int32 arf_std_cache_create(Int32 cache_size)
{
	are_fifo_s *fifo = (are_fifo_s*)ARF_Malloc(sizeof(are_fifo_s));
	fifo->buffer = (UInt8*)ARF_Malloc(cache_size);
	fifo->size = cache_size;
	fifo->read  = 0;
	fifo->write = 0;
	fifo->count = 0;
//	fifo->lock = arf_os_lock_open(ARE_TRUE);
	return (Int32)fifo;
}
void arf_std_cache_free(Int32 cacheHandle)
{
	are_fifo_s *fifo = (are_fifo_s *)cacheHandle;
//	arf_os_lock_close(fifo->lock);
	ARF_Free(fifo->buffer);
	ARF_Free(fifo);
}
Int32 arf_std_cache_write(Int32 cacheHandle, void *buf, Int32 len)
{
	UInt8 *buf8 = (UInt8*)buf;
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	Int32 eat = 0;
	if(fifo->count == fifo->size)
	{
		//已满
	}
	else if(fifo->write < fifo->read)
	{
		eat = ARE_MIN(fifo->read - fifo->write, len);
		arf_io_memcpy(fifo->buffer+fifo->write, buf8, eat);
		fifo->write += eat;
	}
	else if(fifo->read <= fifo->write)
	{
		Int32 eat1, eat2=0;
		eat1 = ARE_MIN(fifo->size - fifo->write, len);
		arf_io_memcpy(fifo->buffer+fifo->write, buf8, eat1);
		fifo->write += eat1;
		if(fifo->write==fifo->size)
		{
			fifo->write = 0;

			eat2 = ARE_MIN(fifo->read, len - eat1);
			if(eat2>0)
			{
				arf_io_memcpy(fifo->buffer, buf8+eat1, eat2);
				fifo->write = eat2;
			}
		}
		eat = eat1+eat2;
	}
	fifo->count += eat;
	return eat;
}
Int32 arf_std_cache_read(Int32 cacheHandle, void *buf, Int32 len)
{
	Int32 i;
	UInt8 *buf8 = (UInt8*)buf;
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	if(fifo->count == 0)
		return 0;
	for (i=0; i<len && fifo->count>0; i++)
	{
		buf8[i] = (UInt8)fifo->buffer[fifo->read];
		fifo->read ++;
		fifo->count--;
		if(fifo->read >= fifo->size)
			fifo->read = 0;
	}
	return i;
}
ARE_Bool arf_std_cache_read_char(Int32 cacheHandle, UInt8 *ch)
{
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	if(fifo->count == 0)
		return ARE_FALSE;
	*ch = fifo->buffer[fifo->read];
	return ARE_TRUE;
}
Int32 arf_std_cache_read_num(Int32 cacheHandle, UInt8 *buf, Int32 len)
{
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	if(fifo->count == 0)
		return ARE_FALSE;
	for (Int32 i=0; i<len; i++)
	{
		if ((fifo->read+i) >= fifo->size)
		{
			buf[i] = fifo->buffer[fifo->read+i-fifo->size];
		}
		else
		{
			buf[i] = fifo->buffer[fifo->read+i];
		}
	}
	return ARE_TRUE;
}
Int32 arf_std_cache_get_free_space(Int32 cacheHandle)
{
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	return fifo->size - fifo->count;
}
Int32 arf_std_cache_get_count(Int32 cacheHandle)
{
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	return fifo->count;
}
void arf_std_cache_reset(Int32 cacheHandle)
{
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	fifo->count = 0;
	fifo->read = fifo->write = 0;
}

UInt8 *arf_std_cache_get_buffer(Int32 cacheHandle, Int32* size, ARE_Bool rw)
{
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	UInt8 *p;
	if(rw)//只读
	{
		p = fifo->buffer + fifo->read;
		if(fifo->count == 0)
			*size = 0;
		else if(fifo->write > fifo->read)
			*size = fifo->write - fifo->read;
		else //if(fifo->write <= fifo->read)
			*size = fifo->size - fifo->read;
	}
	else//只写
	{
		p = fifo->buffer + fifo->write;
		if(fifo->count == fifo->size)
			*size = 0;
		else if(fifo->write >= fifo->read)
			*size = fifo->size - fifo->write;
		else //if(fifo->write < fifo->read)
			*size = fifo->read - fifo->write;
	}
	return p;
}
void arf_std_cache_pump(Int32 cacheHandle, Int32 size, ARE_Bool rw)
{
	are_fifo_s *fifo = (are_fifo_s*)cacheHandle;
//	CriticalEnter lock(fifo->lock);
	Int32 size1, size2;
	if(rw)//只读
	{
		if(fifo->count == 0)
		{
		}
		else if(fifo->write > fifo->read)
		{
			size1 = ARE_MIN(size, fifo->write - fifo->read);
			fifo->read += size1;
			fifo->count -= size1;
		}
		else //if(fifo->write <= fifo->read)
		{
			size1 = ARE_MIN(size, fifo->size - fifo->read);
			fifo->read += size1;
			fifo->count -= size1;
			if(fifo->read >= fifo->size)
			{
				fifo->read = 0;
				size2 = ARE_MIN(size - size1, fifo->write);
				fifo->read += size2;
				fifo->count -= size2;
			}
		}
	}
	else//只写
	{
		if(fifo->count == fifo->size)
		{
		}
		else if(fifo->write >= fifo->read)
		{
			size1 = ARE_MIN(size, fifo->size - fifo->write);
			fifo->write += size1;
			fifo->count += size1;
			if(fifo->write >= fifo->size)
			{
				fifo->write = 0;
				size2 = ARE_MIN(size-size1, fifo->read);
				fifo->write += size2;
				fifo->count += size2;
			}
		}
		else //if(fifo->write < fifo->read)
		{
			size1 = ARE_MIN(size, fifo->read - fifo->write);
			fifo->write += size1;
			fifo->count += size1;
		}
	}
}

//静态数组栈结构
typedef struct
{
	Int32 capacity;
	Int32 block_size;
	Int32 top_index;
	void *ptr;
}are_stack_block_s;
Int32 arf_std_array_stack_create(Int32 capacity, Int32 block_size)
{
	are_stack_block_s *stack = (are_stack_block_s*)ARF_Malloc(sizeof(are_stack_block_s));
	stack->ptr =  (Int8*)ARF_Malloc(capacity*block_size);
	stack->capacity = capacity;
	stack->block_size = block_size;
	stack->top_index = 0;
	return (Int32)stack;
}
ARE_Bool arf_std_stack_push(Int32 stackHandle, void* ptr)
{
	are_stack_block_s *stack = (are_stack_block_s *)stackHandle;
	if(stack->top_index+1>stack->capacity)
		return ARE_FALSE;
	arf_io_memcpy((void*)((Int8*)stack->ptr+stack->top_index*stack->block_size), ptr, stack->block_size);
	stack->top_index++;
	return ARE_TRUE;
}
void *arf_std_stack_popup(Int32 stackHandle)
{
	are_stack_block_s *stack = (are_stack_block_s *)stackHandle;
	if(stack->top_index<=0)
		return 0;
	stack->top_index--;
	void *ptr = (void*)((Int8*)stack->ptr + stack->top_index*stack->block_size);
	return ptr;
}
void arf_std_stack_destroy(Int32 stackHandle)
{
	are_stack_block_s *stack = (are_stack_block_s *)stackHandle;
	ARF_Free(stack->ptr);
	ARF_Free(stack);
}

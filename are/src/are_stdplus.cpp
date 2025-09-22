#include "..\inc\are_inc.h"
#include "..\inc\are_stdplus.h"

void *CriticalEnter::operator new( UInt32 size )
{
    return ARF_Malloc(size);
}
void CriticalEnter::operator delete( void *p)
{
    if( !p ) return;
    ARF_Free(p);
}
CriticalEnter::CriticalEnter(Int32 &plock)
{
	if(plock == 0)
	{
		ARF_Assert(0, "lock non-initialization calls memory leaking\n");
		m_pLock = arf_os_lock_open(ARE_TRUE);
		plock = m_pLock;
	}
    m_pLock = plock;
    arf_os_lock_wait(m_pLock);
}
CriticalEnter::~CriticalEnter(void)
{
    if (m_pLock)
        arf_os_lock_release(m_pLock);
}

struct
{
}are_std_stack_mem_s;

void arf_std_create_stack_memory(Int32 size)
{
}
void arf_std_destroy_stack_memory(void)
{
}

void *AREStdStack::operator new( UInt32 size )
{
    return ARF_Malloc(size);
}
void AREStdStack::operator delete( void *p)
{
    if( !p ) return;
    ARF_Free(p);
}
AREStdStack::AREStdStack(Int8 *&ptr, Int32 size)
{
}
AREStdStack::~AREStdStack(void)
{
}

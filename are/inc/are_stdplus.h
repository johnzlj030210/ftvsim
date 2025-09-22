#ifndef _ARE_STDPLUS_H_
#define _ARE_STDPLUS_H_

#include "are_typedef.h"

class CriticalEnter
{
public:
    void *operator new( UInt32 size );
    void operator delete( void *p);
protected:
    Int32 m_pLock; /**< ×´Ì¬ËøÖ¸Õë */

public:
    CriticalEnter(Int32 &plock);
	~CriticalEnter(void);
};

class AREStdStack
{
public:
    void *operator new( UInt32 size );
    void operator delete( void *p);
protected:

public:
    AREStdStack(Int8 *&ptr, Int32 size);
	~AREStdStack(void);
};

#endif

#ifndef _CREATETHREADEX_H_
#define _CREATETHREADEX_H_
#include "commonfunc.h"

namespace Detail__ {
template<class Derived>
struct _WorkerBase
{
	static void* entry(void* para)
	{
		Derived* w =
				static_cast<Derived*>(para);
		w->work();
		delete w;
		return NULL;
	}
};

template<class C, class ArgType, class RetType>
class ThreadWorker : public _WorkerBase<ThreadWorker<C, ArgType, RetType> >
{
public:
	ThreadWorker(C* o, RetType (C::* f)(ArgType*), ArgType* a)
		: obj(o), function(f), arg(a) {}

	void work()
	{
		(obj->*function)(arg);
	}
protected:
	C* obj;
	RetType (C::* function)();
	ArgType* arg;
};

#if 0
template<class C, class RetType>
class ThreadWorker<C, void, RetType> : public _WorkerBase<ThreadWorker<C, void, RetType> >
{
public:
	ThreadWorker(C* o, RetType (C::* f)(), const void*)
		: obj(o), function(f) {}

	void work()
	{
		(obj->*function)();
	}
private:
	C* obj;
	RetType (C::* function)();
};
#endif

template<class InvalidType>
struct ThreadWorkerType {};

template<class C, class ArgType, class RetType>
struct ThreadWorkerType<RetType (C::*)(ArgType*)>
{
	typedef ThreadWorker<C, ArgType, RetType> type;
};

#if 0
template<class C, class RetType>
struct ThreadWorkerType<RetType (C::*)()>
{
	typedef ThreadWorker<C, void, RetType> type;
};
#endif


}	// namespace Detail__

const void* const NULLARG = NULL;

/**
  */
template<class C, class ArgType, class MethodType>
int createBindedThread(C* obj, MethodType func, ArgType* arg, pthread_t *pid,
					   int detach = PTHREAD_CREATE_DETACHED)
{
	using namespace Detail__;
	typename ThreadWorkerType<MethodType>::type* w =
			new typename ThreadWorkerType<MethodType>::type(obj, func, arg);
	int ret = (detach == PTHREAD_CREATE_JOINABLE)?
				  CreateThread(w->entry, w, pid) :
				  CreateDetachedThread(w->entry, w);
	if(ret != 0)
		delete w;
	return ret;
}

#endif // _CREATETHREADEX_H_

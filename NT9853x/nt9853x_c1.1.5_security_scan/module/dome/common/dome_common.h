#pragma once

#include <map>
#include <tuple>
#include <mutex>
#include <memory>
#include <vector>
#include <thread>
#include <algorithm>
#include <iostream>
#include <assert.h>
#include <string.h>
#include <list>
#include <type_traits>
#include <limits>
#include <math.h>
#include <numeric>
#include <valarray>
#include <atomic>
#include <condition_variable>
#include <unordered_map>

#include <unistd.h>
#include <errno.h>

#include "dome_impl.h"
#include "dome_debug.h"
#include "dome_public.h"

#include "mcuprotocal_data.h"

using namespace std;

#ifndef PI
#define PI 3.1415926535898
#endif

#define PTZ_FACTORY_MAGIC_V1 0xAA
#define PTZ_FACTORY_MAGIC_V2 0xAB
#define PTZ_FACTORY_MAGIC_CURRENT PTZ_FACTORY_MAGIC_V2	

#define PTZ_CTRL_START   0
#define PTZ_CTRL_STOP    1

#define DOME_VESION_NO   "V1.0.0"

#define SCREENWIDTH     (704.0)
#define SCREENHEIGHT    (576.0)
#define SCRDISTANCE     (1000.0)


#define OPEN_NOINITRETURN_PRINTF

#define DF_DOME_POINT_TIMES_NUM_MAX 20000

enum class DOME_MCY_TYPE_E : std::uint8_t
{
	DOME_MCU_TYPE_INVALID = 0,	
	DOME_MCU_TYPE_STM32,
	DOME_MCU_TYPE_N32,
};

 
enum class DOME_DIMENSIONS_E : std::uint8_t
{
	DOME_DIMENSIONS_INVALID = 0,	
	DOME_DIMENSIONS_SIZE_7,
	DOME_DIMENSIONS_SIZE_5,
};


typedef struct _net_2_domemanage_arg_t
{
	int chNo{};
	int SpeedOrIndex{};
	int flag{};
	char *username{};
	int  curiseTime{};
	int  s32LineSpeed{};
	int  curiseMode{};
	int  x{};
	int  y{};
	int  w{};
	int  h{};

	_net_2_domemanage_arg_t() = default;

	~_net_2_domemanage_arg_t()
	{
		if(username)
		{
			free(username);
			username = nullptr;
		}
	}

	_net_2_domemanage_arg_t(const _net_2_domemanage_arg_t& ref)
	{
		this->chNo = ref.chNo;
		this->SpeedOrIndex = ref.SpeedOrIndex;
		this->flag = ref.flag;
		if(ref.username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref.username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref.username);
		}
		this->curiseTime = ref.curiseTime;
		this->s32LineSpeed = ref.s32LineSpeed;
		this->curiseMode = ref.curiseMode;
		this->x = ref.x;
		this->y = ref.y;
		this->w = ref.w;
		this->h = ref.h;
	}
	//_net_2_domemanage_arg_t operator=(const _net_2_domemanage_arg_t&) = delete;

	// template<typename T>
	// void deepswap(const T ref)
	// {
	// 	using remove_t = typename std::remove_pointer<typename std::remove_reference<T>::type>::type;
	// 	static_assert(sizeof(_net_2_domemanage_arg_t) == sizeof(remove_t), "template parameter size no equal!");
	// 	if(std::is_reference<T>::value)
	// 	{
	// 		this->chNo = ref.chNo;
	// 		this->SpeedOrIndex = ref.SpeedOrIndex;
	// 		this->flag = ref.flag;
	// 		if(ref.username != nullptr)
	// 		{
	// 			this->username = (char*)malloc(strlen(ref.username) + 1);
	// 			strcpy(this->username, ref.username);
	// 		}
	// 		this->curiseTime = ref.curiseTime;
	// 		this->s32LineSpeed = ref.lineSpeed;
	// 		this->curiseMode = ref.curiseMode;
	// 		this->x = ref.x;
	// 		this->y = ref.y;
	// 		this->w = ref.w;
	// 		this->h = ref.h;
	// 	}
	// 	else if(std::is_pointer<T>::value)
	// 	{
	// 		this->chNo = ref.chNo;
	// 		this->SpeedOrIndex = ref.SpeedOrIndex;
	// 		this->flag = ref.flag;
	// 		if(ref.username != nullptr)
	// 		{
	// 			this->username = (char*)malloc(strlen(ref.username) + 1);
	// 			strcpy(this->username, ref.username);
	// 		}
	// 		this->curiseTime = ref.curiseTime;
	// 		this->s32LineSpeed = ref.lineSpeed;
	// 		this->curiseMode = ref.curiseMode;
	// 		this->x = ref.x;
	// 		this->y = ref.y;
	// 		this->w = ref.w;
	// 		this->h = ref.h;
	// 	}

	// }

	void operator <<(const _dome_rs_private_info_t_& ref)
    {
        static_assert(sizeof(_net_2_domemanage_arg_t) == sizeof(_dome_rs_private_info_t_), "wrn size no equal!");
		this->chNo = ref.chNo;
		this->SpeedOrIndex = ref.SpeedOrIndex;
		this->flag = ref.flag;
		if(ref.username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref.username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref.username);
		}
		this->curiseTime = ref.curiseTime;
		this->s32LineSpeed = ref.lineSpeed;
		this->curiseMode = ref.curiseMode;
		this->x = ref.x;
		this->y = ref.y;
		this->w = ref.w;
		this->h = ref.h;
    }

	void operator <<(const _dome_rs_private_info_t_* ref)
    {
		static_assert(sizeof(_net_2_domemanage_arg_t) == sizeof(_dome_rs_private_info_t_), "wrn size no equal!");
		this->chNo = ref->chNo;
		this->SpeedOrIndex = ref->SpeedOrIndex;
		this->flag = ref->flag;
		if(ref->username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref->username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref->username);
		}
		this->curiseTime = ref->curiseTime;
		this->s32LineSpeed = ref->lineSpeed;
		this->curiseMode = ref->curiseMode;
		this->x = ref->x;
		this->y = ref->y;
		this->w = ref->w;
		this->h = ref->h;
    }

	_net_2_domemanage_arg_t& operator =(const _net_2_domemanage_arg_t& ref)
    {
		if(this == &ref){
			return *this;
		}
		// this->chNo = ref.chNo;
		// this->SpeedOrIndex = ref.SpeedOrIndex;
		// this->flag = ref.flag;
		// if(ref.username != nullptr)
		// {
		// 	this->username = (char*)malloc(strlen(ref.username) + 1);
		// 	strcpy(this->username, ref.username);
		// }
		// this->curiseTime = ref.curiseTime;
		// this->s32LineSpeed = ref.lineSpeed;
		// this->curiseMode = ref.curiseMode;
		// this->x = ref.x;
		// this->y = ref.y;
		// this->w = ref.w;
		// this->h = ref.h;
		// deepswap<decltype(ref)>(ref);
		this->~_net_2_domemanage_arg_t();
		new(this)_net_2_domemanage_arg_t(ref);
		return *this;
    }
}Net2DomeManageArg_T;

typedef struct _onvif_2_domemanage_arg_t
{
	int chNo{};
	int SpeedOrIndex{};
	int point{};
	int flag{};
	char *username{};
	int  curiseTime{};
	int  s32LineSpeed{};
	int  curiseMode{};
	int  x{};
	int  y{};
	int  w{};
	int  h{};
	int  panPos{};
	int  tiltPos{};
	int  zoomPos{};
	int  focusPos{};

	_onvif_2_domemanage_arg_t() = default;

	~_onvif_2_domemanage_arg_t()
	{
		if(username)
		{
			free(username);
			username = nullptr;
		}
	}

	_onvif_2_domemanage_arg_t(const _onvif_2_domemanage_arg_t&) = delete;
	//_onvif_2_domemanage_arg_t operator=(const _onvif_2_domemanage_arg_t&) = delete;

	void operator <<(const _dome_rs_onvif_info_t_& ref)
    {
        static_assert(sizeof(_onvif_2_domemanage_arg_t) == sizeof(_dome_rs_onvif_info_t_), "wrn size no equal!");
		this->chNo = ref.chNo;
		this->SpeedOrIndex = ref.SpeedOrIndex;
		this->point = ref.point;
		this->flag = ref.flag;
		if(ref.username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref.username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref.username);
		}
		this->curiseTime = ref.curiseTime;
		this->s32LineSpeed = ref.lineSpeed;
		this->curiseMode = ref.curiseMode;
		this->x = ref.x;
		this->y = ref.y;
		this->w = ref.w;
		this->h = ref.h;
		this->panPos = ref.panPos;
		this->tiltPos = ref.tiltPos;
		this->zoomPos = ref.zoomPos;
		this->focusPos = ref.focusPos;
    }

	void operator <<(const _dome_rs_onvif_info_t_* ref)
    {
		static_assert(sizeof(_onvif_2_domemanage_arg_t) == sizeof(_dome_rs_onvif_info_t_), "wrn size no equal!");
		this->chNo = ref->chNo;
		this->SpeedOrIndex = ref->SpeedOrIndex;
		this->point = ref->point;
		this->flag = ref->flag;
		if(ref->username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref->username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref->username);
		}
		this->curiseTime = ref->curiseTime;
		this->s32LineSpeed = ref->lineSpeed;
		this->curiseMode = ref->curiseMode;
		this->x = ref->x;
		this->y = ref->y;
		this->w = ref->w;
		this->h = ref->h;
		this->panPos = ref->panPos;
		this->tiltPos = ref->tiltPos;
		this->zoomPos = ref->zoomPos;
		this->focusPos = ref->focusPos;
    }

	_onvif_2_domemanage_arg_t& operator =(const _onvif_2_domemanage_arg_t& ref)
    {
		if(this == &ref){
			return *this;
		}
		this->chNo = ref.chNo;
		this->SpeedOrIndex = ref.SpeedOrIndex;
		this->point = ref.point;
		this->flag = ref.flag;
		if(ref.username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref.username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref.username);
		}
		this->curiseTime = ref.curiseTime;
		this->s32LineSpeed = ref.s32LineSpeed;
		this->curiseMode = ref.curiseMode;
		this->x = ref.x;
		this->y = ref.y;
		this->w = ref.w;
		this->h = ref.h;
		this->panPos = ref.panPos;
		this->tiltPos = ref.tiltPos;
		this->zoomPos = ref.zoomPos;
		this->focusPos = ref.focusPos;
		return *this;
    }
}Onvif2DomeManageArg_T;

typedef struct _httpapi_2_domemanage_arg_t
{
	int chNo{};
	int SpeedOrIndex{};
	int flag{};
	char *username{};
	int  curiseTime{};
	int  s32LineSpeed{};
	int  curiseMode{};
	int  x{};
	int  y{};
	int  w{};
	int  h{};
	int  panPos{};
	int  tiltPos{};
	int  zoomPos{};
	int  focusPos{};

	_httpapi_2_domemanage_arg_t() = default;

	~_httpapi_2_domemanage_arg_t()
	{
		if(username)
		{
			free(username);
			username = nullptr;
		}
	}

	_httpapi_2_domemanage_arg_t(const _httpapi_2_domemanage_arg_t&) = delete;
	//_httpapi_2_domemanage_arg_t operator=(const _httpapi_2_domemanage_arg_t&) = delete;

	void operator <<(const _dome_rs_httpapi_info_t_& ref)
    {
        static_assert(sizeof(_httpapi_2_domemanage_arg_t) == sizeof(_dome_rs_httpapi_info_t_), "wrn size no equal!");
		this->chNo = ref.chNo;
		this->SpeedOrIndex = ref.SpeedOrIndex;
		this->flag = ref.flag;
		if(ref.username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref.username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref.username);
		}
		this->curiseTime = ref.curiseTime;
		this->s32LineSpeed = ref.lineSpeed;
		this->curiseMode = ref.curiseMode;
		this->x = ref.x;
		this->y = ref.y;
		this->w = ref.w;
		this->h = ref.h;
		this->panPos = ref.panPos;
		this->tiltPos = ref.tiltPos;
		this->zoomPos = ref.zoomPos;
		this->focusPos = ref.focusPos;
    }

	void operator <<(const _dome_rs_httpapi_info_t_* ref)
    {
        static_assert(sizeof(_httpapi_2_domemanage_arg_t) == sizeof(_dome_rs_httpapi_info_t_), "wrn size no equal!");
		this->chNo = ref->chNo;
		this->SpeedOrIndex = ref->SpeedOrIndex;
		this->flag = ref->flag;
		if(ref->username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref->username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref->username);
		}
		this->curiseTime = ref->curiseTime;
		this->s32LineSpeed = ref->lineSpeed;
		this->curiseMode = ref->curiseMode;
		this->x = ref->x;
		this->y = ref->y;
		this->w = ref->w;
		this->h = ref->h;
		this->panPos = ref->panPos;
		this->tiltPos = ref->tiltPos;
		this->zoomPos = ref->zoomPos;
		this->focusPos = ref->focusPos;
    }

	_httpapi_2_domemanage_arg_t& operator =(const _httpapi_2_domemanage_arg_t& ref)
    {
		if(this == &ref){
			return *this;
		}
		this->chNo = ref.chNo;
		this->SpeedOrIndex = ref.SpeedOrIndex;
		this->flag = ref.flag;
		if(ref.username != nullptr)
		{
			this->username = (char*)malloc(strlen(ref.username) + 1);
			rs_strcpy_s(this->username, strlen(ref.username) + 1, ref.username);
		}
		this->curiseTime = ref.curiseTime;
		this->s32LineSpeed = ref.s32LineSpeed;
		this->curiseMode = ref.curiseMode;
		this->x = ref.x;
		this->y = ref.y;
		this->w = ref.w;
		this->h = ref.h;
		this->panPos = ref.panPos;
		this->tiltPos = ref.tiltPos;
		this->zoomPos = ref.zoomPos;
		this->focusPos = ref.focusPos;
		return *this;
    }
}HttpApi2DomeManageArg_T;

typedef struct alignas(8)
{
	int cmdtype{};
	int zoomPos{};
	int focusPos{};
	int photValue{};
	int upgradeFg{};
	unsigned int presetPos{};
	unsigned int panBeltTimesIncrement{};
	unsigned int tiltBeltTimesIncrement{};
	double posRadh{};
	double posRadv{};

	char       		mcuVersion[16]{};
	char 			mcuDateTime[32]{};
	DOME_OPERA_CTRL_CMD_E tag{};
	DOME_MCY_TYPE_E  mcuType{};
	unsigned char addrDialing{};
	unsigned char mucSetOpera{}; 
	char 			mcuDateParameter[32]{};
}McuVisca2DomeManageArg_T;

typedef struct alignas(8)
{
	int tag{};
	int zoomValue{};
	int focusValue{};
	int lenstype{};
	int ledtype{};
}DomeManage2ViscaMcuArg_T;

typedef struct alignas(8)
{
	int destPos{};
	int ispirisfno{};
	int curOptimalPirisVal{};
}Iris2DomeManageArg_T;

typedef struct alignas(8) _ms41908domemanagearg_t_
{
    int cmdtype{};
    int zoomVal{};
	int panPos{};
	int tiltPos{};
    float panRad{};
    float TiltRad{};
    float fieldangleh{};
    float fieldanglev{};
	float zoom3dptzVal{};
    DOME_OPERA_CTRL_CMD_E tag{};
}MS41908DomeManageArg_T;

typedef struct alignas(8)
{
	int ledtype{};
	int ledstatus{};
}IrLed2DomeManageArg_T;

typedef struct alignas(8)
{
	int arg1{};
	int arg2{};
}App2DomeManageArg_T;

typedef struct _dome_serial_cfg_t_
{
	int bits{};  // 8
	int event{}; // N
	int stopb{}; // 1
	int baudrate{};
}DomeSerialCfg_T;

typedef enum
{
	MODE_CLOSE_TRACK,
	MODE_MANUAL_TRACK,
	MODE_AUTO_TRACK,
} TrackMode_E;

typedef enum _control_dome_mode_e_
{
    DOME_OPERA_MODE_NONE,
    DOME_OPERA_MODE_NET_SET,
	DOME_OPERA_MODE_ONVIF_SET,
	DOME_OPERA_MODE_HTTPAPI_SET,
    DOME_OPERA_MODE_MCU_GET,
    DOME_OPERA_MODE_MCU_SET,
    DOME_OPERA_MODE_IRIS_SETGET,
    DOME_OPERA_MODE_IRLED_SETGET,
	DOME_OPERA_MODE_PTZCTRL_SET,
	DOME_OPERA_MODE_MS48909_SETGET,
}CONTROL_DOME_MODE_E;

class DomeThreadTask
{
public:
	DomeThreadTask() = default;
	explicit DomeThreadTask(const std::string& str):m_taskname(str)
	{}

	virtual void runTask() = 0;
	const string& getTaskName()const{return m_taskname;}
private:
	std::string	m_taskname{};
};


class DomeThread
{
public:
	enum ThreadStatus_E
	{
		Stoped,
		Runing,
		Paused,
	};

	explicit DomeThread(DomeThreadTask* pCThreadTask, unsigned int ThreadId):m_pCThreadTask(pCThreadTask),m_ThreadId(ThreadId)
	{
		if(m_pCThreadTask)
		{
			new_thread();
		}
	}

	virtual ~DomeThread() noexcept
	{
		delete_thread();
	}

	DomeThread() = delete;
	DomeThread(DomeThread&& c) = delete;
	DomeThread(const DomeThread&) = delete;
	DomeThread& operator=(const DomeThread&) = delete;
	DomeThread& operator=(DomeThread&& other) = delete;

	const unsigned int& getId() const{return m_ThreadId;}
public:
	DomeThread::ThreadStatus_E state() const
	{
		return m_stDomeThreadStatus;
	}
protected:
	virtual void runMode()
	{
		runTask();
	}

	void runTask()
	{
		if(m_pCThreadTask)
		{
			m_pCThreadTask->runTask();
		}
	}
private:
	void new_thread()
	{
		m_Thread = std::make_unique<std::thread>([&](){
			prctl(PR_SET_NAME, m_pCThreadTask->getTaskName().c_str(), 0,0,0);
			runMode();
		});
		m_stDomeThreadStatus = Runing;
	}

	void delete_thread()
	{
		if(m_Thread)
		{
			if(m_Thread->joinable())
			{
				m_Thread->join();
			}
			m_Thread.reset();
			m_stDomeThreadStatus = Stoped;
		}
	}
private:
	const unsigned int 				m_ThreadId{};
	std::unique_ptr<std::thread>    m_Thread{};
	DomeThreadTask*					m_pCThreadTask{};
	ThreadStatus_E					m_stDomeThreadStatus{};
};

class DomeCricThread final: public DomeThread
{
public:
	explicit DomeCricThread(DomeThreadTask* pCThreadTask, unsigned int ThreadId):m_stopFg(false),DomeThread(pCThreadTask, ThreadId)
	{}

	~DomeCricThread() noexcept
	{
		stopModeHandle();
	}

    void stopModeHandle()
	{
		 if(Runing == state())
		{
			m_stopFg = true;
		}
	}
private:
	void runMode() override
	{
		while (!m_stopFg)
		{
			runTask();
		}
	}
private:
	std::atomic_bool m_stopFg{};
};

class DomeThreadPool : public CDomeSingleton<DomeThreadPool>
{
public:
	template<typename T>
	void impl_pushThread(DomeThreadTask* TaksHandle)
	{
		m_threadpool.push_back(std::make_shared<T>(TaksHandle, ++m_threadid));
	}

	void impl_popThread(unsigned int ThreadId)
	{
		for (auto it = m_threadpool.begin(); it != m_threadpool.end(); ++it)
		{
			if((*it)->getId() == ThreadId)
			{
				(*it).reset();
				break;
			}
		}
		return;
	}

	unsigned int getThreadNum() const { return m_threadid;}
private:
	std::atomic_uint 							m_threadid{};
	std::mutex									m_mutexlock{};
	std::list<std::shared_ptr<DomeThread>>		m_threadpool{};

	class Accessor
	{
	private:
		/* data */
		DomeThreadPool& m_that;
		std::unique_lock<std::mutex>  m_lock{};
	public:
		Accessor(DomeThreadPool &that):m_that(that),m_lock(that.m_mutexlock)
		{}

		template<typename T>
		void pushThread(DomeThreadTask* TaksHandle)
		{
			m_that.impl_pushThread<T>(TaksHandle);
		}

		void popThread(unsigned int ThreadId)
		{
			m_that.impl_popThread(ThreadId);
		};
	};
public:
	Accessor Access()
	{
		//return Accessor(*Instance());
		return *this;
	}
};

class DomeArgBase
{
public:
	explicit DomeArgBase(){;}
	virtual ~DomeArgBase() noexcept{;}
};

template <typename _InputIter>
class DomeArgDerive final : public DomeArgBase
{
public:
	explicit DomeArgDerive(): DomeArgBase(), m_pobj()
	{}
	explicit DomeArgDerive(_InputIter &T) : DomeArgBase(), m_pobj(T)
	{
		static_assert(sizeof(_InputIter) <= 0, "template parameter  err!");
	}
	// explicit domectrlCore(domectrlCore&&c) = default;
	// domectrlCore& operator=(const domectrlCore&c) = delete;
	// domectrlCore& operator=(domectrlCore&&c) = default;
public:

	inline _InputIter* operator ->()
	{
		static_assert(sizeof(_InputIter) == sizeof(_InputIter), "template parameter size no equal!");
		return &m_pobj;
	}

	inline void operator =(const _InputIter other)
	{
		if(std::is_reference<_InputIter>::value)
		{
			m_pobj = other;
		}
		else if(std::is_pointer<_InputIter>::value)
		{
			m_pobj = *other;
		}
	}

	template <typename _sonInputIter>
	inline void operator <<(const _sonInputIter other)
	{
		using remove_t = typename std::remove_pointer<typename std::remove_reference<_sonInputIter>::type>::type;
		static_assert(sizeof(_InputIter) == sizeof(remove_t), "template parameter size no equal!");
		if(std::is_reference<_sonInputIter>::value)
		{
			m_pobj << other;
		}
		else if(std::is_pointer<_sonInputIter>::value)
		{
			m_pobj << *other;
		}
	}

	inline void setArg(const _InputIter &obj)
	{
		static_assert(sizeof(_InputIter) == sizeof(_InputIter), "template parameter size no equal!");
		m_pobj = obj;
	}

	inline _InputIter& getArg()
	{
		static_assert(sizeof(_InputIter) == sizeof(_InputIter), "template parameter size no equal!");
		return m_pobj;
	}

private:
	_InputIter m_pobj{};
};

template <typename T>
class DomeTaskQueue final :  public TaskQueue, public CDomeSingleton<DomeTaskQueue<T>>
{
public:
	void pushTask(T* task_v)
	{
		TaskQueue::addTask(task_v);
	}

	void pushTask(std::unique_ptr<T> task_ptr)
	{
		T* obj_task = task_ptr.release();
		TaskQueue::addTask(obj_task);
	}
private:
	int processTask(Task *ptask)
	{
		T* pDomeTask = static_cast<T*>(ptask);
		return pDomeTask->process();
	}

	void taskDroped(Task *ptask)
	{
		DOMEDEBUG(DBG_LEVE_ALWAYS, "DomeTaskQueue:taskDroped OK!!!");
	}

	const char* threadName() const
	{
		return "DomeTaskQueue";
	}
};

struct dome_ctl_callback_parm
{
	shared_ptr<DomeArgBase> parm{};
};

typedef std::function<dome_ctl_callback_parm(DOME_OPERA_CTRL_CMD_E, const std::shared_ptr<DomeArgBase>)> dome_ctl_callback;

template<typename T>
inline T noInitReturn(const string& funcname)
{
#ifdef OPEN_NOINITRETURN_PRINTF
	DOMEDEBUG(DBG_LEVE_ERR, "This <%s> interface no init!!",funcname.c_str());
#endif
	return std::numeric_limits<T>::min();
}
void noInitReturn(const string& funcname);

float AngleToRad(const float& angle);
float RadToAngle(const float& rad);
void SphToCart(float panRad, float tiltRad, float r, float &x, float &y, float &z);
void CartToSph(float x, float y, float z, float &panRad, float &tiltRad, float &r);
Vector3f CoordinateTransform(Vector3f vec3f, const Vector3f& vec3fMove, float rotateX, float rotateY, float rotateZ);
void ScreenToCart(int x, int y, float fAngleH, float fAngleV, Vector3f &vec3f, float pPosRadh, float pPosRadv);
const char *changePrint(DOME_OPERA_CTRL_CMD_E &type);

namespace domeglobal
{
	//void msleep_for(auto ms)
	void msleep_for(unsigned int ms);

	void secsleep_for(unsigned int sec);
}

using namespace domeglobal;

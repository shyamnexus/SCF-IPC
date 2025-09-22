#pragma once

#include "dome_common.h"
#include "dome_ptzctrl.h"

namespace domeptzfunc
{
	typedef enum _cmd_dir_filp_
	{
		FLIP_NONE,
		FLIP_HOR,
		FLIP_VER,
		FLIP_ALL
	} CMD_DIR_FLIP_E;

	/*pic info*/
	typedef struct _res_size_t_
	{
		float w;
		float h;
	} RESSIZE_T;

	
	typedef struct
	{
		float picCenXp;	   
		float picCenYp;	   
		float picArea;	   
		RESSIZE_T picSize; 
	} PIC_PARA_T;

	namespace intobj
	{
		struct _obj_point_t_
		{
			float x;
			float y;
			float dx;
			float dy;

			void transRes(const RESSIZE_T &res, const float &ox, const float &oy);
			void resTransRes(const RESSIZE_T &srcres, const RESSIZE_T &dstres);
			void average(const float &num);
			bool operator<(const _obj_point_t_ &s);
			bool operator==(const _obj_point_t_ &s);
			bool operator!=(const _obj_point_t_ &s);
			void printP(const char *func, const unsigned int line);
		};

		struct _obj_rect_t_
		{
			_obj_point_t_ leftTop;
			_obj_point_t_ rightBottom;
			_obj_point_t_ center;
			float area;
			float mode;
			float Hdfovl;
			float Vdfovl;
		};
	}

	typedef intobj::_obj_rect_t_ OBJ_RECT_T;
	typedef intobj::_obj_point_t_ OBJ_POINT_T;

	namespace intobjtrack
	{
		/*fieldoV info*/
		typedef enum
		{
			AXIS_NONE,
			AXIS_VERTICAL,
			AXIS_HORIZON,
		} AXIS_TYPE_E;

		typedef enum
		{
			SPEED_FIRST_GEAR = 1,
			SPEED_SECOND_GEAR,
			SPEED_THIRD_GEAR,
			SPEED_FOURTH_GEAR,
			SPEED_FIFTH_GEAR,
			SPEED_MAX_GEAR,
			SPEED_MIN_GEAR,
		} SPEED_GEAR_E;

		typedef struct
		{
			float Hdfovl;
			float Vdfovl;
			float halfHm_fov;
			float halfVm_fov;
			float fRatio[3]; 
		} SIGNELAXIS_FOVL_VAL_T;

		// typedef struct{
		// 	float targetDisX;
		// 	float targetDisY;
		// 	float targetDisSlash;
		// 	float areaRatio;
		// } TARGET_INFO_T;

		typedef struct
		{
			float maxFieldoV;  
			float curFieldoV;  
			float lastFieldoV; 
			float mode;
			float angle;
			int lastSpeed;
			// int lastSpeedGear;
		} AXIS_INFO_T;

		typedef struct
		{
			bool speedUp{};
			float minSpeed{};
			float maxSpeed{};
		} SPEED_RANGE_T;

		typedef enum class _rs_focus_mode_{
			AUTO,
			NO_FOCUS,
			SECEDE,
		}RSFOCUS_MODE_T;

		class ptztrack : public CDomeSingleton<ptztrack>
		{
		public:
			void Init(std::function<void(const CTRC_TARGET_TRACK_T &)> funcctrTrackObj);
			void deInit();
			void recoverTrack();
			void upPictureFlipState();
			void setPicInfo(const int &resW, const int &resH);
			void settTrackMode(int smartType,TrackMode_E mode, int enWorkType, int x = 0, int y = 0, int w = 0, int h = 0, bool needSetTrackPoint = true);
			void catchautoTrackobj(const CTRC_INT_TARGET_T &result_obj);
			void setTrackStartPreset();
			void IntelligentSceneCustomToFull();
			const int getTrackSceneConvert(){std::lock_guard<std::mutex> lkS(mutlockScene); return TarckScene;}

			 
			void setSelfAdaptModeEnable(bool mode);
			 
			void setSelfAdaptMaxiMultiple(int multiple);
			 
			void setTrackingTime(unsigned int time);
		public:
			ptztrack() : m_bstop(false), m_binit(false), m_bmove(false), m_s32CurCatchid(0), m_s32LastCatchid(0), m_maxAreaRatio(0.03), m_s32LastId(0)
			{
				m_f32Ratio[0] = 0;
				m_f32Ratio[1] = 0;
				m_f32Ratio[2] = 0.03;
				m_bZoomInIsMultiple = false;
				m_bDotifyLoss = false;
				m_blostobj = true;
				m_isTracked = false;
				m_bRegionEntry = false;
				isFocus = false;
				isStop = true;
				m_eCmdDirFlip = FLIP_NONE;
				m_objCurHorzon = 0.0;
				m_objCurVertical = 0.0;
				m_objAngle = 0.0;
				m_objMaxHorzon = 0.0;
				m_objMaxVertical = 0.0;
				m_objDisCenterRatio = 0.0;
				m_panSpeed = 0;
				m_tiltSpeed = 0;
				rs_memset_s(&m_stPicinfo, sizeof(m_stPicinfo), 0, sizeof(m_stPicinfo));
				m_s32SetMaxMultiple = 0;
				m_s32ActualFactor = 0;
				m_s32DisplayFactor = 0;
				m_bSelfAdaptModeEnble = false;
				TarckScene = -1;
				muc_Dimensions = -1;
			}

			~ptztrack()
			{
			}

		private:
			void clearAllObjCache();

		private:
			static RESSIZE_T Size2localSize(const Resolution_E &res);
			static OBJ_POINT_T addp(const OBJ_POINT_T &a, const OBJ_POINT_T &b);
			OBJ_POINT_T dumpPoint(std::list<OBJ_POINT_T> &plist);
			void dealPoint();

			void dealSpeedRange(float *pRatio, SPEED_RANGE_T &HSpeed);
			void getSpeedRange(SPEED_GEAR_E SpeedGear, float &minSpeed, float &maxSpeed);

			void dealMove();
			void moveStop();
			void copyPoint();
			DOME_OPERA_CTRL_CMD_E cmdExchange(DOME_OPERA_CTRL_CMD_E srcCmd);
			DOME_OPERA_CTRL_CMD_E direction(float angle);
			void curZoomFieldAngle(float &hfla, float &vfla);
			void stopFocusProcess();
			void startFocusProcess();
			void isStartFocusProcess(RSFOCUS_MODE_T mode);
			bool isMoveingFocus();
			/*pic info*/
			const PIC_PARA_T &getPicInfo();
			/*fieldoV info*/
			void resetAxisMap(const AXIS_TYPE_E type);
			void notifyLoss();

		private:
			void startTask();
			void stopTask();
			void notifystop();
			static void trackingProcess(void *param);
			void trackingProcessTask();

			void startAdaptiveZoom();
			void stopAdaptiveZoom();
			static void selfAdaptProcess(void *param);
			void selfAdaptProcesssTask();

		private:
			struct moveCorrectHandle
			{
				std::atomic<bool> bstart;
				//std::atomic<bool> breturn;
				std::atomic<int> s32Tracking;
				bool bstopThread;

				unsigned int u32Cnt;
				unsigned int u32StartpanSpeed;
				unsigned int u32StarttiltSpeed;

				unsigned int u32TmppanSpeed;
				unsigned int u32TmptiltSpeed;

				unsigned int u32LastTrackTime;		
				unsigned int u32LostTrackTime;		
				bool bAutoIsMultiple;				
				bool lastTrackTimeFlag;             

				DOME_OPERA_CTRL_CMD_E u32Where;
				std::shared_ptr<std::thread> 	m_MoveCorrectThread;			
				std::function<void(RSFOCUS_MODE_T)> 		m_isStartAFfunc;		 	 	
				std::function<bool(void)>		m_isMoveingFocusfunc;	 	 	
				moveCorrectHandle(const std::function<void(RSFOCUS_MODE_T)> &_isStartAFfunc,
								  const std::function<bool(void)> &_isMoveingFocusfunc):
				m_isStartAFfunc(_isStartAFfunc), m_isMoveingFocusfunc(_isMoveingFocusfunc), bstart(false), s32Tracking(0), bstopThread(false), u32Cnt(0), u32StartpanSpeed(0), u32StarttiltSpeed(0), u32TmppanSpeed(0), u32TmptiltSpeed(0), u32LastTrackTime(300), u32LostTrackTime(4), u32Where(DOME_OPERA_PTZCTR_STOP), bAutoIsMultiple(false),lastTrackTimeFlag(false)
				{
					m_MoveCorrectThread.reset();
				}

				~moveCorrectHandle() {}
				void resetCnt();
				void startMoveCorrect();
				void stopMoveCorrect();
				static void MoveCorrectProcessThread(void *para);
				void MoveCorrectProcessTask();
				// void presetReturn();
				// void cancelReturn();
				void returnStatus();

				void setTrack(int trackState);
				void cancelTrack();

				void setTrackTime(unsigned int lastTrackTime, unsigned int lostTrackTime = 5);
				void move(DOME_OPERA_CTRL_CMD_E cmd, unsigned int panSpeed, unsigned int tiltSpeed);
			};

		private:
			std::shared_ptr<moveCorrectHandle> m_ptrmoveCorrectHandle;
			std::shared_ptr<std::thread> m_Thread;
			std::shared_ptr<std::thread> m_adaptThread;
			std::function<void(const CTRC_TARGET_TRACK_T &)> ptr_ctrTrackObj;
			/*main status*/
			bool m_bstop;	 
			bool m_blostobj; 
			bool m_binit;
			bool m_bmove;
			bool m_isTracked;

			float m_maxAreaRatio = 0.03;
			bool m_bRegionEntry;
			/*focus status*/
			bool isFocus;
			/*motor status*/
			bool isStop;
			DOME_OPERA_CTRL_CMD_E lastcmd;
			CMD_DIR_FLIP_E m_eCmdDirFlip;
			/*hand info*/
			// float m_objMode;
			float m_objCurHorzon;
			float m_objCurVertical;
			float m_objAngle;
			// float m_objMaxMode;
			float m_objMaxHorzon;
			float m_objMaxVertical;

			float m_objDisCenterRatio;

			int m_panSpeed;
			int m_tiltSpeed;
			float m_f32Ratio[3]; 

			float m_areaCoefficient{};
			/*obj info*/
			std::mutex mutlock;
			std::mutex mutxLock;
			std::condition_variable cvlock;
			std::condition_variable cvtlock;
			std::mutex objCacheLock;
			std::list<std::tuple<int, int, OBJ_POINT_T, OBJ_POINT_T>> catchObjCache;

			std::tuple<int, int, OBJ_POINT_T, OBJ_POINT_T> lastObjCache;
			std::list<OBJ_RECT_T> m_stObjRectlist;

			std::list<SIGNELAXIS_FOVL_VAL_T> m_stAlwalyObjRectlist;

			// std::list<TARGET_INFO_T> m_stTargetInfolist;

			int m_s32CurCatchid;
			int m_s32LastCatchid;
			/*pic info*/
			PIC_PARA_T m_stPicinfo;
			std::mutex m_picInfoLock;
			/*fieldoV info*/
			std::map<AXIS_TYPE_E, AXIS_INFO_T> m_mapAxisInfo;
			TrackMode_E m_bTrackMode;
			TrackMode_E m_bLastTrackMode;

			int m_s32SetMaxMultiple;	
			int m_s32ActualFactor;		
			int m_s32DisplayFactor;		
			bool m_bSelfAdaptModeEnble; 
			int TarckScene;				
			std::mutex mutlockScene;
			int m_s32LastId;			
			int m_bZoomInIsMultiple;       
			bool m_bDotifyLoss;			
			int muc_Dimensions; 	
		};
	}
}

typedef domeptzfunc::intobjtrack::ptztrack ptztrack;

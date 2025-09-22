#if __RS_DOME__
#include "target_track.h"
#include "intelligent.h"
#include <sys/prctl.h>
#include "mainthread.h"

#define INT_IMG_WIDTH   (640)
#if defined (__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC379G__)
#define INT_IMG_HEIGHT  (352)
#endif

void CTargetTrack::TargetTrackProcess(void *param) 
{
    prctl(PR_SET_NAME, "TargetTrack_Process");
    CTargetTrack *TargetTrackThread = static_cast<CTargetTrack *>(param);
    while (TargetTrackThread->m_Thread_stat)
    {
		if(TargetTrackThread->m_Run)
		{
        	TargetTrackThread->Target_Track_Process();
			usleep(50*1000); //0.1S 10ms
		}
		else
		{
			usleep(1000*1000); //1S
		}
    }
}


/* void RS_Camera_Rotate(int flag, INT_OBJ result_obj)
{
	//DEBUG("RS_Camera_Rotate: result_obj_out[%d]->(%f,%f,%f,%f),flag:%d\n",result_obj.Id,result_obj.Top,result_obj.Bottom,
    //		result_obj.Left,result_obj.Right,flag);
    return ;
	//DEBUG("\e[1;35m [%s]<%d>[---lt(%f,%f)-rb(%f,%f)---]\033[0m\n",__func__,__LINE__,x1,y1,x2,y2);
} */

CTargetTrack::CTargetTrack()
{
}

CTargetTrack::~CTargetTrack()
{
}

bool CTargetTrack::getTargetTrackThreadRunFg() const
{
	return m_Thread_stat;
}

int CTargetTrack::startTargetTrackThread()
{
    if (!m_Thread)
    {
        m_Thread = std::make_shared<std::thread>(TargetTrackProcess, this); 
        m_Thread_stat = true;
		m_Run = false;
    }
    return 0;
}

int CTargetTrack::stopTargetTrackThread()
{
    if (m_Thread)
    {
	    m_Thread_stat = false;
		m_Thread->join();
		m_Run = false;
    }
    return 0;
}


int CTargetTrack::stop_Target_Track()
{DEBUG("lxlxlx===(%d)-<%s>:++++++\n",__LINE__, __FUNCTION__);
	m_Run = false;
    return 0;
}

int CTargetTrack::Target_Track_SetPara(int Set_Mode, INT_CONTROL_TYPE_E Set_Func, INT_OBJ Set_obj)
{
    DEBUG("lxlxlx===(%d)-<%s>: %d,%d,%d,%d,%p\n",__LINE__, __FUNCTION__, mode, func, track_stat, m_Thread_stat, this);
    mode = Set_Mode;
    func = Set_Func;
    if (mode == 1)
    {
        current_obj = Set_obj;
    }

	if(mode != 0)
	{
		m_Run = true;
	}
    return 0;
}

int CTargetTrack::Target_Track_SetCallFunc(funcGetTrackTraget Camera_Rotate_out)
{
    m_funcGetTrackTraget = Camera_Rotate_out; 
    return 0;
}

int CTargetTrack::Target_Track_GetDetObjs()
{
	//CIntelligent *pAlgIntelligent = CIntelligent::Instance();
	//CIntfInt *pCIntfInt = CIntelligent::Instance();
    
    if(1/*pAlgIntelligent->RS_GetEnableAlgFg() == RS_TRUE && pCIntfInt->m_stIntInfo.bGetImgState == RS_TRUE*/)
	{
		//DEBUG("lxlxlx===(%d)-<%s>: %d,%d,%d,%d,%p\n",__LINE__, __FUNCTION__, mode, func, track_stat, m_Thread_stat, this);
		//DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++++++++++++++++++++\033[0m\n", __func__, __LINE__);
    	if(func == E_INT_CONTROL_PID || func == E_INT_CONTROL_LCD || func ==E_INT_CONTROL_DLPD)
	    {
			//DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++++++++++++++++++++\033[0m\n", __func__, __LINE__);
			pthread_mutex_lock(&CIntelligent::Instance()->m_TrackObjsLock);
			if(!CIntelligent::Instance()->m_qTrackObjs.empty())
			{
				//DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++++++++++++++++++++\033[0m\n", __func__, __LINE__);
				
				std::vector<seint::IntObject> vectorObjs = CIntelligent::Instance()->m_qTrackObjs.front()->objs;
				//INT_DATA_S INTDatas = {};
				//intfbuf::in_<seint::IntObjects> = INTDatas{}
				//Size_t stSize{};
				DetObjs.clear();
				INT_OBJ tmp_obj;
				for(int i=0; i<vectorObjs.size(); i++)
				{
					tmp_obj.Top = vectorObjs[i].rect.y * INT_IMG_HEIGHT;
					tmp_obj.Bottom = (vectorObjs[i].rect.y + vectorObjs[i].rect.height) * INT_IMG_HEIGHT;
					tmp_obj.Left = vectorObjs[i].rect.x * INT_IMG_WIDTH;
					tmp_obj.Right = (vectorObjs[i].rect.x + vectorObjs[i].rect.width) * INT_IMG_WIDTH;
					tmp_obj.Id = vectorObjs[i].id;
					DetObjs.push_back(tmp_obj);
				}
				CIntelligent::Instance()->m_qTrackObjs.pop();
				
				//DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++++++++++++++++++++\033[0m\n", __func__, __LINE__);
				
			}
			else
			{
				DetObjs.clear();
				//DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++++++++++++++++++++\033[0m\n", __func__, __LINE__);
			}
			pthread_mutex_unlock(&CIntelligent::Instance()->m_TrackObjsLock);
			return 0;

	    }
	}
	return -1;

    //DEBUG("INT_DetObjs num:%d func:%d\n",DetObjs.size(),func);

}

int CTargetTrack::Target_Track_GetInitObj()
{
    //DEBUG("lxlxlx===(%d)-<%s>: %d,%d,%d,%d,%d\n",__LINE__, __FUNCTION__, mode, func, track_stat, m_Thread_stat, DetObjs.size());
    if(mode == 0) 
    {
        //DEBUG("SetObj->(%f,%f,%f,%f),mode:%d\n",current_obj.Top,current_obj.Bottom,current_obj.Left,current_obj.Right,mode);
        track_stat = 0; 
        return 0;
    }

    if(mode == 1) 
    {
		if ((current_obj.Right - current_obj.Left) * (current_obj.Bottom - current_obj.Top) <= 0) 
		{																						  // printf("\e[1;35m [%s]<%d>[-------]\033[0m\n",__func__,__LINE__);
			track_stat = 0;																		  
			return 0;
		}

        if(DetObjs.size() > 0 && !track_stat) 
        {
            //DEBUG("SetObj->(%f,%f,%f,%f),mode:%d\n",current_obj.Top,current_obj.Bottom,current_obj.Left,current_obj.Right,mode);
            float ious[DetObjs.size()] = {};
			for (int i = 0; i < DetObjs.size(); i++)
			{
                
                float x1 = std::max(current_obj.Left, DetObjs[i].Left);
                float y1 = std::max(current_obj.Top, DetObjs[i].Top);
                float x2 = std::min(current_obj.Right, DetObjs[i].Right);
                float y2 = std::min(current_obj.Bottom, DetObjs[i].Bottom);

                float w = ((x2 - x1 + 1) > 0) ? (x2 - x1 + 1) : 0;
                float h = ((y2 - y1 + 1) > 0) ? (y2 - y1 + 1) : 0;
                float area1 = w * h; 

                float rect_area1 = (current_obj.Bottom - current_obj.Top) * (current_obj.Right - current_obj.Left);
                float rect_area2 = ((DetObjs[i].Bottom - DetObjs[i].Top) * (DetObjs[i].Right - DetObjs[i].Left));
                float area2 = (rect_area1 + rect_area2) - area1; 

                ious[i] = area1/area2;
            }

            
			int max_id = 0;
			for (int i = 0; i < DetObjs.size(); i++)
			{
				if (ious[i] >= ious[max_id])
				{
					max_id = i;
				}
				//DEBUG("\e[1;35m [%s]<%d>[----ious[i]=%f-ious[max_id]=%f--]\033[0m\n",__func__,__LINE__,ious[i],ious[max_id]);
			}

			if(ious[max_id] > 0.5)
            {
                current_obj.Left = DetObjs[max_id].Left;
                current_obj.Top = DetObjs[max_id].Top;
                current_obj.Right = DetObjs[max_id].Right;
                current_obj.Bottom = DetObjs[max_id].Bottom;
                current_obj.Id = DetObjs[max_id].Id;

                result_obj.Left = current_obj.Left / INT_IMG_WIDTH;
                result_obj.Right = current_obj.Right / INT_IMG_WIDTH;
                result_obj.Top = current_obj.Top / INT_IMG_HEIGHT;
                result_obj.Bottom = current_obj.Bottom / INT_IMG_HEIGHT;
                result_obj.Id = current_obj.Id;
                track_stat = 1; 
                lost_times = 0; 
            }
			else
			{
				INT_OBJ min_current_obj = {};
				min_current_obj.Left = current_obj.Left - 10;
				min_current_obj.Top = current_obj.Top - 10;
				min_current_obj.Right = current_obj.Right + 10;
				min_current_obj.Bottom = current_obj.Bottom + 10;
				float minious[DetObjs.size()] = {};
				for (int i = 0; i < DetObjs.size(); i++)
				{
					
					float x1 = std::max(min_current_obj.Left, DetObjs[i].Left);
					float y1 = std::max(min_current_obj.Top, DetObjs[i].Top);
					float x2 = std::min(min_current_obj.Right, DetObjs[i].Right);
					float y2 = std::min(min_current_obj.Bottom, DetObjs[i].Bottom);

					float w = ((x2 - x1 + 1) > 0) ? (x2 - x1 + 1) : 0;
					float h = ((y2 - y1 + 1) > 0) ? (y2 - y1 + 1) : 0;
					float area1 = w * h; 

					float rect_area1 = (min_current_obj.Bottom - min_current_obj.Top) * (min_current_obj.Right - min_current_obj.Left);
					float rect_area2 = ((DetObjs[i].Bottom - DetObjs[i].Top) * (DetObjs[i].Right - DetObjs[i].Left));
					float area2 = (rect_area1 + rect_area2) - area1; 

					minious[i] = area1/area2;
				}

				
				int max_id = 0;
				for (int i = 0; i < DetObjs.size(); i++)
				{
					if (minious[i] >= minious[max_id])
					{
						max_id = i;
					}
					//DEBUG("\e[1;35m [%s]<%d>[----ious[i]=%f-ious[max_id]=%f--]\033[0m\n",__func__,__LINE__,ious[i],ious[max_id]);
				}

				if(minious[max_id] > 0.5)
				{
					current_obj.Left = DetObjs[max_id].Left;
					current_obj.Top = DetObjs[max_id].Top;
					current_obj.Right = DetObjs[max_id].Right;
					current_obj.Bottom = DetObjs[max_id].Bottom;
					current_obj.Id = DetObjs[max_id].Id;

					result_obj.Left = current_obj.Left / INT_IMG_WIDTH;
					result_obj.Right = current_obj.Right / INT_IMG_WIDTH;
					result_obj.Top = current_obj.Top / INT_IMG_HEIGHT;
					result_obj.Bottom = current_obj.Bottom / INT_IMG_HEIGHT;
					result_obj.Id = current_obj.Id;
				}
				track_stat = 1; 
                lost_times = 0; 
			}
            //DEBUG("current_obj->(%f,%f,%f,%f),mode:%d\n",current_obj.Top,current_obj.Bottom,current_obj.Left,current_obj.Right,mode);
        }
    }
    else if(mode == 2) 
    {
        if(DetObjs.size() > 0 && !track_stat) 
        {
            current_obj.Left = DetObjs[0].Left;
            current_obj.Top = DetObjs[0].Top;
            current_obj.Right = DetObjs[0].Right;
            current_obj.Bottom = DetObjs[0].Bottom;
            current_obj.Id = DetObjs[0].Id;
            float max_area = (current_obj.Bottom - current_obj.Top) * (current_obj.Right - current_obj.Left);
            //DEBUG("SetObj->(%f,%f,%f,%f),mode:%d\n",current_obj.Top,current_obj.Bottom,current_obj.Left,current_obj.Right,mode);

            for(int i=1; i<DetObjs.size(); i++)
            {
                float area = (DetObjs[i].Bottom - DetObjs[i].Top) * (DetObjs[i].Right - DetObjs[i].Left);
                if(area > max_area)
                {
                    max_area = area;
                    current_obj.Left = DetObjs[i].Left;
                    current_obj.Top = DetObjs[i].Top;
                    current_obj.Right = DetObjs[i].Right;
                    current_obj.Bottom = DetObjs[i].Bottom;
                    current_obj.Id = DetObjs[i].Id;
                }
            }
			//DEBUG("\033[1;31;40m<%s>(%d)[---current_obj.Id=%d---]\033[0m\n", __func__, __LINE__,current_obj.Id);
            //DEBUG("current_obj->(%f,%f,%f,%f),mode:%d\n",current_obj.Top,current_obj.Bottom,current_obj.Left,current_obj.Right,mode);
            result_obj.Left = current_obj.Left / INT_IMG_WIDTH;
            result_obj.Right = current_obj.Right / INT_IMG_WIDTH;
            result_obj.Top = current_obj.Top / INT_IMG_HEIGHT;
            result_obj.Bottom = current_obj.Bottom / INT_IMG_HEIGHT;
            result_obj.Id = current_obj.Id;
            track_stat = 1; 
            lost_times = 0; 
        }
    }

    //DEBUG("InitObj->(%f,%f,%f,%f) mode:%d\n",result_obj.Top,result_obj.Bottom,result_obj.Left,result_obj.Right,mode);
    return 0;
}

int CTargetTrack::Target_Track_Process()
{
    //DEBUG("lxlxlx===(%d)-<%s>: %d,%d,%d,%d,%p\n",__LINE__, __FUNCTION__, mode, func, track_stat, m_Thread_stat, this);
    if(0 == Target_Track_GetDetObjs()) 
    {
	    if(!track_stat) 
	    {
	        Target_Track_GetInitObj(); 
	    }
	    else 
	    {
	    	//DEBUG("\033[1;33m [%s]<%d>[-track_stat=%d---DetObjs.size()=%d--lost_times=%d-current_obj.Id=%d-]\033[0;39m\n",__func__,__LINE__,track_stat,DetObjs.size(),lost_times,current_obj.Id);
	        if(DetObjs.size() == 0)
	        {
	            lost_times++; 
	            if(lost_times >= 20)
	            {
		        	result_obj.Left = 0.0;
	                result_obj.Right = 0.0;
	                result_obj.Top = 0.0;
	                result_obj.Bottom = 0.0;
				}
	        }
	        else
	        {
	            for(int i=0; i<DetObjs.size(); i++)
	            {
					//DEBUG("\033[1;33m [%s]<%d>[--DetObjs[i].Id=%d-]\033[0;39m\n",__func__,__LINE__,DetObjs[i].Id);
	                if(current_obj.Id == DetObjs[i].Id) 
	                {
	                    current_obj.Left = DetObjs[i].Left;
	                    current_obj.Top = DetObjs[i].Top;
	                    current_obj.Right = DetObjs[i].Right;
	                    current_obj.Bottom = DetObjs[i].Bottom;

	                    result_obj.Left = current_obj.Left / INT_IMG_WIDTH;
	                    result_obj.Right = current_obj.Right / INT_IMG_WIDTH;
	                    result_obj.Top = current_obj.Top / INT_IMG_HEIGHT;
	                    result_obj.Bottom = current_obj.Bottom / INT_IMG_HEIGHT;
	                    lost_times = 0; 
	                    break;
	                }

	                if(i == DetObjs.size()-1)
	                {
	                    lost_times++; 
	                    if(lost_times >= 20)
			            {
				        	result_obj.Left = 0.0;
			                result_obj.Right = 0.0;
			                result_obj.Top = 0.0;
			                result_obj.Bottom = 0.0;
						}
	                }
	            }

				if(m_funcGetTrackTraget)
				{
					m_funcGetTrackTraget(this->track_stat, this->result_obj); 
				}
	        }

	        if(lost_times > 20) 
	        {
	            track_stat = 0; 
	            memset(&current_obj, 0, sizeof(current_obj)); 
	            memset(&result_obj, 0, sizeof(result_obj)); 
				if(m_funcGetTrackTraget)
				{
					m_funcGetTrackTraget(this->track_stat, this->result_obj); 
				}
	        }


	    }

    }
    // DEBUG("lxlxlx===(%d)-<%s>: %d,%d,%d,%d,%d,%p\n",__LINE__, __FUNCTION__, mode, func, track_stat, m_Thread_stat, lost_times,this);
    // DEBUG("mode:%d,func:%d,track_stat:%d,lost_times:%d\n",mode,func,track_stat,lost_times);
     //DEBUG("current_obj[%d]->(%f,%f,%f,%f)\n",current_obj.Id,current_obj.Top,current_obj.Bottom,current_obj.Left,current_obj.Right);
    // DEBUG("result_obj[%d]->(%f,%f,%f,%f)\n",result_obj.Id,result_obj.Top,result_obj.Bottom,result_obj.Left,result_obj.Right);

    return 0;
}
#endif

#include "ms41908protocol.h"
#include "dome_ptzctrl.h"

namespace ms41908protocol
{
    namespace detail
    {

		int ctrMS41908Protocol::initMS41908Protocol(int Pan4type, bool isvail, int returnHPos, int returnVPos)
		{
			if(Pan4type < MS41908_DEVICE_ILLEGAL) 
			{
				Ms41908Opera::Instance()->initCMs41908Opera(static_cast<MS41908_DEVICE_E>(Pan4type), isvail, returnHPos, returnVPos,
															[&](MS41908_CODEACT_E cmd, MS41908_CMD_REP_ARG_T& arg){
																return handlesendCmd(cmd, arg);
															});
				m_binit = true;
			}
			else
			{
				DOMEDEBUG(DBG_LEVE_ERR, "initMS41908Protocol type err");
			}
			return 0;
		}

		void ctrMS41908Protocol::handleRecvCmd(const vector<int>& cmd)
		{
			if(!m_binit)
			{
				DOMEDEBUG(DBG_LEVE_WRN, "handleRecvCmd type no init");
				switch (cmd[0])
				{
					case DOME_OPERA_CTRLENS_FOCUS_STOP:
					case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:	
					case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP: 
					{
						MS41908_CMD_REP_ARG_T arg = {};
						if(cmd[0] == DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP)
						{
							handlesendCmd(ACT_SET_FOCUS_ZOOMSTOP, arg);
						}
						else if(cmd[0] == DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP)
						{
							handlesendCmd(ACT_SET_FOCUS_FOCUSSTOP, arg);
						}
						else
						{
							handlesendCmd(ACT_SET_FOCUS_STOP, arg);
						}
						break;
					}
					case DOME_OPERA_PTZCTR_ZOOM_IN:
					case DOME_OPERA_PTZCTR_ZOOM_OUT:
					case DOME_OPERA_PTZCTR_FOCUS_NEAR:
					case DOME_OPERA_PTZCTR_FOCUS_FAR:
					case DOME_OPERA_CTRLENS_FOCUS_LENSRESET:
					{
						MS41908_CMD_REP_ARG_T arg = {};
						if(cmd[0] == DOME_OPERA_PTZCTR_ZOOM_IN)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMIN;
						}
						else if(cmd[0] == DOME_OPERA_PTZCTR_ZOOM_OUT)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT;
						}
						else if(cmd[0] == DOME_OPERA_PTZCTR_FOCUS_NEAR)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_NEAR;
						}
						else if(cmd[0] == DOME_OPERA_PTZCTR_FOCUS_FAR)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_FAR;
						}
						else if(cmd[0] == DOME_OPERA_CTRLENS_FOCUS_LENSRESET)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_LENSRESET;
						}
						handlesendCmd(ACT_SET_FOCUS_MOVE, arg);
						break;
					}
					default:
					{
						DOMEDEBUG(DBG_LEVE_WRN, "cmd[0]:%d unuse!!",cmd[0]);
						break;
					}
				}
				return;
			}

            if(auto observe = Ms41908Opera::Instance()->ContinuousPtzInstance().lock())
            {
                switch (cmd[0])
				{
					case DOME_OPERA_PTZCTR_UP:
						observe->MoveUp(cmd[1]);
						break;
					case DOME_OPERA_PTZCTR_DOWN:
						observe->MoveDown(cmd[1]);
						break;
					case DOME_OPERA_PTZCTR_LEFT:
						observe->MoveLeft(cmd[1]);
						break;
					case DOME_OPERA_PTZCTR_RIGHT:
						observe->MoveRight(cmd[1]);
						break;
					case DOME_OPERA_PTZCTR_LEFTUP:
						observe->MoveLeftUp(cmd[1], cmd[2]);
						break;
					case DOME_OPERA_PTZCTR_LEFTDOWN:
						observe->MoveLeftDown(cmd[1], cmd[2]);
						break;
					case DOME_OPERA_PTZCTR_RIGHTUP:
						observe->MoveRightUp(cmd[1], cmd[2]);
						break;
					case DOME_OPERA_PTZCTR_RIGHTDOWN:
						observe->MoveRightDown(cmd[1], cmd[2]);
						break;
					case DOME_OPERA_PTZCTR_PRESET_GO:
						observe->MovePanTiltByPos(PTZ_NOMCU_SEEK_PAN_TILT_VALUE, cmd[1], cmd[2]);
						break;
					case DOME_OPERA_PTZCTR_STOP:
						observe->PanTiltStop();
						break;
					case DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA:
						observe->PanTiltReset();
						break;
					case DOME_OPERA_CTRLENS_FOCUS_STOP:
					case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:	
					case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP: 
					{
						MS41908_CMD_REP_ARG_T arg = {};
						if(cmd[0] == DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP)
						{
							handlesendCmd(ACT_SET_FOCUS_ZOOMSTOP, arg);
						}
						else if(cmd[0] == DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP)
						{
							handlesendCmd(ACT_SET_FOCUS_FOCUSSTOP, arg);
						}
						else
						{
							handlesendCmd(ACT_SET_FOCUS_STOP, arg);
						}
						break;
					}
					case DOME_OPERA_PTZCTR_ZOOM_IN:
					case DOME_OPERA_PTZCTR_ZOOM_OUT:
					case DOME_OPERA_PTZCTR_FOCUS_NEAR:
					case DOME_OPERA_PTZCTR_FOCUS_FAR:
					case DOME_OPERA_CTRLENS_FOCUS_LENSRESET:
					{
						MS41908_CMD_REP_ARG_T arg = {};
						if(cmd[0] == DOME_OPERA_PTZCTR_ZOOM_IN)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMIN;
						}
						else if(cmd[0] == DOME_OPERA_PTZCTR_ZOOM_OUT)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT;
						}
						else if(cmd[0] == DOME_OPERA_PTZCTR_FOCUS_NEAR)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_NEAR;
						}
						else if(cmd[0] == DOME_OPERA_PTZCTR_FOCUS_FAR)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_FAR;
						}
						else if(cmd[0] == DOME_OPERA_CTRLENS_FOCUS_LENSRESET)
						{
							arg.tag = DOME_OPERA_CTRLENS_FOCUS_LENSRESET;
						}
						handlesendCmd(ACT_SET_FOCUS_MOVE, arg);
						break;
					}
					case DOME_OPERA_PTZCTR_3D_POSITION:
					{
						MS41908_TASK_COMM_ARG_T stMS41908TaskArg;
						stMS41908TaskArg.st3dStateArg.x1 = cmd[1];
						stMS41908TaskArg.st3dStateArg.y1 = cmd[2];
						stMS41908TaskArg.st3dStateArg.x2 = cmd[3];
						stMS41908TaskArg.st3dStateArg.y2 = cmd[4];
						DomeTaskQueue<Ms41908TaskInfo>::Instance()->pushTask(std::move(std::make_unique<Ms41908TaskInfo>(MS41908_Task_Type_3dPosion, stMS41908TaskArg)));
						break;
					}
					default:
					{
						DOMEDEBUG(DBG_LEVE_WRN, "cmd[0]:%d unuse!!",cmd[0]);
						break;
					}
				}
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "obj no live !!");
            }

			return;
		}

		void ctrMS41908Protocol::handlesendCmd(MS41908_CODEACT_E cmd, MS41908_CMD_REP_ARG_T& arg)
		{
			if(!m_binit)
			{
				DOMEDEBUG(DBG_LEVE_WRN, "handleRecvCmd type no init");
			}

			DOMEDEBUG(DBG_LEVE_INFO, "before arg.tag:%d", arg.tag);
			if(cmd == ACT_SET_FOCUS_ONEPUSH)
			{
				arg.tag = DOME_OPERA_CTRMS41908_SET_ONEPUSH;
				arg.cmdtype = ms41908upcodeup_command_no_1;
			}
			else if(cmd == ACT_SET_PTZ_RADPOS)
			{
				arg.tag = DOME_OPERA_CTRMS41908_SET_RADPOS;
				arg.cmdtype = ms41908upcodeup_command_no_1;
			}
			else if(cmd == ACT_GET_PTZ_RADPOS)
			{
				arg.tag = DOME_OPERA_CTRMS41908_GET_RADPOS;
				arg.cmdtype = ms41908upcodeup_command_no_2;
			}
			else if(cmd == ACT_GET_ZOOM_VALUE)
			{
				arg.tag = DOME_OPERA_CTRMS41908_GET_ZOOM_VALUE;
				arg.cmdtype = ms41908upcodeup_command_no_2;
			}
			else if(cmd == ACT_GET_FIELD_ANGLEH)
			{
				arg.tag = DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEH;
				arg.cmdtype = ms41908upcodeup_command_no_2;
			}
			else if(cmd == ACT_GET_FIELD_ANGLEV)
			{
				arg.tag = DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEV;
				arg.cmdtype = ms41908upcodeup_command_no_2;
			}
			else if(cmd == ACT_SET_FOCUS_ZOOMSTOP)
			{
				arg.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP;
				arg.cmdtype = ms41908upcodeup_command_no_1;
			}
			else if(cmd == ACT_SET_FOCUS_FOCUSSTOP)
			{
				arg.tag = DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP;
				arg.cmdtype = ms41908upcodeup_command_no_1;
			}
			else if(cmd == ACT_SET_FOCUS_STOP)
			{
				arg.tag = DOME_OPERA_CTRLENS_FOCUS_STOP;
				arg.cmdtype = ms41908upcodeup_command_no_1;
			}
			else if(cmd == ACT_SET_FOCUS_MOVE)
			{
				arg.cmdtype = ms41908upcodeup_command_no_1;
			}
			else if(cmd == ACT_GET_ALL)
			{
				arg.tag = DOME_OPERA_CTRMS41908_GET_ALLNEED_VAL;
				arg.cmdtype = ms41908upcodeup_command_no_2;
			}
			//repCodeToMcu(code);
			DOMEDEBUG(DBG_LEVE_INFO, "after arg.tag:%d", arg.tag);
			ptzctrl::Instance()->domeControl(arg);

		}
	}
}
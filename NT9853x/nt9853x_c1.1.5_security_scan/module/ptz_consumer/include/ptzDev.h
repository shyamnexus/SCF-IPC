#ifndef _PTZ_DEV_H_
#define _PTZ_DEV_H_

#include "commondebug.h"


namespace ipccommon
{
	namespace devhal 
	{
		namespace ptzDev
	    {
			// Timestamp for debug
			#define PRINT_TIMESTAMP(fmt, ...) \
				do{ \
					struct timespec ts; \
					clock_gettime(CLOCK_MONOTONIC, &ts); \
					printf("%s (%ld.%03ld)\n", fmt, ts.tv_sec, (ts.tv_nsec)/1000000, ##__VA_ARGS__); \
				}while(0)

			__attribute__((unused))static struct timespec __last_ts;
			#define PRINT_TIME_START() \
				do{ \
					clock_gettime(CLOCK_MONOTONIC, &__last_ts); \
				}while(0)
			#define PRINT_TIME_END(fmt, ...) \
				do{ \
					struct timespec ts; \
					clock_gettime(CLOCK_MONOTONIC, &ts); \
					printf("%s (%ldms)\n", fmt, ts.tv_sec * 1000 + ts.tv_nsec / 1000000 - __last_ts.tv_sec * 1000 - __last_ts.tv_nsec / 1000000, ##__VA_ARGS__); \
				}while(0)

			#define LENS_DEV "/dev/MS41908_dev_ptz"

			#if 1 
			typedef struct _RS_MTR_CTL_CMD {
				RS_S32 argu[2];
				RS_S32 data[2];
			} RS_MTR_CTL_CMD;

			typedef struct _RS_MTR_CTL_LCMD {
				RS_S32 argu[16];
				RS_S32 data[16];
			} RS_MTR_CTL_LCMD;

			typedef struct _RS_MTR_MOTOR_MISC {
				RS_U32 cmd_type;
				RS_MTR_CTL_LCMD ctl_cmd;
			} RS_MTR_MOTOR_MISC;

			typedef struct _RS_MTR_MOTOR_PARA {
				RS_U32 cmd_type;
				RS_MTR_CTL_CMD ctl_cmd;
			} RS_MTR_MOTOR_PARA;

			typedef enum _RS_MTR_GET_TILT_CMD {
				RS_MTR_GET_TILT_SPEED = 1,
				RS_MTR_GET_TILT_FOCAL_LENGTH,
				RS_MTR_GET_TILT_RANGE,
				RS_MTR_GET_TILT_POSITION,
				RS_MTR_GET_TILT_BUSY_STATUS,
				RS_MTR_GET_MOTION_QUEUE_CMD_STATUS,
			} RS_MTR_GET_TILT_CMD;

			typedef enum _RS_MTR_SET_TILT_CMD {
				RS_MTR_SET_TILT_INIT = 1,
				RS_MTR_SET_TILT_SPEED,
				RS_MTR_SET_TILT_ASSIGN_POSITION,
				RS_MTR_SET_TILT_FOCAL_LENGTH,
				RS_MTR_SET_TILT_POSITION,
				RS_MTR_SET_TILT_POSITION_IN_QUEUE,
				RS_MTR_SET_TILT_PRESS,
				RS_MTR_SET_TILT_RELEASE,
			} RS_MTR_SET_TILT_CMD;

			typedef enum _RS_MTR_GET_PAN_CMD {
				RS_MTR_GET_PAN_SPEED = 1,
				RS_MTR_GET_PAN_SECTION_POS,
				RS_MTR_GET_PAN_MAX_SECTION_POS,
				RS_MTR_GET_PAN_POSITION,
				RS_MTR_GET_PAN_BUSY_STATUS,
			} RS_MTR_GET_PAN_CMD;

			typedef enum _RS_MTR_SET_PAN_CMD {
				RS_MTR_SET_PAN_INIT = 1,
				RS_MTR_SET_PAN_SPEED,
				RS_MTR_SET_PAN_ASSIGN_POSITION,
				RS_MTR_SET_PAN_SECTION_POS,
				RS_MTR_SET_PAN_POSITION,
				RS_MTR_SET_PAN_PRESS,
				RS_MTR_SET_PAN_RELEASE,
				RS_MTR_SET_PAN_TILT_BOTH_MOV,
				RS_MTR_SET_PAN_POSITION_CALI,
				RS_MTR_SET_PAN_FINISH,
			} RS_MTR_SET_PAN_CMD;

			typedef enum _RS_MTR_GET_LED_CMD {
				RS_MTR_GET_LED_STAS = 1,
			} RS_MTR_GET_LED_CMD;

			typedef enum _RS_MTR_SET_LED_CMD {
				RS_MTR_SET_LED_OPEN = 1,
				RS_MTR_SET_LED_CLOSE,
			} RS_MTR_SET_LED_CMD;

			typedef enum _RS_MTR_GET_APERTURE_CMD {
				RS_MTR_GET_APERTURE_INFO = 1,
				RS_MTR_GET_APERTURE_FNO,
				RS_MTR_GET_APERTURE_SECTION_POS,
				RS_MTR_GET_APERTURE_POSITION,
				RS_MTR_GET_APERTURE_FLUX_RATIO,
				RS_MTR_GET_APERTURE_BUSY_STATUS,
			} RS_MTR_GET_APERTURE_CMD;

			typedef enum _RS_MTR_SET_APERTURE_CMD {
				RS_MTR_SET_APERTURE_INIT = 1,
				RS_MTR_SET_APERTURE_ASSIGN_POSITION,
				RS_MTR_SET_APERTURE_SECTION_POS,
				RS_MTR_SET_APERTURE_POSITION,
				RS_MTR_SET_APERTURE_FLUX_RATIO,
			} RS_MTR_SET_APERTURE_CMD;

			#define  CAM_MAGIC	    'D'

			#define	RS_MTR_GET_REG       			_IOW(CAM_MAGIC, 1, int)
			#define RS_MTR_SET_REG 	  				_IOW(CAM_MAGIC, 2, int)
			#define RS_MTR_GET_TILT_MS41908 		_IOW(CAM_MAGIC, 3, RS_MTR_MOTOR_PARA)
			#define RS_MTR_SET_TILT_MS41908 		_IOW(CAM_MAGIC, 4, RS_MTR_MOTOR_PARA)
			#define RS_MTR_GET_PAN_MS41908 			_IOW(CAM_MAGIC, 5, RS_MTR_MOTOR_PARA)
			#define RS_MTR_SET_PAN_MS41908 			_IOW(CAM_MAGIC, 6, RS_MTR_MOTOR_PARA)
			#define RS_MTR_GET_IRCUT_MS41908		_IOW(CAM_MAGIC, 7, RS_MTR_MOTOR_PARA)
			#define RS_MTR_SET_IRCUT_MS41908		_IOW(CAM_MAGIC, 8, RS_MTR_MOTOR_PARA)
			#define RS_MTR_GET_APERTURE_MS41908		_IOW(CAM_MAGIC, 9, RS_MTR_MOTOR_PARA)
			#define RS_MTR_SET_APERTURE_MS41908		_IOW(CAM_MAGIC, 10, RS_MTR_MOTOR_PARA)
			#define RS_MTR_GET_SHUTTER_MS41908		_IOW(CAM_MAGIC, 11, RS_MTR_MOTOR_PARA)
			#define RS_MTR_SET_SHUTTER_MS41908		_IOW(CAM_MAGIC, 12, RS_MTR_MOTOR_PARA)
			#define RS_MTR_GET_MISC_MS41908			_IOW(CAM_MAGIC, 13, RS_MTR_MOTOR_MISC)
			#define RS_MTR_SET_MISC_MS41908			_IOW(CAM_MAGIC, 14, RS_MTR_MOTOR_MISC)
			#define RS_MTR_SET_LED_ENABLE			_IOW(CAM_MAGIC, 15, RS_MTR_MOTOR_MISC)
			#define RS_MTR_GET_LED_STATUS			_IOW(CAM_MAGIC, 16, RS_MTR_MOTOR_MISC)

			#endif

			namespace __detail
			{
				class impl
				{
					RS_S32 m_ptzDrvFd;

				public:
					impl() : m_ptzDrvFd(-1)
					{

					}

					RS_S32 _init()
					{
						m_ptzDrvFd = open(LENS_DEV, O_RDWR, 0);
						if(m_ptzDrvFd < 0)
						{
							DEBUG("Open LENS_DEV error!");
							return -1;
						}

						RS_MTR_MOTOR_PARA pan_motor_para, tilt_motor_para;
						pan_motor_para.cmd_type = RS_MTR_SET_PAN_INIT;
						
						if (ioctl(m_ptzDrvFd, RS_MTR_SET_PAN_MS41908, &pan_motor_para) != 0) 
						{
							DEBUG("ioctl: RS_MTR_SET_PAN_MS41908  RS_MTR_SET_PAN_INIT failed");
							return -1;
						}	

						tilt_motor_para.cmd_type = RS_MTR_SET_TILT_INIT;
						
						if (ioctl(m_ptzDrvFd, RS_MTR_SET_TILT_MS41908, &tilt_motor_para) != 0) 
						{
							DEBUG("ioctl: RS_MTR_SET_TILT_MS41908  RS_MTR_SET_TILT_INIT failed");
							return -1;
						}
						return 0;
					}

					RS_S32 _deinit()
					{
						if (m_ptzDrvFd > 0)
						{
							close(m_ptzDrvFd);
						}
						return 0;
					}

					RS_S32 _move(RS_S32 panStep, RS_S32 tiltStep)
					{
						RS_MTR_MOTOR_PARA motor_para;
						RS_S32 ret = 0;

						if(m_ptzDrvFd <= 0)
						{
							DEBUG("file LENS_DEV not opened yet!");
							return -1;
						}
						motor_para.ctl_cmd.argu[0] = panStep;
						motor_para.ctl_cmd.argu[1] = tiltStep;
						motor_para.cmd_type = RS_MTR_SET_PAN_TILT_BOTH_MOV;
						// PRINT_TIME_START();
						// PRINT_TIMESTAMP("ioctl start");
						ret = ioctl(m_ptzDrvFd, RS_MTR_SET_PAN_MS41908, &motor_para);
						// PRINT_TIMESTAMP("ioctl end");
						// PRINT_TIME_END("ioctl");
						if(ret < 0)
						{
							DEBUG("Set pan and tilt move error!");
							return -1;
						}
						return 0;
					}
					
					RS_S32 _stop()
					{
						do
						{
							if(m_ptzDrvFd <= 0)
							{
								DEBUG("file LENS_DEV not opened yet!");
								return -1;
							}
							
							RS_MTR_MOTOR_PARA stMtrInfo{};
							stMtrInfo.cmd_type = RS_MTR_SET_PAN_FINISH;
							
							RS_U8 c_ioctl = 0;
							do
							{
								usleep(10 * 1000);
							}while(ioctl(m_ptzDrvFd, RS_MTR_SET_PAN_MS41908, &stMtrInfo) && (++c_ioctl < 3));
							
							if(c_ioctl >= 3) break;
							
							return 0;
						}while(0);
						
						fprintf(stderr, "<%s>(%d) @@ Operate MTR failed.\n", __FILE__, __LINE__);
						
						return -1;
					}
					
					RS_S32 _getPanPiState(RS_U8 &state)
					{
						RS_MTR_MOTOR_PARA led_para;

						led_para.cmd_type = RS_MTR_GET_LED_STAS;
						
						if (ioctl(m_ptzDrvFd, RS_MTR_GET_LED_STATUS, &led_para) < 0)
						{
							DEBUG("ioctl: RS_MTR_GET_LED_STATUS failed");
							return -1;
						}	
						state = led_para.ctl_cmd.data[0] & 0x10;
						return 0;
					}

					RS_S32 _getTiltPiState(RS_U8 &state)
					{
						RS_MTR_MOTOR_PARA led_para;

						led_para.cmd_type = RS_MTR_GET_LED_STAS;
						
						if (ioctl(m_ptzDrvFd, RS_MTR_GET_LED_STATUS, &led_para) < 0)
						{
							DEBUG("ioctl: RS_MTR_GET_LED_STATUS failed");
							return -1;
						}	
						state = led_para.ctl_cmd.data[0] & 0x01;
						return 0;
					}

					RS_S32 _setPiLedState(RS_U8 ledEnable)
					{
						RS_MTR_MOTOR_PARA led_para;
						if(ledEnable)
						{
							led_para.cmd_type = RS_MTR_SET_LED_OPEN;
						}
						else
						{
							led_para.cmd_type = RS_MTR_SET_LED_CLOSE;
						}
						if (ioctl(m_ptzDrvFd, RS_MTR_SET_LED_ENABLE, &led_para) < 0) {
							DEBUG("ioctl: RS_MTR_SET_LED_ENABLE failed");
							return -1;
						}
						return 0;
					}

					static impl &instance()
					{
						static impl s_impl;
						return s_impl;
					}
				};
			}

			inline RS_S32 init()
			{
				return __detail::impl::instance()._init();
			}

			inline RS_S32 deinit()
			{
				return __detail::impl::instance()._deinit();
			}

			inline RS_S32 move(RS_S32 panStep, RS_S32 tiltStep)
			{
				return __detail::impl::instance()._move(panStep, tiltStep);
			}

			inline RS_S32 stop()
			{
				return __detail::impl::instance()._stop();
			}

			inline RS_S32 getPanPiState(RS_U8 &state)
			{
				return __detail::impl::instance()._getPanPiState(state);
			}

			inline RS_S32 getTiltPiState(RS_U8 &state)
			{
				return __detail::impl::instance()._getTiltPiState(state);
			}

			inline RS_S32 setPiLedState(RS_U8 ledEnable)
			{
				return __detail::impl::instance()._setPiLedState(ledEnable);
			}
		}
	}
}

#endif

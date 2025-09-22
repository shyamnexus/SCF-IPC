/*
 
	created by     2011.1.8
*********************************************************************/
#ifndef __RSNetProtocol_h__
#define __RSNetProtocol_h__

#pragma pack(4)
#define RS_DVR_D9716L		0x5253060300050300LLU
#define RS_DVR_D9708		0x5253060300060200LLU
#define RS_DVR_D9704		0x5253060300060100LLU
#define RS_DVR_D9704170		0x5253060300080100LLU
#define RS_DVR_D9708S		0x5253060300070200LLU
#define RS_DVR_D9709S		0x5253060300070400LLU
#define RS_DVR_D9116		0x5253060000060300LLU
#define RS_DVR_D9116S		0x5253060300070300LLU
//#define RS_DVR_D9704SDI		0x5253060500050100LLU
#define RS_DVR_D9704SDI		0x5253060200050100LLU
//#define RS_DVR_D9708SDI		0x5253060500050200LLU
#define RS_DVR_D9708SDI		0x5253060200050200LLU

#define RS_DVR_D9104		0x5253060000010100LLU
#define RS_DVR_D9104B		0x5253060000010101LLU
#define RS_DVR_D9108		0x5253060000010200LLU
#define RS_DVR_D9108B		0x5253060000010201LLU
#define RS_DVR_D9016		0x5253060000010300LLU

#define RS_DVR_D9216H		0x5253060000020300LLU

#define RS_DVR_D9316H		0x5253060000020301LLU
#define RS_DVR_ID9316H		0x5253060001020300LLU

#define RS_DVR_D9604L		0x5253060100010100LLU
#define RS_DVR_D9608L		0x5253060100020200LLU
#define RS_DVR_D9616L		0x5253060100020300LLU

#define RS_DVR_D9608H		0x5253060100020201LLU
#define RS_DVR_D9616H		0x5253060100020301LLU

#define RS_NVR_N1004    	0x5253060200010100LLU
#define RS_NVR_N1016    	0x5253060200050300LLU

#define RS_HOME_H1002H  	0x5253060100010100LLU
#define RS_HOME_H1002M  	0x5253060100010101LLU
#define RS_DVR_D9608B		0x5253060100020202LLU
#define RS_DVR_D9616B		0x5253060100020302LLU

#define RS_IPC_TI       	0x5253060200030000LLU
#define RS_IPC_GM       	0x5253060200040000LLU

#define RS_MDVR_D5704 		0x5253060100010100LLU

#define RS_DECODER_A9001	0x5253060100010100LLU

#define RS_NVR_N1104    	0x5253030200060100LLU
#define RS_NVR_N1108    	0x5253030200060200LLU
#define RS_NVR_N3004    	0x52530305000a0100LLU
#define RS_NVR_N3008    	0x52530305000a0200LLU
#define RS_NVR_N3016    	0x52530305000a0300LLU
#define RS_NVR_N3032    	0x52530305000a0600LLU
#define RS_NVR_N3104    	0x52530305000a0101LLU
#define RS_NVR_N3208    	0x52530305000a0201LLU
#define RS_NVR_N3216    	0x52530305000a0301LLU
#define RS_NVR_N3316    	0x52530305000a0302LLU
#define RS_NVR_N2004    	0x5253030200080100LLU
#define RS_NVR_N2008    	0x5253030200080200LLU
#define RS_NVR_N2104    	0x5253030200080101LLU
#define RS_NVR_N2208    	0x5253030200080201LLU
#define RS_NVR_N3332    	0x52530305000a0601LLU
#define RS_NVR_N3232    	0x52530305000a0602LLU
#define RS_NVR_N3016P		0x52530305000a0303LLU
#define RS_NVR_N3032P		0x52530305000a0603LLU
#define RS_NVR_N2108		0x5253030200080202LLU
#define RS_NVR_N3316P		0x52530305000a0304LLU
#define RS_NVR_N3332P		0x52530305000a0604LLU
#define RS_NVR_N3132		0x52530305000a0605LLU
#define RS_NVR_N4004		0x52530305001b0100LLU
#define RS_NVR_N4008		0x52530305001b0201LLU
#define RS_NVR_N4016		0x52530305001b0300LLU
#define RS_NVR_N4104		0x52530305001b0101LLU
#define RS_NVR_N4208		0x52530305001b0200LLU
#define RS_NVR_N4504		0x52530309001c0100LLU
#define RS_NVR_N4508		0x52530309001c0200LLU
#define RS_NVR_N4604		0x52530309001c0300LLU
#define RS_NVR_N4708		0x52530309001c0400LLU
#define RS_NVR_N5016		0x52530306000e0300LLU
#define RS_NVR_N5032		0x52530306000e0600LLU
#define RS_NVR_N5008		0x52530306000e0201LLU
#define RS_NVR_N5208		0x52530306000e0200LLU
#define RS_NVR_N5104		0x52530306000e0100LLU
#define RS_NVR_N5316		0x52530306000e0301LLU
#define RS_NVR_N5004		0x52530306000e0101LLU
#define RS_NVR_N5316P		0x52530306000e0302LLU
#define RS_NVR_N5332		0x52530306000e0601LLU
#define RS_NVR_N5332P		0x52530306000e0602LLU
#define RS_NVR_N5216		0x52530306000e0303LLU
#define RS_NVR_N5016P		0x52530306000e0304LLU
#define RS_NVR_N5032P		0x52530306000e0603LLU
#define RS_NVR_N5064		0x52530306000e0a00LLU
#define RS_NVR_N5232        0x52530306000e0604LLU
#define RS_NVR_N5432P       0x52530306000e0605LLU
#define RS_NVR_N5464 		0x52530306000e0a01LLU
#define RS_NVR_N6208        0x5253030500160200LLU
#define RS_NVR_N6104        0x5253030500160100LLU
#define RS_NVR_N6008        0x5253030500160201LLU
#define RS_NVR_N6004        0x5253030500160101LLU
#define RS_NVR_N6708        0x5253030500160300LLU
#define RS_NVR_N6816        0x52530305001a0300LLU
#define RS_DVR_D9904		0x5253060500050101LLU
#define RS_DVR_D1104		0x5253060500110200LLU
#define RS_DVR_D1108NR		0x5253060500110700LLU
#define RS_DVR_D9908NR		0x5253060500050206LLU
#define RS_DVR_D1008		0x5253060200110300LLU
#define RS_DVR_D1008NR		0x5253060200120700LLU
#define RS_DVR_D1004		0x5253060200120200LLU
#define RS_DVR_D1104NR		0x5253060500120900LLU
#define RS_DVR_D1116NR		0x5253060500140500LLU
#define RS_DVR_D1032NR		0x5253060200140800LLU
#define RS_DVR_D970420D  	0x5253060300080101LLU  
#define RS_DVR_D9708170 	0x5253060300080200LLU
#define RS_DVR_D1016NR		0x5253060200110500LLU
#define RS_DVR_D1004NR		0x5253060800150900LLU
#define RS_DVR_D9916NRAHD	0x5253060500050303LLU
#define RS_DVR_D9916NR		0x5253060500050304LLU
#define RS_DVR_D9908		0x5253060500050204LLU
#define RS_DVR_D9908AHD		0x5253060500050205LLU
#define RS_DVR_D9904NR		0x5253060500070103LLU
#define RS_DVR_D9804        0x5253060200070100LLU
#define RS_DVR_D9808        0x5253060200050200LLU
#define RS_DVR_D9816        0x5253060200050300LLU
#define RS_DVR_D1108		0x5253060500140300LLU
#define RS_DVR_D1116		0x5253060500140600LLU
#define RS_DVR_D1124		0x5253060500140800LLU
#define RS_DVR_D1132NR		0x5253060500140801LLU
#define RS_DVR_D2108NR		0x5253060900140700LLU
#define RS_DVR_D2104NR		0x5253060900110900LLU
#define RS_DVR_D2116NR		0x5253060900140500LLU
#define RS_DVR_D2108		0x5253060900140300LLU
#define RS_DVR_D2104		0x5253060900140200LLU
#define RS_DVR_D1116P		0x5253060500140800LLU
#define RS_DVR_H1104W		0x5253030502120105LLU
#define RS_DVR_H2106		0x5253030502120900LLU
#define RS_NVR_H2106		0x5253030502120901LLU
#define RS_DVR_D3108NR		0x5253060A001D0700LLU
#define RS_DVR_D3104NR		0x5253060A001E0900LLU
#define RS_DVR_D3116NR		0x5253060A001D0500LLU
#define RS_DVR_D4108NR		0x52530606001E0700LLU
#define RS_DVR_D4116NR		0x52530606001D0500LLU
#define RS_DVR_D4104NR		0x52530606001E0900LLU
#define RS_NVR_N7208		0x5253030A011F0200LLU

#define RS_DVR_D4004NR	    0x52530608001E0900LLU
#define RS_DVR_D4008NR	    0x52530608001E0700LLU
#define RS_DVR_D4016NR	    0x52530608001E0500LLU
#define RS_DVR_D3208NR	    0x5253060A001D0700LLU
#define RS_DVR_H4504NR		0x5253030507220100LLU
#define RS_DVR_H4508NR		0x5253030507220200LLU
#define RS_DVR_D3204NR	    0x5253060A001D0900LLU
#define RS_DVR_D5108NR	    0x5253060A012a0200LLU
#define RS_DVR_D4132NR		0x52530606001D0B00LLU
#define RS_NVR_N5708		0x52530305001c0200LLU
#define RS_NVR_N5816		0x52530305001c0300LLU
#define RS_NVR_N5604        0x52530305001c0400LLU
#define RS_NVR_N5716		0x52530305001c0301LLU
#define RS_NVR_N4108		0x52530305001b0201LLU
#define RS_NVR_N5516        0x52530305001c0302LLU
#define RS_DVR_D4504NR	    0x52530608001E0901LLU
#define RS_DVR_D4508NR	    0x52530608001E0701LLU
#define RS_DVR_H3004        0x5253030A071E0100LLU
#define RS_DVR_D5116NR 		0x5253060A012a0300LLU
#define RS_DVR_D5104NR 		0x5253060A012b0100LLU
#define RS_NVR_S1008 		0x52530305071c0200LLU
#define RS_DVR_D7108NR      0x5253060A00290200LLU
#define RS_DVR_D7104NR      0x5253060A002C0100LLU
#define RS_DVR_D8116NR      0x5253060500290300LLU
#define RS_DVR_D8108NR      0x52530605002C0200LLU
#define RS_DVR_D8104NR      0x52530605002D0100LLU
#define RS_NVR_N7816		0x52530305002E0300LLU
#define RS_NVR_N7708        0x52530305002C0200LLU
#define RS_NVR_N7604        0x52530305002c0100LLU
#define RS_NVR_H7004        0x5253030A082C0100LLU
#define RS_NVR_H8008        0x52530305082C0200LLU
#define RS_NVR_H8108        0x52530305082C0300LLU
#define RS_NVR_N7504        0x52530305002c0101LLU
#define RS_NVR_N7516		0x52530305002E0301LLU
#define RS_DVR_D8004NR 		0x52530608002d0100LLU
#define RS_DVR_D8008NR 		0x52530608002d0200LLU
#define RS_DVR_D8016NR 		0x52530608002c0300LLU
#define RS_NVR_N7508		0x52530305002C0201LLU
#define RS_NVR_N8004		0x52530305002d0100LLU
#define RS_NVR_N8008        0x52530305002d0200LLU
#define RS_NVR_N8104        0x52530305002d0101LLU
#define RS_NVR_N8208        0x52530305002d0201LLU
#define RS_DVR_D8104W		0x52530605092d0100LLU
#define RS_DVR_D2108ST		0x5253060A00140200LLU
#define RS_NVR_H7104        0x5253030A082C0101LLU
#define RS_DVR_D7208NR      0x5253060A002F0200LLU
#define RS_DVR_D7116NR		0x5253060A002F0300LLU
#define RS_NVR_N7332        0x5253030500300600LLU
#define RS_NVR_N8708        0x5253030A00310200LLU
#define RS_NVR_N7316        0x5253030500300300LLU
#define RS_NVR_N7032        0x5253030500300601LLU
#define RS_NVR_N7016        0x5253030500300301LLU
#define RS_DVR_D8208NR      0x5253060701310200LLU
#define RS_DVR_D8308NR      0x5253060701320200LLU
#define RS_NVR_N1032        0x5253030A00320601LLU
#define RS_NVR_N1332        0x5253030A00320600LLU
#define RS_NVR_N1064        0x5253030A00320A01LLU
#define RS_NVR_N10128       0x5253030A00320C00LLU
#define RS_NVR_N10256       0x5253030A00320D00LLU
#define RS_DVR_D8132NR		0x52530607002F0600LLU
#define RS_DVR_D8216NR		0x52530607002F0300LLU
#define RS_DVR_D8716NR      0x52530607002F0301LLU
#define RS_DVR_D8708NR      0x5253060701310201LLU
#define RS_DVR_D7708NR      0x5253060A002F0201LLU
#define RS_NVR_N2332        0x5253030A01340600LLU
#define RS_NVR_N2316        0x5253030A01340300LLU
#define RS_NVR_N2016        0x5253030A01340301LLU
#define RS_NVR_N2032        0x5253030A01340601LLU
#define RS_NVR_N8508        0x5253030A01310201LLU 
#define RS_NVR_N3708        0x5253030A01350200LLU
#define RS_NVR_N3604        0x5253030A01350100LLU
#define RS_NVR_H7108        0x52530305082C0301LLU
#define MaxIpLen	16
#define MaxNameLen	36
#define MaxEncodeNameLen	256
#define MAX_NET_PARAMS_LEN  32
#define MAXIOINFO   16


//////////////////////////////////////////////////////////////////////////
//MsgHead.Version
#define MsgHeadV1	0 
#define MsgHeadV2   2
#define MsgHeadV3   3

//MsgHead.AckFlag
#define AckSuccess					0
#define AckFail						1
#define AckNoMsgType 				2
#define AckAdminIsLogin				3
#define AckLoginUserLogined			10
#define AckLoginNoUserName			11
#define AckLoginPasswordError		12
#define AckLoginIPFilerError		13
#define AckLoginUserDisable		    14
#define AckLoginForceChangePWD      15
#define AckLoginForceCloseBrowser	16
#define AckLoginVersionError		17

#define AckLoginForbidIP 			18
#define AckLoginMacFiler     		19

#define AckDualtalkBusy				20
#define AckAuthorityFail			50
#define AckParamError				51
#define AckUpgrading				60
#define AckUpgradeVersionError		61
#define AckPreviewNoStream          62
#define AckUpgradeVersionSame       63
#define AckUpgradeLanguageError     64 
#define AckOverMaxPrevNumErr		65 
#define AckOverMaxUser              66 
#define AckInUserInterface          67
#define AckNoBandWidth            68
#define AckOverMaxPlaybackNum           69
#define NeedFrameSendOver           70

//MsgHead.MsgType
#define MsgSearchDev			11
#define MsgDevNetCfg            12
#define MsgSearchDevCfg         13

#define MsgLogin				31
#define MsgHeartbeat			32
#define MsgTcpPreview			71
#define MsgGetUdpAddr			81
#define MsgStartUdpPreview		82
#define MsgStopUdpPreview		83
#define MsgReqIFrame		    87


#define MsgPTZControl			101
#define MsgQueryRecord			111
#define MsgNewQueryRecord		112
#define MsgRecordPlay			121
#define MsgRecordPlayFeedback	122
#define MsgReposRecordData		123
#define MsgRecordPlayControl    124
#define MsgDownloadRecordFile	131
#define MsgDualtalk				141
#define MsgTalkPassthrough      142
#define MsgTalkFullWithIpc      143
#define MsgDualtalkChannel		145
#define MsgNewRecPlayBack		146
#define MsgNewRecPlayBackReSend	147


#define MsgQueryParam			211
#define MsgSetParam				216
#define MsgDefaultParam         217     
#define MsgStatusRequest		890		
#define MsgAlarmReport			891
#define MsgAlarmSubscribe		896
#define MsgRemoteUpgrade		5139
#define MsgRemoteUpgsIpc        5140    
#define MsgRemoteUpgradePowerSystem 5141 

#define MsgEmailTest            301
#define MsgDDNSTest             302
#define MsgRemoteReboot         303
#define MsgSyncTimeCtl          304
#define MsgColorCtrl            305
#define MsgRemoteCapture        306
#define MsgGainSnaptReport      307
#define MsgQueryLog             308
#define MsgHddFormat            309
#define MsgSearchRemoteDev		310   
#define MsgSetRemoteDevNet		311   
#define MsgAddAllDevice         312   
#define MsgFtpUpgrade           320   
#define MsgActivateCloud        321   
#define MsgDevicePlayback       322   
#define MsgFtpWriteFileTest     323   
#define MsgQueryLog_IPC         324   
#define MsgIsFormatHdd          325   
#define MsgNoStreamType         326   //no
#define MsgCloudCheck           327   //kguard cloud check
#define MsgSearchLog            328   
#define MsgRebootIPC            329   
#define MsgIPCLoadDefault       330   
#define MsgUpgradeFireware      331   
#define MsgRemoteOneKeyAddIPC   333 //nvr one key add ipc
#define MsgSGManualUpload       334   
#define MsgRsPushParamHandle    335   //rspush handle appinfo
#define MsgZeroChnStatus        336   
#define MsgRemoteCheck          337   
#define MsgIsModifyHdd          360   
#define MsgHttpUpgrade          361
#define MsgValidIPTest          365
#define MsgClientAutoLogout	    366

#define MsgDeleteLog            367
#define MsgRecordsLock          369
#define MsgPassthroughTalkStart  371
#define MsgPassthroughTalkStop  373


#define MsgAddSersorDev        338  
#define MsgDeleteSersorDev        339  
#define MsgSetMobileRemoteControlStatus       340  
#define MsgGetMobileRemoteControlStatus 341


#define MsgSetSensorRuleUpdate        342
#define MsgGetSensorRuleSwitch        343
#define MsgSetSensorDevName        344
#define MsgGetSensorDevName        345
#define MsgRFConnectUpdate        346
#define MsgGetRFConnnectState     347
#define MsgRemoteParamBackup      348

#define MsgDevTelnetOpen          349
#define MsgDevTelnetOff           350

#define MsgDevSerialOpen          351
#define MsgDevSerialOff           352
#define MsgRemoteParamImport      353
#define MsgFtpUpgradeSearchFile   354 //search ftp fle for upgrade 2016.03.24
#define MsgLockFocusInfo		  356



#define MsgQueryKeyConf			400
#define MsgSetKeyConf			401

#define MsgReqVideoActivation   402
#define MsgGetDDNSID            403
#define MsgGetIFrame            404
#define MsgReposIFrameData      405
#define MsgDownLoadJpg          406
#define MsgNoPlaybackAuth       407
#define MsgNoPreviewAuth        408
#define MsgPreviewActivateFaile        409

//
#define PPPOE_SET_MSG           411
#define MsgStopEmailTest        412
#define MsgNewEmailTest         413
#define MsgRemoteNewParamImport      414
#define MsgRemoteParamNewBackup     415
#define MsgSaveToDev 				416
#define MsgSetIOAlarmStatus			417
#define MsgGetIOAlarmStatus			418
#define	MsgNEWEmailTest          419
#define MsgRoutePeat            420
#define MsgRouteAdd             421
#define MSgChannelPair		422
#define MsgForceIFrame		423
#define MsgTurnOffAlarm		424
#define MsgNewStreamset		425
#define MsgDeleteRecord     426
#define MsgEmailTestNew     427
#define MsgJsonTypeMsg      429
#define MsgsendMac      430

#define MsgIMPReq           436

#define MsgGetSDAlarm       438
#define MsgClientType       439

//MsgHead.MsgSubType 
#define MsgNoSubType	0

//MsgPTZControl sub type
#define MsgPTZUp			1
#define MsgPTZDown			2
#define MsgPTZLeft			3
#define MsgPTZRight			4
#define MsgPTZUpLeft		5
#define MsgPTZUpRight		6
#define MsgPTZDownLeft		7
#define MsgPTZDownRight		8
#define MsgPTZZoomIn		11 
#define MsgPTZZoomOut		12 
#define MsgPTZFocusNear		13 
#define MsgPTZFocusFar		14 
#define MsgPTZIRISOpen		15 
#define MsgPTZIRISClose		16 
#define MsgPTZAutoScan		21
#define MsgPTZCruise		51
#define MsgPTZGetPresetNum  52
#define MsgPTZSetPPCruise			53  
#define MsgPTZCallPPCruise			54  
#define MsgPTZStartPattermCruise		55  
#define MsgPTZEndPattermCruise		56          
#define MsgPTZCallPattermCruise		57          


#define MsgPTZGuard         90
#define MsgPTZSetPreset		91
#define MsgPTZClearPreset	92
#define MsgPTZCallPreset	93
#define MsgPTZSensorPresetInfoGet 94
#define MsgPTZSensorPresetInfoSet 95
#define MsgPTZLockFocus 96
#define MsgPTZLineScanA 98  
#define MsgPTZLineScanB 99   
#define MsgPTZDefault   100
#define MsgPTZ_ZOOM_POSITION   101
#define MsgPTZ_FOCUS_POSITION   102
#define MsgPTZ_ZOOM_MOVE   103
#define MsgPTZ_FOCUS_MOVE   104
#define MsgPTZ_AUTO_FOCUS   105
#define MsgPTZ_AREA_FOCUS   106
#define MsgPTZ_REFRESH_INFOR   107
#define MsgPTZ_CALIBRATION_SETTING   108


 
#define MsgPTZ_TOUR_START      109 
#define MsgPTZ_TOUR_STOP       110 
#define MsgPTZ_PATTERN_START   111 
#define MsgPTZ_PATTERN_STOP    112 
#define MsgPTZ_PATTERN_RECORD_START   113 
#define MsgPTZ_PATTERN_RECORD_STOP    114 

#define MsgPTZ_OSD           115 // OSD
#define MsgPTZ_3D_POSITION   116 
#define MsgPTZ_LIGHT         117 
#define MsgPTZ_RAIN          118 
#define MsgPTZ_CALCPADNUM_SETTING 119
#define MsgPTZ_NEWSCENECALIB 120
#define MsgPTZ_PRIVACYMODE 121


//MsgQueryRecord sub type
#define MsgRecordDetail		 101
#define MsgRecordDayOutline	 102
#define MsgRecordDayHalfHour 103
#define MsgQueryJpgDetail	 104  
#define MsgDelJpg            105
#define MsgRecordDetailCount 106

//MsgRecordPlayFeedback sub type
#define MsgRecordDataInsufficient		121
#define MsgRecordDataEnough				122

//MsgAlarmReport sub type
#define  MsgChargePower                 184
#define  MsgPowerChange                 185
#define MsgJDVCAAlarm 					186
#define MsgPirAlarm  					187
#define MsgSnaptMotion                  188
#define MsgVLossAlarm                   189
#define MsgDevStatReport                190
#define MsgMotionAlarm			        191
#define MsgIOAlarm				        192
#define MsgAIAlarm				        193
#define MsgIntelligentAlarm		        194
#define MsgAvdAlarm				        195

#define MsgAlarmDesired			        196
#define MsgAlarmRefused			        198
#define MsgAIData                       199
#define MsgRecordAlarm          		201
#define MsgHddAlarm             		202
#define MsgUpgradeAlarm                 203   
#define MsgOscAlarm		                204
#define MsgIntelPeaAlarm                205
#define MsgOscRuleAlarm                 206
#define MsgVideoHideAlarm               207
#define MsgBitrateInfo                  208
#define MsgAllChnsAlarm                 209 

//MsgAlarmSubscribe sub type
#define MsgTelModuleAlarm               210
#define MsgRemoteCHStatusReport         211
#define MsgRecordStatusReport			212
#define MsgHddStatusReport				213
#define MsgGpsInfoReport                214
#define MsgIntelIpcPeaAlarm             215 
#define MsgIpcOSCAlarm                  216
#define MsgIntelIpcPeaAreaAlarm         218 
#define MsgSensorStatusReport           247  

#define MsgAlarmIntHD                   248  
#define MsgAlarmIntFD                   249  
#define MsgAlarmIntPCC                  250  
#define MsgAlarmIntManage		        251  
#define MsgAlarmFishEyeIpcStat          252  
#define MsgAlarmPTZIpcStat				253
#define MsgAlarmMotionSmart			    254
#define MsgChNameChange                   255
#define MsgDevNameChange                256
#define MsgDevParamChangeReport         257
#define MsgDevPreviewChangeReport         258
#define MsgDevChModeReport               259
#define MsgAlarmImplReport               269
#define MsgSoundAlarmReport              272
#define MsgAudioReport                  274 
#define MsgClientAutoLogoutTimeChangeReport 		275
#define MsgGetPic                       277
#define MsgODALARMReport                      278
#define MsgSamPCAlarmReport             279  
#define MsgRxModeReport             280  
#define MsgNewDataLinkOpt               282
#define MsgNewDataLinkJson              283
#define MsgAlarmHumanVehicle              284
#define MsgPWDChange                    285
#define MsgCustomReportInfo                    286
#define MsgAlarmJsonInfo                    287
#define MsgNetbreakRecord                    288
#define MsgNetbreakRecordData                    289

/******************************
 
*******************************/ 
#define MsgParamOsd				        501
#define MsgParamSystemBase		        502
#define MsgParamHdd				        503
#define MsgParamSerial			        504
#define MsgParamUser 			        505
#define MsgParamDst 			        506
#define MsgParamMainStream 	            507
#define MsgParamColor 			        508
#define MsgParamVideoCover 		        509
#define MsgParamPtz 			        510
#define MsgParamNetworkBase 	        511
#define MsgParamDDNS 			        512
#define MsgParamPPPOE 			        513
#define MsgParamEmail 			        514
#define MsgParamNtp 			        515
#define MsgParamMotion 			        516
#define MsgParamAbnormal 		        517
#define MsgParamIOAlarm 		        518
#define MsgParamRecord 			        519
#define MsgParamSchedule 		        520
#define MsgParamDefault 		        521
#define MsgParamIntelligent             522
#define MsgParamIntavd                  523 

#define MsgParamGeneral                 524
#define MsgParamMaintain                525
#define MsgParamSubStream               526
#define MsgParamMobile                  527
#define MsgParamEmailSchedule           528
#define MsgParamPlatform                529
#define MsgParamIpc                     530
#define MsgParamIpcIOAlarm              531
#define MsgParamIpcWifi                 532
#define MsgParam3G                      533
#define MsgParamRouterLan               534
#define MsgParamRouterWan               535
#define MsgParamTuobao                  537
#define MsgParamVehicleMng              538
#define MsgParamOutput			        539
#define MsgParamTelAlarmArea            540
#define MsgParamTelAlarmWireSensor      541
#define MsgParamTelAlarmWirelessSensor  542
#define MsgParamPhoneNumberSetting      543
#define MsgParamCameraSet               544
#define MsgParamMobileStream            545
#define MsgParamHuaweiPlatform          546
#define MsgParamIPFilter                547
#define MsgParamRtsp                    548
#define MsgParamFtp                     549
#define MsgParamElecLock             	550
#define MsgParamCloudStorage            551
#define MsgParamCloudEmail              552

//#define MsgParamP2pMobile               553
#define MsgParamP2pQrCodeID             553
#define MsgParamDevAllStatusSet         554   
#define MsgParamLorexP2pParam           555   
#define MsgParamFtpAutoUpgrade          556   // 
#define MsgParamManualRecord            557   

#define MsgParamSystemIDCtrl             558  
#define MsgParamIPCFrameInfo             559  
#define MsgParamNewCloudStorage          560
#define MsgParamUpLoadPhoto              561
#define MsgParamUpLoadVideo              562
#define MsgParamCloudStorageInfo         563
#define MsgParamCloudStorageEmail        564
#define MsgParamCloudStorageFTP          565
#define MsgParamPerimeterLine            566
#define MsgParamVideoDiagnostics         567
#define MsgParamGoodsLostLegacy          568
#define MsgParamKGWireless               569 


/*******************************************************************
 
 
********************************************************************/

#define MsgParamPerimeter                703 
#define MsgParamAreaStream               704 
#define MsgParamIntHD				 	 705 
#define MsgParamIntFD				     706 
#define MsgParamIntPCC				     707 
#define MsgParamIntManage                708 

 
#define MsgParamElectricityGrid			 709 //2016.05.25
#define MsgSearchSmartCount              710 
#define MsgParamFishEye                  711  //ipc fisheye
#define MsgParamIPCCamearMode            712

 
#define MsgParamSwitch					 713
#define MsgParamIPCCameaFocusInfo		 714

#define MsgParamPreviewCtrl    		 715
#define MsgParamAlarmOutScheduleset  716

 

/*Swann*/
#define MsgParamSwannWifi  717 
#define MsgParamSwannIpcRepeat  718 
#define MsgParamSwannRouterRepeat  719 

 
#define MsgParamWizard  720
#define MsgParamTiming  721

 
#define MsgParamGB28181 722

 
#define MsgParamPir		723

 
#define MsgParamJDVCAMeterRecongition	724 
#define MsgParamJDVCAIntrusionDetection	725 
#define MsgParamJDVCARedMantleDetection	726 


 
#define MsgParamCarInfo 727

#define MsgParamVVPush  728

#define Msg98cUpgrade  729
#define MsgRemoteUpgrade2 730
 
#define MsgSerialTransport          355
 /***********************************
 * new nvr param  adapter message
 **********************************/
#define MsgParamModifyMainStream         570
#define MsgParamModifySubStream          571
#define MsgParamModifyMobileStream       572
#define MsgParamModifyLiving             573
#define MsgParamModifyOutput             574
#define MsgParamModifyKBSet              575
#define MsgParamModifyFtpUpgrade         576 
#define MsgParamModifyState              577
#define MsgParamModifyEmailSchedule      578
#define MsgParamLogDeletes				 579
#define MsgParamLogTerm					 580
#define MsgParamVoice					 581
#define MsgParamIDSet                    582
#define MsgParamStreamSet                583 //honeywell only. (20140516)
#define MsgParamSoleUploadVideo          584 
#define MsgParamIntelliRec               585 
#define MsgParamIPCImageSet              587 
#define MsgParamRenewFactory             588 //shenzhen renew factory
#define MsgParamCustomProtocol           589 
#define MsgParamSGPlatform               590 
#define MsgParamIPCROI                   591 
#define MsgParamOD                       592 
#define MsgParamIPCWireless              593 
#define MsgParamKguardP2p                594 //Kguard ShangYun P2P (DVR)
#define MsgParamSensorAlarm              595 //Kguard Sensor Alarm (DVR)
#define MsgParamPushInfo                 596 //push info 
#define MsgParamAnalogCam                597 
#define MsgParamCaptureSet               598 
#define MsgParamCapSchedule              599 
#define MsgParamIPV6Info                 600 //ipv6 info 
#define MsgParamZeroChn                  601 
#define MsgParamSensorAlarmSingle        602 //Kguard single Sensor Alarm (DVR)
#define MsgParamSensorCtrl			     603 


#define MsgParamKeyParamSet              700 
#define MsgParamChnInfo                  701 
#define MsgParamRecInfo                  702 

#define MsgSysParamEx                  803 
#define MsgParamUrmetHttp   		   804
#define MsgParamNewCloudestorage       805
#define MsgParamIPCIOAlarm 		       806
#define MsgParamOutPut 		       807
#define MsgNewIOAlarm              808
#define MsgParamNetFilter		   809
#define MsgParamALTEReport		   810
#define MsgParamThumbnail		811
#define MsgParamSnapPicForP2P	812
#define MsgParamNewEmail 		813
#define MsgParamAlarmLinkagePtz 		814
#define MsgParamModifyAlarmStream	815
#define MsgParamModifyAlarmState		816
#define MsgParamXINQIAOFaceDetection		817
#define MsgParamIOAlarmManage		818
#define MsgParamIeee8021xParam		819
#define MsgParamChannel				820
#define MsgParamDevice				821
#define MsgParamHttps				822
#define MsgParamCertificates			823
#define MsgParamiot_cert				824
#define MsgParamSnmp			825
#define MsgHGIntParam           826
#define MsgHttpsFileParam			827
#define MsgdropboxParam         828
#define MsgFloodLightParam      838
#define MsgIPCNetInfoParam      848
#define MsgIPCImpParam         858
#define MsgSoundAlarmParam     861
#define MsgNewIpFilterParam    863
#define MsgFtpScheduleParam    866
#define MsgPtzScheduleParam    868
#define MsgParamFaceIdentify        867
#define MsgParamAmazonAccountInfo		869
#define MsgParamAmazonPushConfig		870
#define MsgParamFocusPointSet           871
#define MsgParamVpnSet           872

#define MsgDefaultFaceFrontalView 873
#define MsgDefaultFaceMultiView   874
#define MsgParamPos   875


/**********************************************************
 
 
**********************************************************/

//
#define MsgParamOccSet_IPC               1000 
#define MsgParamModifySnmpSet			 1001 
#define MsgParamModifyGb28181			 1002 
#define MsgParamModifyIeeeSet			 1003 
#define MsgParamModifyCameraSet_IPC      1004  
#define MsgParamModifyNetBeakSet         1010  
#define MsgParamSoundRecord              1012
#define MsgParamLightSchedule            1013   
#define MsgParamSnapshot                 1014   
#define MsgParamFishEyeCircle            1015


#define MsgRemoteUpgradeData	761
#define MsgRemoteUpgradeEnd		762
#define MsgRemoteUpgradePartEnd 763
#define MsgRemoteUpgradeWriteFlashInProgress 764
#define MsgRemoteUpgradeWriteFlashEnd 765


#define MsgRSPlatform           800

//sync time sub type
#define MsgSyncSetTime          331
#define MsgSyncGetTime          332

//MsgStatusAlarmRequest	Sub Type 

#define MsgDevAllStatusReq			610
#define MsgRemoteCHStatusReq		611  

//Msg PEA , GoodsLost Sub Type
#define MsgPeaAlarmReq              612
#define MsgGoodsLostAlarmReq        613

#define MsgDevStatusOnlyReq         614
#define MsgGetRemoteParam           615 
#define MsgLastRecordReq            616 


#define EMsgLogin				617
#define EMsgSearchDev			618

#define CdoublesMsgLogin				619
#define CdoublesMsgSearchDev			620
#define CryptoMsgLogin					621

#define RaydinMsgLogin				622
#define RaydinMsgSearchDev			623

#define OPTIMUSMsgLogin				624
#define OPTIMUSMsgSearchDev		625
#define FtpUpgradeTest          626

#define HDPROLogin              627
#define HDPROSearchDev          628

#define WTWLogin              629
#define WTWSearchDev          630
#define MsgSearchAllDev          631
#define MsgSearchUSA_VISION         632
#define MsgUSA_VISION_LOGIN         633

#define MsgSearchGEO_VISION         634
#define MsgGEO_VISION_LOGIN         635

#define MsgGEO_USA_Search           636
#define MsgGEO_USA_Login            637

#define MsgSearchEverfocus          640
#define MsgEverfocus_Login          641
typedef struct
{
	BYTE Version : 2; 	
	BYTE ExtSize : 6; 	
	BYTE Reserved;
	WORD AckFlag; 		
	WORD MsgType; 		
	WORD MsgSubType; 	
	UINT MsgSize;  		
	UINT Seq;  		    
}MsgHead;			 	

typedef struct 
{
	int res; //0 failed  1 success 
	int reserve;
}RSSerialRes_t;


typedef struct 
{
	int datatype; 
	int datasize; 
	char buf[1];
}RSSerialReqData_t;


//////////////////////////////////////////////////////////////////////////
 #define SearchDevPort	9333

//SearchDevRsp.NetworkMode
#define NetworkModeDHCP		0
#define NetworkModePPPOE	1
#define NetworkModeManual	2

typedef struct
{
	char IP[MaxIpLen]; //IP
	char HostName[MaxNameLen]; 
	char NetMask[MaxIpLen]; 
	char GateWay[MaxIpLen]; 
	char DNS1[MaxIpLen]; 
	char DNS2[MaxIpLen]; 

	UINT Port; 
	UINT IEPort; 

	UINT NetworkMode; 

	char DevType[MaxNameLen - 8]; 
	unsigned long long DevTypeULL;
	char DevVer[MaxNameLen]; 
	UINT DeviceID;  
   	char DeviceName[MaxNameLen]; 
	char MacAddr[MaxNameLen]; 

	UINT ChannelNum; 
	
	unsigned char Version;
	char cNetInterface;// 0 eth0 1 eth1
	char P2pID[38];
	
	char manufacture[32];
	unsigned short rtspport;
	char DisplayChannelNum; 
	DateTime SysTime;       

	char  isFirstLogin;     //1: need update user & pwd
	unsigned char  iInPinCount;      //input pin count
	unsigned char  iOutPinCount;     //output pin count 
	char  iTwoAudio;        //1:support 2way audio   
	char  http_api_version[16];
	UINT https_Port; 
	char support_http_api_config_net;
    unsigned int SystemChannelNum; 
    char reserved[93-33-4];
}SearchDevRsp;


//////////////////////////////////////////////////////////////////////////
 //VideoFormat
#define RS_PAL  0
#define RS_NTSC 1

typedef struct
{
	char UserName[MaxNameLen];
	char Password[MaxNameLen];
	UINT UserKey; 
	UINT AlarmReportDesired : 1;
	UINT ZipLogin: 1;//zip login falg
	UINT client_type:1;
	UINT Reserved : 21;
	UINT Language : 8;  
}LoginReq;

typedef struct
{
	char UserName[256];
	char Password[256];
	UINT UserKey; 
	UINT AlarmReportDesired : 1;
	UINT ZipLogin: 1;//zip login falg
	UINT Reserved : 22;
	UINT Language : 8;  
}LoginCryptoReq;



typedef struct
{
	UINT UserSetRight; 

	UINT PreviewChannel;     
	UINT PlayBackChannel;       
	UINT BackupChannel;        
	UINT PtzControlChannel;     
	BYTE UserPreview;        

	BYTE UserPlayBack;        
	BYTE UserBackup;          
	BYTE UserPtzControl;       
	
	BYTE MainStream:1;       
	BYTE SbuStream:1;		
	BYTE MobileStream:1;	
	BYTE UserAlarmSensorControl:1;       //alarm sensor control
	U8  u8UserRtsp : 1;
	BYTE Reser:3;
    BYTE OnivfRight;		
	BYTE Reserved[14];
}UserRightWrap;
C_ASSERT(sizeof(UserRightWrap) == 40);

typedef enum
{
	PLATF_SWITCH_RS_PLATFORM = 0,
	PLATF_SWITCH_HUAWEI_PLATFORM,
}PlatformSwitch_E;

typedef enum
{
  BIT0_E = 0,//Bit0 indicates whether or not  display image control page, 0 means showed that 1 is hidden
  BIT1_E,    //Bit1 indicates whether or not display IRIS function , 1 display , 0 not display 
  BIT2_E,    //Bit2 indicates samsung dedicated h. 265 ipc image page parameter, 0 indicates not samsung customer, 1 indicates samsung customer
  BIT3_E,    //Indicates whether or not the display intelligence analysis page.0 means hide, 1 display
  BIT4_E,    //area encode page for ipc
  BIT5_E,    //Whether show intelligent management function
  BIT6_E,	 //Whether show Analog channelpage(DVR PRODUCT)
  BIT7_E,	 //Wheher PTZ  Page show COAX1 COAX2, or just show COAX
  BIT8_E,    //display or hide the import-export page
  BIT9_E,    //display or hide power grid page;
  BIT10_E,   //snap picture 
  BIT11_E,   //substream playback
  BIT12_E,   //fisheye ipc
  BIT13_E,   //hydvr whether display sharpness pic
  BIT14_E,   //whether or not use dynamic occlusion  
  BIT15_E,   //display or hide sensercontrol page
  BIT16_E,   // 1:show new rtsp page, 0:show old rtsp page
  BIT17_E,   // 1:show new NTP page, 0:show old ntp page
  BIT18_E,   //1:IE recoed flag enable, 0: IE recoed flag disable  
  BIT19_E,	 //Whether use AMR function , 1 use ,0 not used  
  BIT20_E,   //0:old , 1:all alarm status and device capbiliti use DevAllStatusRpt struct(2016,11.17 add)
  BIT21_E,	 
  BIT22_E,   //1: show format hdd , 0:not show
  BIT23_E,   //1: add NTP  user defined, 0 not add
  
  BIT24_E,   //display or hide p2p swith ,0:hide, 1:display
  BIT25_E,   //1:support I/O Alarm,0 not support
  BIT26_E,   //[IPC] 1:support Audio In/Out，0 not, [DVR/NVR] 1: hide volume ctrl, 0: show volume ctrl
  BIT27_E,   
  BIT28_E,   //DEFENDER mars,control Motion erae
  BIT29_E,   //download speed 0,not support, 1:support
  BIT30_E,   //0:v100, 1:v300
  BIT31_E,   //1:double eye ipc
}PageControl_E;

typedef enum
{

  PBIT0_E = 0,//1:use NewIOAlarmParamAdapter, 0 : use old
  PBIT1_E,
  PBIT2_E,
  PBIT3_E,    //1: no support Transparency    0: support Transparency
  PBIT4_E,    //1:support thumbnail , 0: no support ;
  
  PBIT5_E,	  //1:support PIR and MOTION , 0: no support
  PBIT6_E,    // 1: no support Mobile stream  0: support Mobile stream
  PBIT7_E,    // 1: no support corridor mode and Angle Rotation    0: support corridor mode and Angle Rotation
  PBIT8_E,    // 1: support GB28181    0: no support
  PBIT9_E,   //1:use new email struct
  PBIT10_E,  //1:Hide Switch Mode 0:show Switch Mode
  PBIT11_E,	//1：support alarmLink page  0:no support alarmLink page;
  PBIT12_E,	  //1:support PIR , 0: no support  
  PBIT13_E,  //1:Supports poe independent settings, 0: no support
  PBIT14_E, //1：support 3070 old sonix wireless, not live page; 0:not support 
  PBIT15_E,  //1:support 4K , 0: no support
  PBIT16_E,  
  PBIT17_E,  //1:support USB DONGLE, 0: not support
  PBIT18_E,	 //Intel Page Is Need Hide Half AnalogCh
  PBIT19_E,   //1:support Alarm Stream , 0: no support

  PBIT20_E,  //playback search whether support IO and motion cross part
  PBIT21_E,	//1:support  DF interface for URmet display engineering  0:no support
  PBIT22_E, //Is Support Web Change Resolution.  0:no suppot,1:support( show change resolution row)
  PBIT23_E, //default page is show pairing,1:show,0:hide
  PBIT24_E, // cms new ftp upgrade test 
  PBIT25_E,  //[IPC] DF Mode No AF version number is shown 0:Display 1: NO Display; [NVR] Hide IP camera set 1 hide, 0 show
  PBIT26_E,   //1:SUPPORT I/O Trigger 0:NOT SUPPORT
  PBIT27_E, //0 no support FloodLigh  1 support FloodLigh
  PBIT28_E, //0 no support the speaker  1 support the speaker
  PBIT29_E, //0 support ROI   1 no support ROI
  PBIT30_E, //1：Support  snmp interface  0: no Support
  PBIT31_E,	//1:SUPPORT IRCutMode Video  Auto 0:NOT SUPPORT
}PageControl2_E;


typedef enum
{
	CTBIT0_E = 0,//lorex
	CTBIT1_E = 1,//1:support H264+, 265+, 0 :
	CTBIT2_E,  
	CTBIT3_E,  
	CTBIT4_E,  
	CTBIT5_E,  
	CTBIT6_E,  
	CTBIT7_E,  
	CTBIT8_E,  
	CTBIT9_E,  
	CTBIT10_E, 
	CTBIT11_E, 
	CTBIT12_E, 
	CTBIT13_E, 
	CTBIT14_E, 
	CTBIT15_E, 
	CTBIT16_E, 
	CTBIT17_E, 
	CTBIT18_E, 
	CTBIT19_E, 
	CTBIT20_E, 
	CTBIT21_E, 
	CTBIT22_E, 
	CTBIT23_E, 
	CTBIT24_E, 
    CTBIT25_E, 
	CTBIT26_E, 
	CTBIT27_E, 
	CTBIT28_E, 
	CTBIT29_E, 
	CTBIT30_E, 
	CTBIT31_E, 
}ControlBit_E;

typedef enum
{
	COBIT0_E = 0,
	COBIT1_E = 1,
	COBIT2_E ,   
	COBIT3_E ,   
	COBIT4_E,    
	COBIT5_E ,	
	COBIT6_E ,	
	COBIT7_E,   
	COBIT8_E,   
	COBIT9_E,	
	COBIT10_E,  
	
	C0BIT11_E,	 
    COBIT12_E,   
    
	COBIT13_E ,  
	 COBIT14_E,   
	 COBIT15_E,  
	 COBIT16_E,   
	COBIT17_E,   
	
	COBIT18_E,	 
	COBIT19_E,   
	COBIT20_E,   //User Page SEQ Control,  0:hide, 1:show
	
	COBIT21_E,   //   0:413, 1:427(MsgEmailTestNew)
	COBIT22_E,   
    COBIT23_E,   
	
       COBIT24_E,   
    
    COBIT25_E,   
		 COBIT26_E,  
		 
		COBIT27_E,	 
		COBIT28_E,	 
		COBIT29_E,	 
		COBIT30_E,	  
		
	COBIT31_E,   
}ControlBit2_E;

typedef struct
{
	BYTE isFishEye;
	BYTE isSupportHard_dec;
	BYTE curShowMode;
	BYTE curStreamNum;
	BYTE fishEyeflag;// 0 not support fish eye ipc, 1 suport fish eye ipc
	BYTE unused[3];
} FishEyeIpc_Cap_t;

typedef struct
{
	UINT mixZoomPosition;
	UINT maxZoomPosition;
	UINT mixFocusPosition;
	UINT maxFocusPosition;
	BYTE PTZVersion;
	BYTE unused[7];
} AutoFocus_Default_t;

typedef struct 
{
	UINT StructSize; 
	UINT ChannelMask;
    UINT curZoomValue;
    UINT zoomStep;
    UINT curFocusValue;
    UINT focusStep;
    BYTE autoFocusState;
    BYTE unused[31];
}AUTOFOCUS_CONTROL_S;

typedef enum
{
	SHOW_HDD,
	SHOW_MOTION,
	SHOW_IO,
	SHOW_PIR,
	SHOW_SMART,
	SHOW_VIDEOLOSS,
    SHOW_FACEALARM,
    SHOW_HumanVechicle
}PushInfoType_E;

typedef struct
{
	unsigned long long DevType; 
	char DevVer[MaxNameLen]; 
	char DeviceName[MaxNameLen]; 
	char MacAddr[MaxNameLen]; 
	UINT DeviceID;  
 
 	UserRightWrap UserRight; 

	UINT UserKey; 
 	WORD TotalFPS_D1; 
 	BYTE ChannelNum; 
 	BYTE VideoFormat; 

 	BYTE AlarmInNum;  
 	BYTE AlarmOutNum; 
	BYTE AIAnalyzeCap; 
	BYTE AIAnalyzeChannels; 

	BYTE SerialNum;	
	BYTE ISAdmin;   
	BYTE AudioNum;         
	BYTE ResolutioFrameFix;

	BYTE PreviewOff;       
	BYTE VideoCoverNum;    
	BYTE SupportSpot;      
	BYTE SubStreamMin;     

	BYTE SubStreamMax;     
	BYTE PlatformSupport; 
	
    WORD ChnInfoSize;		
							

	BYTE SubStreamRestrict; 
	BYTE DualtalkShowTag;  
	BYTE RouterShowTag;    
	BYTE LanShowTag;		

	UINT PlatFormShowTag;   
	char ProductName[24];
	UINT PlatFormSwitch;   
	
	BYTE VideoActivateSwitch; 
	BYTE MotionMode;          
    BYTE ResolutionMode;      
                              
	BYTE HidePhonePage;        
	
	BYTE UpgradeType;         
	BYTE ElecLockFlag;         
 	WORD TotalFPS_960;			

	// one byte
	BYTE WifiStatus:1;           
	BYTE RtspPageEnable:1;           
	BYTE FtpPageFlag:1;          
	BYTE c32PasswordFlag:1;     
	BYTE UrmetDevStatusFlag:1;   
	BYTE FileSystemFlag:1;       
	BYTE KguardP2pUidFlag:1;      
	BYTE EmailFlagSwitch:1;     
	
	BYTE EmailScheduleFlag:1;     
	BYTE PtzHiddenFlag:1;	     
                                 
	BYTE c3GFlagSwitch:1;         
	BYTE c3GFlag:1;               
	BYTE RecordTypeFlag:1;	 
	BYTE SystemIDCtrl:1;     // systemID 	
	BYTE FtpPcSendFlag:1;     
	BYTE CloudStorageFlag:1;  
	
	BYTE AutoMaintenance:1;   
	BYTE CloudSGSerSwitch:4;  
	BYTE ShieldColorSetFlag:1; 
	BYTE IntelligentAnalysis:1;  
	BYTE RemoteUpgradeMode:1;   // 0: old Mode, 1: new Mode

	BYTE CloudeSGType:4;      // 0 dropbox and google 1: only dropbox 2: only google
	BYTE CloudeStorageMode:1; // 0:old param struct , 1: new param struct
	BYTE VBRFlag:1;
	BYTE RemoteFtpUpgradeSupport:1;  // 0:not support , 1: support to upgrade
	BYTE MainStreamMutex:1; 

	BYTE NewAapterQTParamFlag:1;  
	BYTE PtzSupported:1;		  // only for nvr set IPC ptz param 
	BYTE PasswordSwitch:2;        
	BYTE NvrFlag:2;               //n1104:0,others:1
    BYTE MaintainUserEnabled:1;   //just in compatible with former version
    BYTE MdStreamFlag:1;         

	BYTE MaxPOENum;
    BYTE UiType;             //ui 1.0, 2.0, 3.0, 3.1
    BYTE ChipNum;            
    UINT ProtocolType;       

    BYTE QueryRHMIFlag:1;    
    BYTE compatUpgrade:1;    
    BYTE supportMutiEmail:3; 
    BYTE showVersionFlag:1;  
    BYTE honeyNewChName:1;   
    BYTE pppoeFlag:1;        
    BYTE maxChFps;           
    WORD maxTotalFPS;        
    BYTE hybirdDVRFlag:4;    
    BYTE FrameAutoFlag:1;    
    BYTE customProtolFlag:1; 
    BYTE sgPlatformFlag:1;   
    BYTE PushEnabled:1;      
    BYTE AnalogChNum;        
    BYTE BitrateMode;        
    BYTE ShowSensorAlarm:1;  
    BYTE ZeroChFlag:1;       
    BYTE GetAlarmChns:1;     
    BYTE CoaxialFlag:1;      
    BYTE eSATAEnabled:4;     

    char p2pId[32];         
    WORD totalFrameRes;     
    BYTE DevPlayBackCap;    
    BYTE PushType;          
    BYTE DLMode;
    BYTE ZipFlag;           //0:nozip , 1:zip
    BYTE RemoteSearchLogFlag;           
	BYTE KguardDomeFlag:1; 
	BYTE HKDemoFlag:1; 
	BYTE AIFlag:1;     //new AI :1 , old AI :0
	BYTE RSDomeFlag:1;
	
	BYTE NewEmailTest:1;
	BYTE c32UserNameFlag:1;
	BYTE MsgdropboxParamflag : 1;//only for swann,0:MsgdropboxParam use 827,1: MsgdropboxParam use 828
	BYTE reserv : 1;
	UINT PreviewChannel_EX[8];     
	UINT PlayBackChannel_EX[8];       
	UINT BackupChannel_EX[8];        
	UINT PtzControlChannel_Ex[8];     
	U32  PageControl; // 0)display image 1)IRIS 2)samsung customer 3)intelligent analysis 4)area encode 5) intelligent manage
	FishEyeIpc_Cap_t FishEyeIpcCap;
	WORD CustomerVal;//CustomVal_E
    BYTE PreviewNum; 
    BYTE s8DefualtStream;
    U32 PageControl2;//PageControl2_E
    AutoFocus_Default_t  AutoFocusDefault;
	BYTE WizardFlag:1;
	BYTE reserv3:7;
	BYTE PirAreaMode;
	BYTE TalkMode;//0: old device , 1: audio talkback with ipc use half-duplex mode . 2 :full duplex mode, 3 : all mode 
	BYTE HddOverWriteMode; 
	U32  ControlBit;//ControlBit_E

	BYTE s8SIAIntVersion[16];
	BYTE s8SIAModelsVersion[16];
	U32  ControlBit2;//ControlBit2_E
	U32  SNSUsrInfoID;
	UINT ClientAutoLogoutTime;
	BYTE MaxCloudVideoUploadNum;   
	BYTE UserId;//0:admin,1:user1,2:user2....
	WORD DevTypeFlag;
	UINT PreviewCovert[8];
	UINT PushInfoType; 
	UINT ControlBitArray[8];//ControlBitArray_E
	UINT SupportEncAbility;	
	BYTE s8DeviceType[MaxNameLen];
	BYTE bSerialNum[32];
	
	U32 u32modelVersion[16]; /*0:face recognition, 1:face detection, 2:pedetrain&viechle detection*/	
	
	 BYTE MaxCloudPictureUploadNum;   
	 BYTE MaxFtpVideoUploadNum;   
    BYTE MaxFtpPictureUploadNum;   
	BYTE reserv6;
	U32 u32SysChannelNum;  
	U32 SupportedModifIpcNetmode;  
	
	U32 SupportedModifIpcNetmodeEx;
	BYTE DeviceName2[128];
	U32 mobileRemoteSettingProtocol;
	U32 SupportRecordTypes;
	U32 https_port;
	S8 http_api_version[16];
	BYTE support_http_api_config_net;
	BYTE reserv5[8*100-224-76-161];
}LoginRsp;

C_ASSERT(sizeof(LoginRsp) == 1232);

typedef enum
{
  CoBitAry_0 = 0, 
  CoBitAry_1 = 1, 
  CoBitAry_2,
  
  CoBitAry_3,	
  
  CoBitAry_4,  
  
  CoBitAry_5, 
  
  CoBitAry_6, 
  CoBitAry_7,
  
  CoBitAry_8, 
  
  CoBitAry_9,
  CoBitAry_10, 
  CoBitAry_11, 
  CoBitAry_12, 
  CoBitAry_13, 
  CoBitAry_14, 
  
  CoBitAry_15, 
	  CoBitAry_16, 
	  CoBitAry_17, 

  	CoBitAry_18, 
	CoBitAry_19, 
	CoBitAry_20, 
	CoBitAry_21, 
	CoBitAry_22, 
	  CoBitAry_23, 
	  CoBitAry_24, 
	CoBitAry_25, 
	  CoBitAry_26,	  
	
  CoBitAry_27, 
  CoBitAry_28,  
  CoBitAry_29, //1:support watermask
  
  CoBitAry_30, 
  CoBitAry_31, 
    CoBitAry_32 , 
    CoBitAry_33 , 
	CoBitAry_34, 
	CoBitAry_35, 
	CoBitAry_36,	  
	  CoBitAry_37,	  
	  CoBitAry_38,	  
	  CoBitAry_39,	  
	  CoBitAry_40,	  
	  
	  CoBitAry_41,	  
	  
	 CoBitAry_42,	  
	 
    CoBitAry_43,
    CoBitAry_44,    
    CoBitAry_45,    
    CoBitAry_46,    
    CoBitAry_47,    
    CoBitAry_48,    
    CoBitAry_49,
    CoBitAry_50, 
        CoBitAry_51, 
    CoBitAry_52, 
    CoBitAry_53,    
    CoBitAry_54,    
    CoBitAry_55, 
	CoBitAry_56,    //google smarthome
    CoBitAry_57,    //aws smarthome    
  CoBitAry_58,    
	  CoBitAry_59,	  
  CoBitAry_60, 
  
  CoBitAry_61,	  
  CoBitAry_62,	  
  	CoBitAry_63, 
  	
  CoBitAry_64, 
      CoBitAry_65, 
	CoBitAry_66, 
CoBitAry_67, 
	  CoBitAry_68, 
	  CoBitAry_69,
	  CoBitAry_70, 
	  CoBitAry_71, 
	  
    CoBitAry_72, 
	  CoBitAry_73 , 
	  CoBitAry_74 , 
	  CoBitAry_75,
	  CoBitAry_76,
	 CoBitAry_77, 
     CoBitAry_78, 
     CoBitAry_79, 
	  CoBitAry_80, 
     
    CoBitAry_81, 
    CoBitAry_82 , 
	CoBitAry_83, 
    CoBitAry_84, 
    CoBitAry_85,  
    CoBitAry_86, 
    CoBitAry_87,
	CoBitAry_88, 
    CoBitAry_89,
    CoBitAry_90, 
	 CoBitAry_91, 
    
     CoBitAry_92, 
     
  CoBitAry_93, 
	CoBitAry_94,
    CoBitAry_95,
	  CoBitAry_96, 
    
   CoBitAry_97,
	  CoBitAry_98,  
   
  CoBitAry_99,	
	  CoBitAry_100,
  CoBitAry_101,
  
  CoBitAry_102,
  
  CoBitAry_103,
  CoBitAry_104,
  CoBitAry_105, 
  CoBitAry_106, 
  	CoBitAry_107,
  CoBitAry_108,  
  CoBitAry_109,  
  
  CoBitAry_110,
  CoBitAry_111,  
    CoBitAry_112,   
    CoBitAry_113, 
         CoBitAry_114,         
  CoBitAry_115, 
  
  CoBitAry_116,
      CoBitAry_117, 
      
  CoBitAry_118, 
  CoBitAry_119, 
      CoBitAry_120, 


        CoBitAry_121, 
    CoBitAry_122, 
    CoBitAry_123, 
    CoBitAry_124, 
    CoBitAry_125, 
    
    CoBitAry_126, 
		CoBitAry_127, 
	 CoBitAry_128, 
	  CoBitAry_129, 
	  CoBitAry_130, 
	  CoBitAry_131, 
	  CoBitAry_132, 
	  CoBitAry_133, 
	  CoBitAry_134, 
	  CoBitAry_135, 
	  
	  CoBitAry_136, 
	  CoBitAry_137, 
	  CoBitAry_138, 
	  CoBitAry_139, 
	CoBitAry_140,
	  CoBitAry_141, 
	  CoBitAry_142, 
	  CoBitAry_143, 
	  CoBitAry_144, 
	  CoBitAry_145, 

  CoBitAry_146, 
	  CoBitAry_147, 
	CoBitAry_148 , //Capture_Set page whether support json pass value 1: support, 0: not supported
	
  CoBitAry_149, 
  CoBitAry_150, 
  CoBitAry_151, 
  CoBitAry_152,	
  CoBitAry_153, 
  CoBitAry_154, 
  CoBitAry_155, 
  CoBitAry_156, 
  CoBitAry_157, 
  
  CoBitAry_158, 
  CoBitAry_159, 
  CoBitAry_160, 
  CoBitAry_161, 
  CoBitAry_162, 
	CoBitAry_163, 
    CoBitAry_164, 
	CoBitAry_165, 
	CoBitAry_166, 
    CoBitAry_167, 
    CoBitAry_168, 
    CoBitAry_169, 
    CoBitAry_170,	  
    CoBitAry_171, 
    CoBitAry_172, 
		CoBitAry_173, 
		CoBitAry_174, 
		 CoBitAry_175,
		 CoBitAry_176, 
  		CoBitAry_177,
		CoBitAry_178,

		CoBitAry_179,
		 CoBitAry_180,
		CoBitAry_181,
	  CoBitAry_182, 	//1: DVR_NVR StreamPage VideoCodeType (BYTE UsedEncType BitControl ["H.264","H.265","MJPEG","H.264+","H.265+" ])
		CoBitAry_183,
		
  CoBitAry_184, 
  
  CoBitAry_185, 
  CoBitAry_186, 
  CoBitAry_187, 
  CoBitAry_188, 
	  CoBitAry_189,
	  
  CoBitAry_190, 
    CoBitAry_191, 
}ControlBitArray_E;



//////////////////////////////////////////////////////////////////////////
 //////////////////////////////////////////////////////////////////////////


//PackHead.Version
#define PackHeadV1		0
#define PackHeadV2      1

#define MaxPackSize		    1400
#define MaxPackSize_2       (8*1024)

//PackHead.Type
#define FramePack				0 
#define ReposPack				1 
#define NoDataPack				2 
#define FileEndPack				3 
#define IFrameEndPack  			4 
#define IsThumbnailsPack			5
#define TalkPassthroughHeart     6 
#define reversPack              7 
typedef struct
{
	BYTE Version : 2; 
	BYTE ExtSize : 6; 
	BYTE Type;
	WORD PackNum;
	UINT FrameNo;
	WORD PackNo; //0,1,2,3...
	WORD PackSize;
}PackHead; 


//////////////////////////////////////////////////////////////////////////


//Type
#define PreviewMain	0
#define PreviewSub	1
#define PreviewMobile 2

//Content
#define PreviewComposite	0
#define PreviewVideoOnly	1

typedef struct
{
	UINT Channel; 
	BYTE Type; 
	BYTE Content; 
    BYTE timepos; 
    BYTE bufsize; 
}PreviewParam;


//////////////////////////////////////////////////////////////////////////
 typedef struct
{
	PreviewParam Param;
	UINT UserKey;
}TcpPreviewReq;


//////////////////////////////////////////////////////////////////////////
 typedef struct
{
	struct sockaddr_in ClientAddr;
	UINT socketfd;
	BYTE Addr[44];
}GetUdpAddrRsp;


//////////////////////////////////////////////////////////////////////////
 typedef struct
{
	GetUdpAddrRsp Rsp;
	PreviewParam Param;
}UdpStartPreviewReq;

typedef struct
{
	UINT UdpPreviewKey;
}UdpStartPreviewRsp;


//////////////////////////////////////////////////////////////////////////
 typedef struct
{
	UINT UdpPreviewKey;
}UdpStopPreviewReq;


//////////////////////////////////////////////////////////////////////////



typedef struct 
{       
	UINT Channel; 
	BYTE Type;    
	BYTE Reserved[7];
} IFrameReq;

//////////////////////////////////////////////////////////////////////////
 #define PTZMinSpeed			0
#define PTZMaxSpeed			100
#define PTZMinCruiseNo		0
#define PTZMaxCruiseNo		63
#define PTZMinPresetIndex	1
#define PTZMaxPresetIndex	255

//Flag
#define PTZControlStart	0
#define PTZControlStop	1

typedef struct
{
	UINT Flag;
	UINT Speed;
}PTZControlNormal;

typedef struct
{
	UINT Flag;
	UINT No;
	UINT Time; /*          
				  0    5S ; 1   10S; 2   15S */
	UINT LineSpeed;
}PTZControlCruise;

typedef struct
{
	UINT Index;
	UINT Time;
}PTZControlPreset;
typedef struct
{
	UINT  CruiseIndex; // ???,??4??? 1-4
	BYTE PpCount; //?????
	BYTE PauseSecs; // ???????
	BYTE Speed; //????
	BYTE Reserved[1];
	BYTE Pps[32]; //?????,????32?
}PTZControlSetPPCruise;

typedef struct
{
	UINT CruiseIndex;//???,1-4
	BYTE Reserved[4];
	
}PTZControlCallCruise;

typedef struct
{
    int PresetNum;
    int reserv[7];
}PTZPresetNum_t;
typedef struct
{
	/*base on 704 * 576 position*/
	int x;
	int y;
	int w;
	int h;
}PTZ3DPosition;

typedef struct
{
	UINT Channel;
	union
	{
		PTZControlNormal Normal; //MsgPTZUp...MsgPTZAutoScan
		PTZControlCruise Cruise; //MsgPTZCruise
		PTZControlPreset Preset; //MsgPTZSetPreset...MsgPTZCallPreset
        PTZPresetNum_t PresetNum; //MsgPTZGetPresetNum
		PTZControlSetPPCruise ppsCruise;//MsgPTZSetPPCruise
		PTZControlCallCruise idxCruise;//MsgPTZCallPattermCruise,MsgPTZCallPPCruise,MsgPTZStartPattermCruise,MsgPTZEndPattermCruise
		PTZ3DPosition Position3D;
	};
}PTZControlReq;

 
typedef struct
{
	BYTE Sensor_id[32];  
	UINT PresetIndex;    
}PTZSensorPresetInfo;
//////////////////////////////////////////////////////////////////////////

typedef struct
{
	UINT Channel;
	BYTE Chroma;        
	BYTE Brightness;    
	BYTE Contrast;      
	BYTE Saturation;    
	BYTE reservel[20];
}ColorCtrlReq;

//////////////////////////////////////////////////////////////////////////


//typedef struct
//{
//	WORD Year; //2011
//	BYTE Month; //1 ~ 12
//	BYTE Day; //1 ~ 31
//	BYTE Hour; //0 ~ 23
//	BYTE Minute; //0 ~ 59
//	BYTE Second; //0 ~ 59
//	BYTE Reserved;
//}DateTime;


//////////////////////////////////////////////////////////////////////////


//RecordType
//#define NormalRecord	0x1
//#define AlarmRecord		0x2
//#define AllRecord		0xFFFFFFFF //Only for req, equal to NormalRecord|AlarmRecord...

#define NoRecord       0x0
#define AllRecord      0xFFFFFFFF

#define NormalRecord  0x1
#define AlarmRecord   0x2
#define MotionRecord  0x4
#define IORecord      0x8
#define PEARecord      0x10   
#define PEALineRecord 0x10  // 2015.11.30
#define AVDRecord     0x20
#define OSCRecord     0x40
#define AllIntelliRec 0x80
#define SensorRecord   0x100
#define PEAAreaRecord  0x200  // 2015.11.30/2016.03.09
#define OCCRecord      0x400  //private zone
#define NetbreakRecord 0x800  //netbreak
#define HDRecord       0x1000 // 2016.03.09
#define FDRecord       0x2000 // 2016.03.09
#define PCCRecord      0x4000 // 2016.03.09
#define MotionAndIo   0x8000 // 2017.02.09
#define PIRRecord      0x10000 //2017.05.09
#define SoundAlarmRecord 0x20000
#define MANUALRecord   0x40000 //2018.05.10 / * Manual_Record */
#define SmartRecord   0x80000
#define OdAlarmRecord  0x100000
#define PersonAlarmRecord 0x200000
#define FDAttrRecord	0x400000
#define CDRecord		0x800000
#define QDRecord		0x1000000
#define LPDRecord			0x2000000
#define RSDRecord			0x4000000
#define ANRRecord			0x8000000
#define ThermalFRecord	    0x10000000 
#define ThermalPRecord	    0x20000000
#define ThermalLRecord	    0x40000000
#define ThermalMRecord	    0x80000000

#define Group1_AllIntRECORD     (PEARecord|PEALineRecord|AVDRecord|OSCRecord|PEAAreaRecord|HDRecord|FDRecord|PCCRecord|SoundAlarmRecord|OdAlarmRecord|CDRecord|QDRecord|LPDRecord|RSDRecord)
#define Group1_AlarmAssemble    0x7FFFFFFF  


#define FireDetRecord           0x1     
#define MeasureRecord           0x2     
#define ThermalRecord           (FireDetRecord|MeasureRecord)  
#define IntrusionRecord         0x4
#define RegionEntranceRecord    0x8
#define RegionExitingRecord     0x10
#define TEMPRecord     0x40
#define RHRecord     0x80
#define VehicleRecord     0x100
#define PedestrianRecord     0x200
#define MotorVehicleRecord  0x400
#define NonmotorizedRecord   0x800
typedef struct
{
	UINT Channel;
	DateTime Begin;
	DateTime End;
	UINT Type; //RecordType
	UINT Channel_EX[8];
	U8 StreamType;//PLAY_BACK_STREAMTYPE_E
	U8 SmartSearch;		//1: enable smart search, 0: disable
    U16 SearchCount;
	UINT MDAttribute;
	UINT SmartRegion[18];	//smart search area
	UINT NewType[4];
}QueryRecordReq;
 typedef struct
{
	UINT StructSize; //sizeof(RecordDetailRsp)
	DateTime Begin;
	DateTime End;
	UINT Type; //RecordType
	UINT Size; 
	UINT newType[4];
}RecordDetailRsp;
 typedef struct
{
	UINT StructSize; //sizeof(RecordDayOutlineRsp)
	WORD Year; //2011
	BYTE Month; //1 ~ 12
	BYTE Day; //1 ~ 31
	BYTE Hour; //0 ~ 23
	BYTE Minute; //0 ~ 59
	BYTE Second; //0 ~ 59
	BYTE Type;
}RecordDayOutlineRsp;

typedef struct
{
	UINT StructSize; //sizeof(RecordDayHalfHourRsp)
	WORD Year;       //2011
	BYTE Month;      //1 ~ 12
	BYTE Day;        //1 ~ 31
	BYTE HarfHour;   //0 ~ 47
	BYTE Minute;     //0 ~ 59
	BYTE Second;     //0 ~ 59
	BYTE Type;
}RecordDayHalfHourRsp;


//////////////////////////////////////////////////////////////////////////
 typedef struct
{
	UINT StructSize; //sizeof(DownloadRecordFileReq)
	UINT UserKey;
	UINT Channel;
	BYTE StreamType;//PLAY_BACK_STREAMTYPE_E
	BYTE useNewRsp;
	BYTE reserv[6];
	
	unsigned int mdAttribute;
}DownloadRecordFileReq;


//////////////////////////////////////////////////////////////////////////
 typedef struct
{
	UINT UserKey;
	UINT Channel;
	UINT Type; //RecordType
	DateTime Begin;
	DateTime End;
	BYTE StreamType;//PLAY_BACK_STREAMTYPE_E
	BYTE ExactFrame[35]; 
	
	unsigned int mdAttribute;
	UINT NewType[4];
}RecordPlayReq;

typedef struct
{
	UINT StructSize; //sizeof(RecordPlayBackReq_New)
	UINT UserKey;
	UINT Channel;
	UINT Type; //RecordType
	UINT NeedframeNums;
	S32  PlaySpeed;	
	UINT mdAttribute;
	DateTime Begin;
	DateTime End;
	BYTE StreamType;//PLAY_BACK_STREAMTYPE_E	
	BYTE resv[80]; 
}RecordPlayBackReq_New;

typedef struct 
{
	UINT StructSize; //sizeof(RecordPlayBackReq_New)
	UINT UserKey;
	UINT Channel;
	UINT NeedframeNums;
	BYTE resv[80]; 
	
}RecordPlayBackCtrlReq;
 typedef struct
{
	DateTime Begin;
	DateTime End;
}ReposRecordDataReq;
 //////////////////////////////////////////////////////////////////////////



typedef struct
{
	UINT UserKey;
}DualtalkReq;

typedef struct
{
	UINT structSize;
	UINT UserKey;
	UINT ch;
	BYTE resver[4];
}DualtalkPassthroughReq;

typedef struct
{
	UINT structSize;

	UINT UserKey;
	UINT ch;
	BYTE resver[4];
}DualtalkChannelReq;

typedef struct
{
	int struct_size;
	int user_key;
	DateTime Begin;
	DateTime End;
	int channel;
	char stream_type;
	unsigned int recordType;
} net_break_record_req_s;

//////////////////////////////////////////////////////////////////////////


//LogType
#define LOG_TYPE_IO         0x0
#define LOG_TYPE_MD         0x1
#define LOG_TYPE_HDD        0x2
#define LOG_TYPE_VLOSS      0x3
#define LOG_TYPE_OPERA      0x4  
#define LOG_TYPE_ALARM      0x5  
#define LOG_TYPE_ALL        0x6  

//Operation type
#define LOG_OPT_FIRST  0x0
#define LOG_OPT_NEXT   0x1
#define LOG_OPT_PREV   0x2 
#define LOG_OPT_LAST   0x3
typedef struct
{   
    DateTime Begin;
    DateTime End;
    UINT Type; 
    UINT Operation;  
    UINT ExpectNum;  
}QueryLogReq;

 
typedef struct
{
    UINT StructSize; //sizeof(QueryLogRsp)
    UINT Channel;
    UINT Type;
    DateTime Point;
    BYTE Reserved[4];
}QueryLogRsp;

 
typedef struct
{
	UINT StructSize;
	char event[64];		///< event description
	BYTE Reserved[4];
}QueryLogRsp_IPC;

//////////////////////////////////////////////////////////////////////////


//Element : ElementSize + ExtensibleStruct + zero or more List
//List : ListSize + one or more Element
//ExtensibleStruct : StructSize + other member define
 typedef struct
{
	UINT StructSize;
	UINT ChannelMask[8];
}ChannelParamReq;

//////////////////////////////////////////////////////////////////////////


//
//MsgType=MsgAlarmReport
 //Status
#define AlarmOn  1 
#define AlarmOff 0 

typedef struct
{
	UINT Channel;
	UINT Status;
	DateTime AlarmTime;
    char RecState;                
    char CurRecType;              
    char Schedule;              
	char RecEnable;            
    UINT ProtocolType;   
	UINT Abilities;      
	UINT Channel_EX[8];
	UINT Status_EX[8];
	UINT IPCDevTypeFlag;  
	U8 MsgValidFlagIPCWeb; // whether the msg is valid for IPC IE , 0:valid , 1:invalid (2016.10.28 add)
	U8  InputNum;                  
	U8  OutputNum;                 
	U8  bBoxEnable : 1; 
	U8  bBoxDisplay : 1;

	U8  Reserve : 6;
	UINT AlarmType;
	/*0:NORMAL;    1:MDALARM;   2:IOALARM;   3:SMART_PEALINE;   4:SMART_AVD;     5:SMART_OSC;
	6:SMART_PEAAREA;  7:SMART_HD;  8:SMART_FD;    9:SMART_CC;*/
	BYTE PowerStat[256];
	BYTE DevName[128];
	BYTE IOName[64];
	U8  bChnMode;   
	BYTE res[3];
	
	UINT ClientAutoLogoutTime ;

	UINT Abilities_ex;
	U8 u8WirelessIpcType;
	BYTE resver[3];
	
	UINT u32AbilitiesArr[8];
		BYTE rev[16];
}RsNetAlarmRpt;

typedef struct{
    short x1;
    short y1;
    short x2;
    short y2;
}Net_Rule_Line_S;

typedef struct
{
	UINT Channel;
	UINT Status;
	DateTime AlarmTime;
}IntelligentAlarmRpt;


 
typedef struct {

    BYTE ChnSwitch;           
    BYTE RuleSwitch;          
    BYTE RuleType;            
    BYTE LineTwoWay;          
    BYTE reserver[4];
    Net_Rule_Line_S RuleLine[32];	/*      64    , 32  ，          1  ，
                                         8               */
}SolePEALineMsg;

typedef struct
{
    SolePEALineMsg RuleLine[32];

}SolePEAAlarmRpt;


 
typedef struct{
    BYTE ChnSwitch;         	  
    BYTE RuleSwitch;        	  
    BYTE reserve[6];
    BYTE RuleRectEnable[8];  	  
    Net_Rule_Line_S RuleRect[32]; 
}SoleGoodsLostMsg;

typedef struct
{
    SoleGoodsLostMsg RuleLostLegacy[32];

}SoleGoodsLostAlarmRpt;

typedef struct
{
	UINT Channel;
	UINT Status;
	DateTime AlarmTime;
}AvdAlarmRpt;

typedef struct
{
	UINT Channel;
	UINT Status;
	DateTime AlarmTime;
}VLossAlarmRpt;


//MsgDevStatReport
//MsgNormalStatusReq
typedef struct
{
	UINT Channel;
	UINT Status;
	DateTime AlarmTime;
	
	UINT ProtocolType;
	UINT Abilities;
	UINT AlarmType;
	/*0:NORMAL;    1:MDALARM;   2:IOALARM;   3:SMART_PEALINE;   4:SMART_AVD;     5:SMART_OSC;
	6:SMART_PEAAREA;  7:SMART_HD;  8:SMART_FD;    9:SMART_CC;*/
	U8 IPCDevTypeFlag;  	
	U8 MsgValidFlagIPCWeb;//whether the msg is valid for IPC IE , 0:valid , 1:invalid (2016.10.28 add);
	S8 s8Reserve[2];
}DevStatRpt;

typedef struct
{
	UINT Channel;
	UINT Status;
	DateTime AlarmTime;
    char RecState;                
}VideoHideAlarmRpt;

typedef struct
{
	UINT Channel;
	UINT Status;
	UINT AreaNum;
	UINT SensorNum; 
	DateTime AlarmTime;
}TelModuleAlarmRpt;


//AIType
#define AIPerimeterAlarm 0 
#define AITripwireAlarm 1 

typedef struct
{
	UINT Channel;
	UINT Status;
	UINT AIType;
	DateTime AlarmTime;
}AIAlarmRpt;

 
#define MAX_AI_POS_COUNT  16
typedef struct  
{
	 
	BYTE Channel;
	 
	BYTE RuleNo;
	 
	BYTE RuleEnable;
	 
	BYTE RuleType;
	 
	BYTE Direction;
	 
	BYTE reservel[3];
	 
	unsigned short aiPoints[MAX_AI_POS_COUNT]; 
} AIDataRpt;

//MsgRecordStatusReport

#define RECORDSTATUSTYPE_NORMAL      0 
#define RECORDSTATUSTYPE_MANUAL      1 
#define RECORDSTATUSTYPE_MOTION      2 
#define RECORDSTATUSTYPE_IO          3 
#define RECORDSTATUSTYPE_MOTION_IO   4  
#define RECORDSTATUSTYPE_MOTION_END  5  
#define RECORDSTATUSTYPE_IO_END      6  
#define RECORDSTATUSTYPE_PEA         7 
#define RECORDSTATUSTYPE_OSC         8 
#define RECORDSTATUSTYPE_PEA_END     9 
#define RECORDSTATUSTYPE_OSC_END     10 
#define RECORDSTATUSTYPE_PEAAREA     11 // PEA-Area 2015.11.26
#define RECORDSTATUSTYPE_PEAAREA_END 12 // PEA-Area 2015.11.26

#define RECORDSTATUSTYPE_SMART       13 
#define RECORDSTATUSTYPE_SMART_END   14 
#define RECORDSTATUSTYPE_PIR         15 
#define RECORDSTATUSTYPE_PIR_END     16 
#define RECORDSTATUSTYPE_OFFLINE	 17
#define RECORDSTATUSTYPE_OFFLINE_END 18


#define RECORDSTATUSTYPE_SOUND       19  // SOUNDDETECTION 2017.08.07
#define RECORDSTATUSTYPE_SOUND_END   20  
 typedef struct
{
	UINT Type;  
	DateTime AlarmTime;
	
	UINT ChannelNum;     
	BYTE RecordStatus;   
	U8  bBoxEnable : 1; 
	U8  bBoxDisplay : 1;
	U8  Reserve : 6;
	BYTE reservel[2];
    UINT AllChanRecState;    
	UINT AlarmType;
	/*0:NORMAL;    1:MDALARM;   2:IOALARM;   3:SMART_PEALINE;   4:SMART_AVD;     5:SMART_OSC;
	6:SMART_PEAAREA;  7:SMART_HD;  8:SMART_FD;    9:SMART_CC;*/
	BYTE  reservel2[4];    
}RecordStatusRpt;

typedef struct
{
	int  SensorNodeId;
	char SensorCmd;
	char OperationType;/*1--modfiy, 2--update,3--add,4--delete*/
	BYTE reserver[2];
	char SensorName[24];
	DateTime AlarmTime;	
}SensorStatusRpt;

typedef enum{
	RSNET_HDDSTATUS_NULL		= 0,
	RSNET_HDDSTATUS_OK			= 1,
	RSNET_HDDSTATUS_UNFORMAT	= 2,
	RSNET_HDDSTATUS_FERROR		= 3,
	RSNET_HDDSTATUS_FULL		= 4,
	RSNET_HDDSTATUS_BAD
}RS_HDDSTATUS_E;

//MsgHddStatusReport
typedef struct
{
	
	BYTE HddStatus;	
	BYTE reserve[3];
	char HddSN[32];		
	DateTime AlarmTime;	
}HddStatusRpt;


//////////////////////////////////////////////////////////////////////////


//RSInfo
#define RSPuInfoTag *(unsigned int*)"RSI"
#define RSPuInfoTypeGPS 'G'
#define RSPuInfoTypeRepos 'R'
#define RSPuInfoTypeEnd 'E'

typedef struct __PuInfoHeadRpt_t
{
	unsigned int Tag : 24;
	unsigned int Type : 8;
	unsigned int InfoSize;
	unsigned long long Time; //(microseconds) Time/1000,000 = the number of seconds after January 1, 1970 UTC
}PuInfoHeadRpt_t;

//pu_info_head_t.type = RSPuInfoTypeGPS, pu_info_head_t.info_size = sizeof(gps_info_t)
typedef struct __GpsInfoRpt_t
{
	double Longitude;
	double Latitude;
	float Speed;
	float SensorSpeed;          
	float Azimuth;    			
	int Signal3G;               
	unsigned int TotalMileage;  
	int Temperature;
	char LatitudeDir;       	
	char LongitudeDir;      	
	char Rectified;             
	char Status;   				
	unsigned char IgnitionFlag; 
	char Reserved[3];
	double LongitudeOffset;
	double LatitudeOffset;
}GpsInfoRpt_t;


//MsgGpsInfoReport
typedef struct 
{
	PuInfoHeadRpt_t stHeadRpt;
	GpsInfoRpt_t stBodyRpt;
	
	DateTime AlarmTime;
}GpsInfoPacketRpt;


//////////////////////////////////////////////////////////////////////////
 typedef enum {
	RECORD_STATUS_STOP_E = 0,
	RECORD_STATUS_NORMAL_E,
	RECORD_STATUS_MANUAL_E,   
	RECORD_STATUS_MOTION_E,
	RECORD_STATUS_IOALARM_E,
	RECORD_STATUS_MOTION_IO_E,
	RECORD_STATUS_INTELLIGENTALL_E,
	RECORD_STATUS_PIR_E,
	RECORD_STATUS_MOTION_PIR_E,
    RECORD_STATUS_PIR_IO_E,
    RECORD_STATUS_MOTION_PIR_IO_E,
	RECORD_STATUS_IO_INTELLIGENTALL_E,//I S
	RECORD_STATUS_MOTION_INTELLIGENTALLE_E,//M S
	RECORD_STATUS_MOTION_IO_INTELLIGENTALLE_E,//M I S
	RECORD_STATUS_PIR_INTELLIGENTALL_E,//P S
	RECORD_STATUS_MOTION_PIR_INTELLIGENTALL_E,//M P S
	RECORD_STATUS_PIR_IO_INTELLIGENTALL_E,//P I S
	RECORD_STATUS_MOTION_PIR_IO_INTELLIGENTALL_E,//M P I S
    RECORD_STATUS_MAX_E
}RS_RECORD_STATUS_E;

typedef enum
{
	IPCBIT0_E = 0,//wether display PID intelligent function, 1 : show that ;
	IPCBIT1_E,    //wether display LCD intelligent function, 1 : show that ;
	IPCBIT2_E,    //wether display SOD intelligent function, 1 : show that ;
	IPCBIT3_E,    //wether display PD intelligent function, 1 : show that ;
	IPCBIT4_E,    //wether display FD intelligent function, 1 : show that ;
	IPCBIT5_E,    //wether display CC intelligent function, 1 : show that ;
		IPCBIT6_E,	  // smart motion
		IPCBIT7_E,	  // deep learning pd
		IPCBIT8_E,	  // deep learning fd
		IPCBIT9_E,

}PageIntelligent_E;
typedef struct
{
	DateTime AlarmTime;
	
	UINT RecordEnable;	
	UINT RecordStatus;	

	UINT MotionEnable;	
	UINT MotionStatus;	
	
	UINT IOEnable;		
	UINT IOStatus;		
	
	UINT VLossStatus;	
	
	BYTE HddStatus[8];	
	BYTE HddSN[8][32];	
	
	
	BYTE RecordAllStatus[32]; 
    BYTE FtpNewVersFlag;    
                            
	BYTE reserve[2];
	
	BYTE zeroChSwitch;
    UINT AudioStatus;   
    U32  PageIntelligent; 	 //ipc intelligent analysis capability sets (see PageIntelligent_E) add 2016.10.27
	UINT IntelligentChnStatus;	
	UINT IntelligentChnStatusExt[6];
	UINT IntelligentStatus;/*only for ipc used , bit value*/
	/*0:NORMAL;1:MDALARM;2:IOALARM;3:SMART_PEALINE;4:SMART_AVD;5:SMART_OSC;
	  6:SMART_PEAAREA;7:SMART_HD;8:SMART_FD;9:SMART_CC;*/
	UINT CameraCoverSwitch;
	UINT CameraCoverState;
	UINT MotionStatusExt[8];  
	UINT IOStatusExt[8];      
	BYTE RecordAllStatusExt[8][32];
	UINT PIRStatusExt[8];
	UINT SmokeStatusExt[8];
	BYTE PageIntelligentChn[128];
	
	BYTE  InputNum[256];                  
	BYTE  OutputNum[256];                 

	UINT PirEnable;		
	UINT PirStatus;     
	BYTE PowerStateChange[256];
	BYTE PowerChargeState[256];
	UINT AudioStatusExt[8];      
	BYTE PlaybackState;   
	
	BYTE HddStatus_ex[32];	
	BYTE PageIntelligentChnExt[128];
	UINT AlarmSwitch;
	BYTE res[91];
}DevAllStatusRpt;

typedef struct  
{
	UINT structSize;
	int status;
	BYTE resver[256];
}FtpUpgradeStatus;

typedef struct
{
	BYTE code_mode;
	BYTE curShowMode;
	BYTE curStreamNum;
	BYTE unused[13];
}FishEyeIpcStatusRpt;

 
typedef struct
{    
    DateTime LastTime; 
    BYTE ChannelNo;    
    BYTE RecType;      
    BYTE reserved[22];
}DevLastRecordRpt;

 
typedef struct
{
    BYTE OldVersion[8];     
    BYTE NewVersion[8];     
    BYTE model[16];         
    BYTE message[512];      
    BYTE reserved[512];
}HttpUpgsRemoteParam_S;
typedef enum
{
	ABILITY_TYPE_MAINSTREAM,/*0*/
	ABILITY_TYPE_SUBSTREAM,
	ABILITY_TYPE_SNAPSTREAM,
	ABILITY_TYPE_OSD,
	ABILITY_TYPE_COLOR,
	ABILITY_TYPE_TIME,/*5*/
	ABILITY_TYPE_COVER,
	ABILITY_TYPE_MOTIONSET,
	ABILITY_TYPE_MOTIONAREA,
	ABILITY_TYPE_IO, 
	ABILITY_TYPE_PTZ,/*10*/
	ABILITY_TYPE_IMAGE,
	ABILITY_TYPE_TIIPC,
	ABILITY_TYPE_NOSUPMAINSTREAMPARAM,
	ABILITY_TYPE_NOSUPSUBSTREAMPARAM,
	ABILITY_TYPE_NOSUPMOBILESTREAMPARAM,/*15*/
	ABILITY_TYPE_INTELLIGENT,
	ABILITY_TYPE_IMAGE_IRIS,
	ABILITY_TYPE_H265,
	ABILITY_TYPE_FISH_EYE,
	ABILITY_TYPE_BINOCULARS,/*20*/ 
	ABILITY_TYPE_OSDTRANSPARENCY,
	ABILITY_TYPE_CORRIDOR_ANGLEROTATION,
	ABILITY_TYPE_PIR,
	ABILITY_TYPE_SMART_MOTIION,
	ABILITY_TYPE_SUPPROT_WIREFREE,/*25*/
	ABILITY_TYPE_WHITE_LIGHT,
	ALILITY_TYPE_LOUD_SPEAKER ,
	ABILITY_TYPE_TALK_HALF,
	ABILITY_TYPE_TALK_FULL,
	ABILITY_TYPE_EVENTSTREAM,/*30*/
	ABILITY_TYPE_SOUNDDETECTION, 
	ABILITY_TYPE_ODDETECTION ,
	ABILITY_TYPE_DL,
	ABILITY_TYPE_IVALINES,
	ABILITY_TYPE_HKPTZ,/*35*/
	ABILITY_TYPE_NEWPTZ,
	ABILITY_TYPE_INTELLIGENT_PLUS_PIR,
	ABILITY_TYPE_MOTION_PIR,
	ABILITY_TYPE_IR_LED,
	ABILITY_TYPE_IR_SCHEDULE,/*40*/
	ABILITY_TYPE_IR_TRIGGER,
	ABILITY_TYPE_CH256_IPC,
	ABILITY_TYPE_IFRAME_INTERVAL,
	ABILITY_TYPE_AFOCUS,    
	ABILITY_TYPE_IMAGE_DAY_AND_NIGHT,/*45*/
    ABILITY_TYPE_SUPPORT_VBR_CBR,
    ABILITY_TYPE_SHOW_DLFD_PAGE , 
    ABILITY_TYPE_SUPPORT_WATHERMARK, 
    ABILITY_TYPE_DISSUPPORT_OSD_CUSTOM, 
	ABILITY_TYPE_SHOW_DLPD_PAGE,  
	ABILITY_TYPE_DISSUPPORT_IRCUT_VIDEOAUTO,
	ABILITY_TYPE_HLC,
	ABILITY_TYPE_AI_AREA,
	ABILITY_TYPE_SMART_IR, 
	ABILITY_TYPE_NEW_TALK_FULL, 
	ABILITY_TYPE_WIRELESS_SAMPLING_FREQUENCY_8K,  /* 56 */ 
	ABILITY_TYPE_MULTICHANNEL,	
	
	ABILITY_TYPE_SHOW_DLPID_PAGE,  
		ABILITY_TYPE_SHOW_DLLCD_PAGE,  
		ABILITY_TYPE_JSON_PARAM , 
 ABILITY_TYPE_FLOOD_LIGHT_AUDIO,  
     ABILITY_TYPE_FLOOD_LIGHT_COLOR_IMAGE,  
	ABILITY_TYPE_POS,  
    ABILITY_TYPE_HIDE_AGC,  
    ABILITY_TYPE_IR_LED_MANUAL,  
    ABILITY_TYPE_SUPPLEMENT_LIGHT,  
    ABILITY_TYPE_FLICKERLESS, 
     ABILITY_TYPE_SMART_MOTION_DETECTION, //Smart Motion Detection
     ABILITY_TYPE_FACE_MAX_PIXEL, 
     
	ABILITY_TYPE_WDR_HIDE_INDOOR, /* 70 */ 
	
    ABILITY_TYPE_IMPORT_EXPORT, 
    
    ABILITY_TYPE_VOICE_PROMPTS, 
	ABILITY_TYPE_AUDIO_INPUT_OUTPUT, 
	ABILITY_TYPE_WDR_HIDE_AI_AREA, 
	ABILITY_TYPE_HIDE_SOD,  
    ABILITY_TYPE_HIDE_CC,  
    ABILITY_TYPE_RED_BLUE_LIGHT,
    ABILITY_TYPE_FTP_UPGRADE_IPC, 
    ABILITY_TYPE_NEW_IMAGE_IRIS,  
    ABILITY_TYPE_3D , 
    ABILITY_TYPE_FULL_COLOR,
    ABILITY_TYPE_3861L_REMOTE_WAKEUP,
    ABILITY_TYPE_UI5,
	ABILITY_TYPE_DETECTVERSION, 
	ABILITY_TYPE_IS_FUHAN_IPC,
	ABILITY_TYPE_IS_LIANYONG_IPC, 
	ABILITY_TYPE_SC335, /* 87 */ 
	ABILITY_TYPE_SUPPORT_ROTATE_AND_DEFOG, 
	ABILITY_TYPE_ANR, 
    ABILITY_TYPE_HTTP_UPGRADE_IPC, 
    ABILITY_TYPE_IPC_AI_SCHEDULE, 
    ABILITY_TYPE_MORE_RECORDTIME,     
	ABILITY_TYPE_HIDE_GPIO_AUTO, 
	ABILITY_TYPE_TZ_SIREN, 
	ABILITY_TYPE_IPC_LPD,  
	ABILITY_TYPE_DETERRENCEAREA, 
    ABILITY_TYPE_ROI, 
    ABILITY_TYPE_DISARMING, 
    ABILITY_TYPE_INTELLIGENT_ALARM, 
    ABILITY_TYPE_IMAGE_SMARTILLUMINATION, 
	ABILITY_TYPE_PERSON_DETECTION, 
	ABILITY_TYPE_PID_NO_RULETYPE, 
	ABILITY_TYPE_OSD_SWITCH, 
    ABILITY_TYPE_TCP_3861L_REMOTE_WAKEUP, 
	ABILITY_TYPE_TZ_MESH, 
	ABILITY_TYPE_XT_WAKEUP_TIME, 
	ABILITY_TYPE_6441_REMOTE_WAKEUP, 
	ABILITY_TYPE_INTELLIGENT_MULTIPOINTDRAWLINE ,
	ABILITY_TYPE_FIELDANGLE,   
    ABILITY_TYPE_NO_ROIFPS,   
	ABILITY_TYPE_SENSITIVITY_EX, 
	ABILITY_TYPE_TARGETVALIDITY, 
	ABILITY_TYPE_MORE_RECORDTIME2, 
    ABILITY_TYPE_DRAW_POINT_MOTION, 
    ABILITY_TYPE_LOREX_TALK_FULL,   
    ABILITY_TYPE_T40_AUTORES,       
    ABILITY_TYPE_MIN_MAX_PIXEL, 
	ABILITY_TYPE_PTZ_VERSION3,    
	ABILITY_TYPE_NO_PTZ_ANALOG_SET, 
    ABILITY_TYPE_EVENTCHECK_SNAP    
}ABILITY_TYPE_E;



//MsgRemoteCHStatusReport
//MsgRemoteCHStatusReq
typedef struct
{
	unsigned long long DevType;   
	char CurChnName[20];          

	char CurChnState;             
    char RecState;                
    char CurRecType;              
    char MDState;                 

    char IOState;                 
    char VLossState;              
	char HddState;                
    char MDSchedule;              

    char AlarmSchedule;           
	
    unsigned char ChannelNum;		 
    BYTE  IPCDevTypeFlag;         
    char  NewDevAbilityModeFlag;       
	
    UINT ProtocolType; 
	UINT Abilities;    

	char chnName_EX[128];
	char chnMode;        
	
	unsigned char u8WirelessIpcType;    
	char res[6];
	U32 AbilitiesEx;              
	U32 u32AbilitiesArr[8];
	char resver[116 - 32];
}DevChnInfo;
C_ASSERT(sizeof(DevChnInfo) == 48+256);

 
typedef enum
{
    IPC_Reserve_e = 0,    
    IPC_RS_H264_e = 1,
    IPC_RS_H265_e,
    IPC_Onvif_H264_e,
    IPC_Onvif_H265_e,
    IPC_ENCODE_H265_e,/*In view of the third party manufacturer, whether to support h264 / h265 coding*/
    IPC_RS_H264_plus_e,
    IPC_RS_H265_plus_e,
    IPC_RS_H264_H265_plus_e,
	IPC_RS_H264_AVBR_e,
}IPC_Dev_Type_e;

//MsgRemoteCHStatusReport
//MsgRemoteCHStatusReq
typedef struct
{
	int StructSize;
	int channel;
	DevChnInfo ChnInfo;
}RemoteChnStatusRpt;


#define FTPUPGRADE_SUCCESS    0
#define FTPUPGRADE_UPGRADEING 1
#define FTPUPGRADE_PRE_REBOOT 2 
#define FTPUPGRADE_ERROR      3 

typedef struct {
	BYTE UpgradeProcess;  
	BYTE UpgradeStatus;    
	BYTE reserved[2];	
}UpgradeRpt;



//////////////////////////////////////////////////////////////////////////
 //////////////////////////////////////////////////////////////////////////
 #define MaxUpgradeFileHead 1024*5

typedef struct
{
	UINT UserKey;
	BYTE FileHead[MaxUpgradeFileHead];
}RS_UpgradeReq;

typedef struct 
{
	unsigned int UpgradeBitmap; //must be int here,can't be long
	unsigned int UpgradeFileSize;
}RSNewMode_UpgradeRsp;

 
typedef struct
{
    UINT UserKey;      
    UINT FileSize;     
    UINT ChannelMask;  
    BYTE reserved[4];
    BYTE FileName[256];
    UINT ChannelMask_EX[8];  
}RS_UpgsIpcReq;

 
typedef struct {
    unsigned int struct_size;
    int          file_length;
    char         file_name[64];
    unsigned char reserve[64];
}upgrade_power_system_file;

typedef struct {
    unsigned int struct_size;
    int          file_num;
    unsigned char reserve[64];
}upgrade_power_system_head;



#define MaxUpgradeModules  32
/*
typedef struct
{
	upgradefileheaderentry_t NeedUpgrade[MaxUpgradeModules];
}RS_UpgradeRsp;
*/


//MsgType=MsgRemoteUpgrade, MsgSubType=MsgRemoteUpgradeData,MsgSize=MaxUpgradeFileHead
#define MaxUpgradeDataSize	4096 
 typedef struct
{
	ULONG Crc;
}RemoteUpgradeEndCheck;

typedef struct
{
    BYTE WriteFlashFlag; 
    BYTE reserved[3];
}RemoteUpgradeEndWriteFlash;



typedef struct 
{
    unsigned char Progress;
    char reserved[3];
}WriteFlashProgress;


typedef struct
{
	WORD Ssl;
	WORD Port;
	BYTE Server[MaxNameLen];
	BYTE Sender[MaxNameLen];  
	BYTE Receiver[MaxNameLen];
	BYTE Password[MaxNameLen];
    BYTE TestType;            
	BYTE StopTest;
	BYTE Reserved[14];
	BYTE RecvEmail[3][MaxNameLen];
	BYTE username[MaxNameLen];
} EmailTestReq;

typedef struct
{
	WORD Ssl;
	WORD Port;
	BYTE Server[128];
	BYTE Sender[128];  
	BYTE Receiver[128];
	BYTE Password[128];
    BYTE TestType;            
	BYTE StopTest;
	BYTE Reserved[14];
	BYTE RecvEmail[3][128];
	BYTE username[128];
} NewEmailTestReq;



typedef struct
{
	BYTE Serveraddr;
	BYTE Hostname[MaxNameLen];
	BYTE Username[MaxNameLen];
	BYTE Password[MaxNameLen];
    BYTE s8TestType;
	BYTE s8CommaxUseLoginFlag;
	BYTE s8UseDDNS;
    BYTE Reserved[12];

} DDNSTestReq;

 
typedef struct
{
    BYTE ReqType;    
    BYTE ReqSubType; 
    WORD ReqMsgSize; 
    BYTE reserved[28];
}RemoteCheckReq;

 
typedef struct
{
    BYTE MainType;
    BYTE SubType;
    int  RetValue;
    BYTE reserved[502];
}RemoteCheckRsp;

typedef struct
{
	int  RetVal;
	BYTE RetMsg[500];
} TestRsp;


#define HDDFORMAT_SUCCESS            0
#define HDDFORMAT_FORMATTING         1 
#define HDDFORMAT_FAIL               2 
#define CANNOT_HDDFORMAT_RECDOWNLOAD 3
typedef struct
{
	UINT HddBitmap;
	UINT ChannelBitmap;	
		
	BYTE Reserved[12];
} HddFormatReq;

typedef struct 
{
	BYTE HddNO;     
	BYTE HddFormatProcess; 
	BYTE HddFormatStatue;  

	 BYTE Reserved[13];
}HddFormatRsp;
//////////////////////////////////////////////////////////////////////////

#define MaxTimeZoneSize  10
typedef struct 
{   
    DateTime Time;
    char     TimeZone[MaxTimeZoneSize];
    char     Reserved[42];
}TimeSyncReq;

//////////////////////////////////////////////////////////////////////////

typedef struct 
{
	/*  ：         VGA ，  0=CIF, 1=QCIF, 2=D1  ，
 
	           */
	UINT    StructSize;
	WORD	wPicSize;				/* 0=CIF, 1=QCIF, 2=D1 3=UXGA(1600x1200), 4=SVGA(800x600), 5=HD720p(1280x720),6=VGA*/
	WORD	wPicQuality;			 
} NET_DVR_JPEGPARA, *LPNET_DVR_JPEGPARA;

typedef struct 
{
	UINT StructSize; //sizeof(RemoteCaptureReq)
	UINT UserKey;  //User key
	UINT Channel;  //Channel No.
	NET_DVR_JPEGPARA jpgPara;//Picture quality parameters
} RemoteCaptureReq;

typedef struct
{
	UINT picSize;
	BYTE Reserved[16];
} RemoteCaptureRsp;

///////////////////////////////////////////////////////////////////////////
//Snapt Report
//Request
typedef struct 
{
	UINT UserKey;
	WORD reserved1;
	WORD reserved2;
} SnaptReportReq;

typedef struct 
{
	DateTime snaptTime; 
	UINT     picSize;
}SnaptCommInfo;
//Motion Report
typedef struct
{
	SnaptCommInfo cmInfo;
	WORD          ch; //0,1,2
	WORD          reserved;
} SnaptMotionReport;

//////////////////////////////////////////////////////////////////////////

//NVR



#define MAX_UNAME_LEN 10
#define MAX_PWD_LEN   14

typedef struct _NetMDevInfoReq_ 
{
   BYTE msgid[16];  //message id
   BYTE user[MAX_UNAME_LEN]; //user name (for device's authority)
   BYTE pwd[MAX_PWD_LEN];    
   BYTE cip[4];     //current device ip
   
   BYTE ip[4];     //the device ip what the client wants to change into
   BYTE mask[4];   //the device net mask
   BYTE gw[4];      //the device default gateway
   BYTE dns1[4];    //DNS1
   BYTE dns2[4];    //DNS2
   WORD mport;      //media port   
   WORD wport;      //web port
   BYTE wMode;      //net mode 2:static
   BYTE wNewFlag;   //1:new, 0:old
   BYTE SonixSetMac;//1:setmac
   BYTE reserved;
}NetMDevInfoReq;


typedef struct _NewNetMDevInfoReq_ 
{
    union
	{
		NetMDevInfoReq DevInfoReq;
		BYTE IpcName[64];
	};
	U64  devTypeULL;            
	BYTE macAddr[36];   
}NewNetMDevInfoReq;

struct NetMDevInfoRsp 
{
	BYTE msgid[16];  
};

//#define MsgSearchDevCfg         13
typedef struct _RsNetSearchReq_t 
{
	BYTE msgid[16];  //message id
	BYTE user[64]; //user name (for device's authority)
	BYTE pwd[64];    
	BYTE cip[4];     //current device ip

	BYTE ip[4];     //the device ip what the client wants to change into
	BYTE mask[4];   //the device net mask
	BYTE gw[4];      //the device default gateway
	BYTE dns1[4];    //DNS1
	BYTE dns2[4];    //DNS2
	BYTE macAddr[40];   
	U64  devTypeULL;
	S32 mport;      //media port   
	S32 wport;      //web port
	BYTE wMode;      //net mode 2:static
	BYTE wNewFlag;   //1:new, 0:old
	BYTE SonixSetMac;//1:setmac
	BYTE CMSUsePoint2Point; //0:broadcast 1:udp point to point 
	S32 time_zone;
	DateTime cur_time;
	BYTE reserved[512 - 8];
}RsNetSearchDevReq_t;
//////////////////////////////////////////////////////////////////////////

//NVR
 typedef struct
{
	UINT UserKey;
}SearchRemDevReq;

typedef struct
{
    UINT StructSize;		//sizeof(SearchRemDevRe)
    BYTE IPAddr[4];			 
    BYTE Netmask[4];
    BYTE GateWay[4];
    BYTE Dns1[4];
    BYTE Dns2[4];

    UINT Port;				 
    UINT WebPort;

    BYTE DevType[8];
    char UserName[36];		 
    char UserPW[36];		 
    char DeviceName[36];	 

    BYTE Protocol;		  //0:RS, 1:HiK, 2:DaH, 3:HH, 4:Onvif
    BYTE ChnMax;			 
    BYTE Version ;
    BYTE switchmode;  

    BYTE MacAddr[36];
    U8 switchflag;  
    U8 portnum;     
    U8 FrontEndChnnal;
    U8 NetWorekMode;
	unsigned long long DevTypeULL;

	
	char hardware[36];
	char software[36];
	char devicetype[24];
	char manufacturer[36];
	
	U8 NetInterface;
    U8 reserved2[3];
	U8 MulChannel[8];
	char Ipv6Addr[64];
}SearchRemDevRep;


//////////////////////////////////////////////////////////////////////////

//NVR



typedef struct
{
	UINT StructSize;		//sizeof(SetRemDevNetRe)

	UINT UserKey;
	
	BYTE TargetIPAddr[4];			 
	UINT TargetPort;				     
	
     
    BYTE IPAddr[4];
     
    BYTE NetMask[4];
     
    BYTE GateWay[4];
     
    UINT Port;
     
    UINT WebPort;
    /*DNS1*/
    BYTE Dns1[4];
    /*DNS2*/
    BYTE Dns2[4];
	
	char UserName[36];		     
	char UserPW[36];		     
	
	BYTE MacAddr[36];
	unsigned long long DevTypeULL;
	BYTE Version ;
	BYTE reserved[3];
}SetRemDevNetReq;

typedef struct
{
	UINT StructSize;		//sizeof(SetRemDevNetRep)
	UINT ErrCode;			
}SetRemDevNetRep;


//////////////////////////////////////////////////////////////////////////



typedef struct
{
	UINT StructSize;
	UINT ChannelBitmap[8]; 
}VideoActivationReq;

// ErrCode 
#define E_SUCCESS    0        /** < succeed > **/
#define E_FAILED     -1       /** < failed  > **/
#define E_CONTENT    -101     /** < content failed > **/
#define E_CONNECT    -102     /** < connect failed > **/
#define E_SEND       -103     /** < send faile > **/
#define E_RECV       -104     /** < recv faile > **/
typedef struct 
{
	char InfoFlag;  
	char ErrCode;   //  
	char reserve[2];
	char RetMsgInfo[500];
}ActivateCloudRsp;


typedef struct
{
	BYTE FtpAddr[MaxNameLen];
	UINT FtpPort;
	BYTE Username[MaxNameLen];
	BYTE Password[MaxNameLen];
	BYTE CloudSGFtpTestFlag;
	BYTE Reserved[15];
} FtpWriteFileTestReq;

typedef struct
{
	char ddnsid[MaxNameLen];
	int ErrCode;
}GetDDNSIDRsp;

typedef struct
{
    UINT StructSize; //sizeof(RebootIpcReq)
    UINT ChannelMask;
	UINT UserKey;    //User key
    BYTE reserved[4];
    UINT ChannelMask_EX[8];
}RebootIpcReq;
typedef struct
{    
    BYTE caption[128];  
    BYTE RepaireType;   
    BYTE ErrorType;     
    BYTE reserved[6];
}SG_Repaire_t;

 
typedef struct
{    
    BYTE caption[128];  
    BYTE EquipMaintain; 
    BYTE MaintainRes;   
    BYTE reserved[6];
}SG_Maintenance_t;

 
typedef struct
{    
    UINT ChannelMask;   
    BYTE type;          
    BYTE reserved[3];
}SG_PicUpload_t;

 
typedef struct
{
    UINT StructSize;  
    BYTE mode;        
    BYTE reserved[3];
    union
    {
        SG_Repaire_t Repaire;
        SG_Maintenance_t Maintain;
        SG_PicUpload_t PicUpload;
    };
}SGManualUploadReq;

 
typedef struct
{
    UINT StructSize; 
    BYTE ReqType;    
    BYTE PreviewMode;
    BYTE EncodeCh;   
    BYTE reserved[25];
}ZeroChnStatReq;

 
typedef struct
{
    UINT StructSize; 
    BYTE SplitMode;  
    BYTE PreviewMode;
    BYTE reserved[2];
    BYTE ChnList[32];
}ZeroChnStatRsp;

 
typedef struct
{
	UINT devId; 
	BYTE sensorType;  
	S8   Sensorname[24]; 
	S8 sensorCmd;
	BOOL ruleSwitch;
}SensorDevReq;

typedef struct 
{
	S32 remoteCmd;
}MobileRemoteControlStatusReq;


typedef struct 
{
	S8 connectStatus;
}RFConnectReq;
typedef struct
{
	UINT Channel;
	
	UINT delayTime;

	BYTE status;
	BYTE reservel[7];
}SetIOAlarmReq;

typedef struct
{
	int structSize;
	BYTE Reserve[4];
	BYTE status[MAXIOINFO];
}GetIOAlarmReq;

typedef struct 
{
	int   UserKey;
	char  Reserve[4];
}RemoteBackupReq_t;

typedef struct 
{
	char msgHead[16];
    char respInfo[40*1024-16];
	char filename[32];
	int  paramLen;
}RemoteBackupResp_t;

typedef struct 
{
	int structSize;
	int  paramLen;
	char filename[32];
    char respInfo[384*1024];

}RemoteNewParamBackupResp_t;
typedef struct 
{
    int structSize;
    int  paramLen;
    char filename[128];
    char respInfo[384*1024];
}RemoteNewParamBackupRespCompatible_t;

typedef struct 
{
	DateTime starTime;
	DateTime endTime; 
	BYTE alarmType;
	BYTE reportType;
	BYTE censusType;
	BYTE reserve;
	UINT channel;
}SearchSmartCountReq;

typedef struct
{
	BYTE alarmType;
	BYTE version;  
	BYTE reserve[2];
	UINT channel;
	int  report[32];
	int  reportExt[32]; 
	BYTE filename[32];//heat mapping name
}SearchSmartCountResp;

typedef struct 
{
	UINT StructSize; 	
	BYTE Password[256];
	BYTE reservel[256];
}RSNet_SoleSavetoDev_t;
typedef struct
{
	UINT StructSize; //sizeof(RecordDetailRsp)
	DateTime Begin;
	DateTime End;
	UINT Type; //RecordType
	UINT Size; 
    int  recordId;
    int  diskEventId;  
    BYTE ReqType;//0: jpeg 1: png 2:  I frame
    BYTE lockstat;	
	BYTE dst_flag;
	BYTE reservel[5];

	int  FirstThnOff;  
	U32  newType[4];
}NewRecordDetailRsp;

typedef struct
{
    UINT StructSize;
    UINT FrameSize;
    BYTE Type;//0: jpeg 1: png 2:  I frame
    BYTE reserve[55];
    NewRecordDetailRsp rsp;
}ThumbnailRsp;

typedef struct
{
  UINT structSize;
  BYTE reserve[12];
  UINT ch[8];
  DateTime eventTime;
}SnapPicForP2PReq;

typedef struct
{
  UINT structSize;
  UINT width;
  UINT height;
  UINT picSize;
  BYTE ch;
  BYTE Type;//0: jpeg 1: png 2:  I frame
  BYTE reserve[14];
  DateTime eventTime;
}SnapPicForP2PResp;

typedef struct{
	UINT structSize;
	UINT chno;
	BYTE reserve[16];
}Channel_Pair;

typedef struct{
	UINT structSize;
	int error_code;
	BYTE reserve[16];
}Return_Code;

typedef struct{
	UINT structsize;
	int chno;
	BYTE streamtype;
	BYTE reserve[7];
}ForceIFrame;

typedef struct
{
	UINT StructSize;
	UINT chn;
	BYTE FloodLightMode;  
	BYTE FloodLightValue; 
	BYTE AudioAlarmSwitch; 
	BYTE FlashLight;    
	BYTE LineOutVolume;   
	BYTE FlashFrequency;
	
	BYTE isDualtalkWorking;
	BYTE RedBlueLightSwitch;
	BYTE reserve[56];
}INTF_PREVIEW_CHANGE_S;

typedef enum
{
	DELETE_OK = 0,
	DELETE_FAILE_1,
	DELETE_FAILE_2,
	DELETE_FAILE_3,
}DeleteStatus_E;

typedef struct  
{
	UINT StructSize;
	DeleteStatus_E DeleteStatus;
	BYTE reserver[64];
	NewRecordDetailRsp recordinfo;
}DeleteRecordsRsp;

typedef struct
{
	UINT StructSize;
	UINT UserKey;
	UINT ChannelMask_EX[8];
	BYTE FileName[256];
	UINT FileSize;
	BYTE reserve[28];
}RS_UpgradeReq2;


typedef enum
{
	IMP_PARAM_CTRL = 0,
	IMP_PARAM_MODE,
	IMP_PARAM_LIST,
	IMP_PARAM_LIVE,
	IMP_PARAM_BUTTON,
}ImpParam_E;
typedef struct
{
	UINT StructSize;
	UINT ChannelMask;
	ImpParam_E type;
	BYTE getOrset;//0:get , 1:set
	BYTE resevered[3];
}RS_ImpInfoReq_t;

typedef struct
{
	UINT param_size;	
	BYTE resevered[4];
	BYTE AlgName[8];	
	BYTE algParam[255*1024];
}RS_ImpLive_t;

/* Dev Info */
typedef struct tagAlgList
{
	int alg_num;		
	char resevered[4];
	char alg_list[8][8];	
	int alg_status[8];	
}ImpAlgList_t;

 
typedef struct
{
	int isSet;
	int type;
	char param[512];
}ImpAlarmMode;

typedef struct
{
	ImpAlarmMode mode[4];
}ImpAlarmMode_t;

 
typedef struct
{
	BYTE algName[8];
	BYTE algCtrl;
	BYTE resevered[7];
}ImpControl_t;
 typedef struct
{
	UINT StructSize;
	UINT ChannelMask;
	ImpParam_E type;
	BYTE getOrset;//0:get , 1:set
	BYTE resevered[3];
	union
	{
		ImpControl_t ImpCtrl;
		ImpAlarmMode_t ImpMode;
		ImpAlgList_t ImpList;
		RS_ImpLive_t ImpLive;
	}imp;
}RS_ImpInfo_t;

typedef struct  
{
	UINT StructSize;
	UINT channel;
	UINT PictureLen;
	UINT JsonLen;
	DateTime Time;
	BYTE res[128];
}RS_AlarmPicReport;


typedef struct  
{
	UINT StructSize;
	UINT times;
	DateTime dtm;
	BYTE mac[32];
	BYTE serialNumber[32];
	int loginlimitcount;
	int locktime;
	BYTE res[440];
} RS_loginFailedInfo_t;

typedef struct
{
	UINT StructSize;
	UINT valid;
	char TestIP[32];
	char reserve[32];
}RSNet_IsValidIP_t;

typedef struct {
    UINT StructSize; 	
    BYTE mac[20];
}RSNet_SendMac_t;

typedef enum
{
	PLAY_TYPE_NORMAL = 0,//all I frame and P frame
	PLAY_TYPE_I_CONTINUOUS = 1,//Continuous I frame
	PLAY_TYPE_I_SKIP_ONE = 2,//Skip one I frame
	PLAY_TYPE_I_SKIP_TWO = 3,//Skip two I frame
	PLAY_TYPE_I_SKIP_THREE = 4,//Skip three I frame
	PLAY_TYPE_I_SKIP_FOUR = 5,//Skip four I frame
	PLAY_TYPE_I_SKIP_FIVE = 6,//Skip five I frame
	PLAY_TYPE_I_SKIP_SIX = 7,//Skip six I frame
	PLAY_TYPE_I_SKIP_SEVEN = 8,//Skip seven I frame
	PLAY_TYPE_I_SKIP_EIGHT = 9,//Skip eight I frame
	PLAY_REVERSE_I_CONTINUOUS = 20,// reverse I frame
	PLAY_REVERSE_I_ONE = 21,// reverse one I frame
	PLAY_REVERSE_I_TWO = 22,
	PLAY_REVERSE_I_THREE = 23,
	PLAY_REVERSE_I_FOUR = 24,
	PLAY_REVERSE_I_FIVE = 25,
	PLAY_REVERSE_I_SIZ = 26
}PlaySpeedCtrl;

typedef struct
{
	UINT StructSize;
	UINT interval;
	DateTime startTime;	
	DateTime endTime;
	UINT channel;
	UINT recordType;
	UINT userkey;
	char res[28];
}RSNet_GetPicStreamReq_t;

typedef struct 
{
	UINT PreviewChannel[8];   
	unsigned char UserPreview;      
	unsigned char Reserv[7];     
}RsSamsungPreview;

typedef struct
{
	RsSamsungPreview alluser[7];		
	unsigned  int PreviewCovert[8];         
}RsNetSamsungPCAlarmRpt;

typedef struct
{
  UINT StructSize;
  int UserKey;
  char res[256];
} RsNet_NewDataLinkReq_t;
typedef struct
{
  UINT structSize;
  U32 sdvalue;
  char res[64];
}RsNet_GetSDAlarmValueRsp_t;

typedef enum {
    SRT_AISnapPicture,
    SRT_AIFaceAlarm,
    SRT_AIObjectAlarm,
    SRT_Heart,
	SRT_HeatMap,
	SRT_CrossCount,
	SRT_CcScenario,
    SRT_AIPlateAlarm,
    SRT_Count
} StreamReportType_E; 

#pragma pack()

#endif

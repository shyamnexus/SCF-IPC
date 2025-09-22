#pragma once

#include "ptz_protocol.h"
#include "dome_common.h"
#include "dome_globaldata.h"

#if defined(_SDK_NT98525_)
#define WRITE_SERIAL_DEVPATH "/dev/ttyS1"
#define READ_SERIAL_DEVPATH "/dev/ttyS2"
#elif defined(_SDK_NT98528_) || defined(_SDK_NT98529_)
#define WRITE_SERIAL_DEVPATH "/dev/ttyS1"
#define READ_SERIAL_DEVPATH "/dev/ttyS4"
#elif defined(_SDK_SC379G_128M_)
#define WRITE_SERIAL_DEVPATH "/dev/ttyS3"
#define READ_SERIAL_DEVPATH "/dev/ttyS1"
#else
#define WRITE_SERIAL_DEVPATH ""
#define READ_SERIAL_DEVPATH ""
#endif

extern int g_s32debugLeve;

namespace mcuprotocol
{
    enum
    {
        domerpotocollen4 = 4,
        domerpotocollen7 = 7,
        domerpotocollen8 = 8,
        domerpotocollen13 = 13,
    };

    enum
    {
        domemaxrecvlen1 = 1,
        domemaxrecvlen16 = 16,
        domemaxrecvlen32 = 32,
        domemaxrecvlen64 = 64,
        domemaxrecvlen128 = 128,
        domemaxrecvlen256 = 256,
    };

    #define STM_MAX_DATA (525)
    #define UPGRADE_STM_SUBMSG_LEN (512)
    #define UPGRADE_STM_MAINMSG_LEN (525)

    class communicer
    {
    public:
        communicer(/* args */){}
        virtual ~communicer(){}
    public:
        virtual int open() { DOMEDEBUG(DBG_LEVE_ERR, "virtual or interface no define");return 0; }
        virtual int send(const void *pbuf, const unsigned int buflen) { DOMEDEBUG(DBG_LEVE_ERR, "virtual or interface no define");return 0; }
        virtual int receive(void *pbuf, unsigned int buflen) { DOMEDEBUG(DBG_LEVE_ERR, "virtual or interface no define");return 0; }
        virtual int close() { DOMEDEBUG(DBG_LEVE_ERR, "virtual or interface no define");return 0; }
        virtual int getfd() const { DOMEDEBUG(DBG_LEVE_ERR, "virtual or interface no define");return 0;}
    };

    namespace serialtocol
    {
        enum SerialBaudrate_E
        {
            BAUDRATE_1200 = 1200,
            BAUDRATE_2400 = 2400,
            BAUDRATE_4800 = 4800,
            BAUDRATE_9600 = 9600,
            BAUDRATE_115200 = 115200,
        };

        enum SerialJurisdiction_E
        {
            JURISDICTION_NONE = 0,
            JURISDICTION_ORD = 1,
            JURISDICTION_OWR = 2,
            JURISDICTION_RDWR = 3,
        };

        enum SerialReadStatus_E
        {
            READ_OK,
            READ_INTERRUPT,
            READ_FAIL,
        };

        typedef struct _serial_cfg_t_
        {
            const char *devpath;
            int bits;  // 8
            int event; // N
            int stopb; // 1
            SerialJurisdiction_E rdwr;  // 0
            SerialBaudrate_E baudrate;
        }SerialCfg_T;

        class serial : public communicer
        {
        public:
            serial(const SerialCfg_T& cfg) : communicer(), m_bopen(false), m_s32fd(0),m_recvlen(0),m_stserialcfg(cfg)
            {
                memset(m_szbuf, 0 ,domemaxrecvlen1);
                memset(m_recvbuf, 0 ,domemaxrecvlen128);
            }
            ~serial()
            {
                close();
            }
        public:
            int open();
            int close();
            int send(const void *pbuf, const unsigned int buflen);
            int receive(void *pbuf, unsigned int buflen);
            int getfd() const {return m_s32fd;}
            static void setBaudRate(int fd, int speed);
        private:
            bool openPort();
            bool setPortopt();
            bool chkSerialCfg(const SerialCfg_T& stDomeSerialCfg);
            inline bool isWriteOK();
            inline bool isReadOK();
        private:
            bool            m_bopen;
            int             m_s32fd;
            int             m_recvlen;
            char            m_szbuf[domemaxrecvlen1];
            unsigned char   m_recvbuf[domemaxrecvlen128];
            std::mutex      m_writelock;
            std::mutex      m_readlock;
            SerialCfg_T     m_stserialcfg;
        };

    };

    namespace upgradepack
    {
        const static unsigned short stm_crc_table[256] = {
            0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
            0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
            0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
            0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
            0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
            0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
            0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
            0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
            0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
            0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
            0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
            0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
            0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
            0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
            0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
            0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
            0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
            0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
            0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
            0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
            0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
            0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
            0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
            0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
            0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
            0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
            0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
            0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
            0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
            0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
            0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
            0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0,
        };


        struct upGradepack
        {
            vector<unsigned char> mainMsgToStm;
            int sum_ret;
            int crc_ret;
            int che_ret;

            upGradepack(int packetsLen):mainMsgToStm(STM_MAX_DATA, 0),sum_ret(0)
            {
                mainMsgToStm[0] = 0xFF;
                mainMsgToStm[1] = 0xFE;
                mainMsgToStm[2] = 0x00;
                mainMsgToStm[3] = mcu_dcmd_mcu_upgrad;
                mainMsgToStm[4] = GetLowByte(packetsLen);
                mainMsgToStm[5] = GetHighByte(packetsLen);
            }

            const vector<unsigned char> &getpack();
            unsigned short CheckSumHighOrder(const unsigned char *buff, int size, bool InStartFlag);
            int GetLowByte(int len);
            int GetHighByte(int len);
            int crc_ccitt(const unsigned char *pu8buf,int uLen);
            void pack(const unsigned char* data, const unsigned int datalen, int curPacket);
        };


    }

    namespace importpack
    {
        struct imGradepack
        {
            vector<unsigned char> importMainMsgToStm;
            int sum_ret;
            int crc_ret;
            int che_ret;

            imGradepack(int packetsLen):importMainMsgToStm(STM_MAX_DATA, 0),sum_ret(0)
            {
                importMainMsgToStm[0] = 0xFF;
                importMainMsgToStm[1] = 0xFE;
                importMainMsgToStm[2] = 0x00;
                importMainMsgToStm[3] = mcu_dcmd_parameter_import;
                importMainMsgToStm[4] = GetLowByte(packetsLen);
                importMainMsgToStm[5] = GetHighByte(packetsLen);
            }

            const vector<unsigned char> &getpack();
            unsigned short CheckSumHighOrder(const unsigned char *buff, int size, bool InStartFlag);
            int GetLowByte(int len);
            int GetHighByte(int len);
            int crc_ccitt(const unsigned char *pu8buf,int uLen);
            void pack(const unsigned char* data, const unsigned int datalen, int curPacket);
        };
    }


    namespace pelcopack
    {
        // typedef enum
        // {
        //     arg_pos_none = 0,
        //     arg_pos_4 = 4,
        //     arg_pos_5 = 5,
        // }codeargpos;

        // typedef enum
        // {
        //     mcu_dcmd_up = 0x08,
        //     mcu_dcmd_down = 0x10,
        //     mcu_dcmd_left = 0x04,
        //     mcu_dcmd_right = 0x02,
        //     mcu_dcmd_leftup = 0x0c,
        //     mcu_dcmd_leftdown = 0x14,
        //     mcu_dcmd_rightup = 0x0a,
        //     mcu_dcmd_rightdown = 0x12,
        //     mcu_dcmd_stop = 0x00,
        //     mcu_dcmd_iris_open = 0x02,
        //     mcu_dcmd_iris_close = 0x04,
        //     mcu_dcmd_zoom_in = 0x20,
        //     mcu_dcmd_zoom_out = 0x40,
        //     mcu_dcmd_focus_near = 0x01,
        //     mcu_dcmd_focus_far = 0x80,
        //     mcu_dcmd_preset_delete = 0x05,
        //     mcu_dcmd_preset_set = 0x03,
        //     mcu_dcmd_cruise = 0x61,
        //     mcu_dcmd_clearpreset = 0x05,
        //     mcu_dcmd_start_record_pattern0 = 0x1f,
        //     mcu_dcmd_run_pattern = 0x23,
        //     mcu_dcmd_tour_add_preset = 0x33,
        //     mcu_dcmd_autopan_start = 0x04,
        //     mcu_dcmd_load_default_data = 0xfd,
        //     mcu_dcmd_irled = 0xe3,
        //     mcu_dcmd_irledtype = 0xe4,
        //     mcu_dcmd_fw_info_req = 0xe1,
        //     mcu_dcmd_tour_delete = 0x35,
        //     mcu_dcmd_tour_start = 0x31,
        //     mcu_dcmd_preset_go = 0x07,
        //     mcu_dcmd_watch_point_set = 0x5b,
        //     mcu_dcmd_line_scan_set_a = 0x11,
        //     mcu_dcmd_line_scan_set_b = 0x13,
        //     mcu_dcmd_line_scan_start = 0x1b,
        //     mcu_dcmd_pattern_record_start = 0x1f,
        //     mcu_dcmd_pattern_record_stop = 0x21,
        //     mcu_dcmd_pattern_start = 0x23,
        //     mcu_dcmd_ircut_mode = 0xe7,
        //     mcu_dcmd_reset = 0xf1,
        //     mcu_dcmd_belts_times_clear = 0xf3,
        //     mcu_dcmd_lens_type = 0xec,
        // }mcucodecmd;

        // typedef struct _pelco_cmd_parm_t_
        // {
        //     mcucodecmd maincode;
        //     std::tuple<codeargpos, codeargpos> argpos;/*arg1,,,,arg2*/
        // } PelcoCmdParm_T;


        // const static unordered_map<DOME_OPERA_CTRL_CMD_E, PelcoCmdParm_T, std::hash<int>> argmap =
        // {
        //     {std::make_pair(DOME_OPERA_PTZCTR_UP, PelcoCmdParm_T{mcu_dcmd_up, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_DOWN, PelcoCmdParm_T{mcu_dcmd_down, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_LEFT, PelcoCmdParm_T{mcu_dcmd_left, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_RIGHT, PelcoCmdParm_T{mcu_dcmd_right, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_LEFTUP, PelcoCmdParm_T{mcu_dcmd_leftup, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_LEFTDOWN, PelcoCmdParm_T{mcu_dcmd_leftdown, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_RIGHTUP, PelcoCmdParm_T{mcu_dcmd_rightup, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_RIGHTDOWN, PelcoCmdParm_T{mcu_dcmd_rightdown, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_STOP, PelcoCmdParm_T{mcu_dcmd_stop, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},


        //     {std::make_pair(DOME_OPERA_PTZCTR_IRIS_OPEN, PelcoCmdParm_T{mcu_dcmd_iris_open, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_IRIS_CLOSE, PelcoCmdParm_T{mcu_dcmd_iris_close, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_ZOOM_IN, PelcoCmdParm_T{mcu_dcmd_zoom_in, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_ZOOM_OUT, PelcoCmdParm_T{mcu_dcmd_zoom_out, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_FOCUS_NEAR, PelcoCmdParm_T{mcu_dcmd_focus_near, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_FOCUS_FAR, PelcoCmdParm_T{mcu_dcmd_focus_far, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},


        //     {std::make_pair(DOME_OPERA_PTZCTR_PRESET_DELETE, PelcoCmdParm_T{mcu_dcmd_preset_delete, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_PRESET_SET, PelcoCmdParm_T{mcu_dcmd_preset_set, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     //{std::make_pair(DOME_OPERA_PTZCTR_RECALL, PelcoCmdParm_T{mcu_dcmd_zoom_in, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_CRUISE, PelcoCmdParm_T{mcu_dcmd_cruise, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_CLEARPRESET, PelcoCmdParm_T{mcu_dcmd_clearpreset, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_START_RECORD_PATTERN0, PelcoCmdParm_T{mcu_dcmd_start_record_pattern0, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},



        //     {std::make_pair(DOME_OPERA_PTZCTR_RUN_PATTERN, PelcoCmdParm_T{mcu_dcmd_run_pattern, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_TOUR_ADD_PRESET, PelcoCmdParm_T{mcu_dcmd_tour_add_preset, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START, PelcoCmdParm_T{mcu_dcmd_autopan_start, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA, PelcoCmdParm_T{mcu_dcmd_load_default_data, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_IRLED, PelcoCmdParm_T{mcu_dcmd_irled, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_IRLEDTYPE, PelcoCmdParm_T{mcu_dcmd_irledtype, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},


        //     {std::make_pair(DOME_OPERA_PTZCTR_FW_INFO_REQ, PelcoCmdParm_T{mcu_dcmd_fw_info_req, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_TOUR_DELETE, PelcoCmdParm_T{mcu_dcmd_tour_delete, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_TOUR_START, PelcoCmdParm_T{mcu_dcmd_tour_start, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_PRESET_GO, PelcoCmdParm_T{mcu_dcmd_preset_go, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_WATCH_POINT_SET, PelcoCmdParm_T{mcu_dcmd_watch_point_set, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_SET_A, PelcoCmdParm_T{mcu_dcmd_line_scan_set_a, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},


        //     {std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_SET_B, PelcoCmdParm_T{mcu_dcmd_line_scan_set_b, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_START, PelcoCmdParm_T{mcu_dcmd_line_scan_start, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_PATTERN_RECORD_START, PelcoCmdParm_T{mcu_dcmd_pattern_record_start, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP, PelcoCmdParm_T{mcu_dcmd_pattern_record_stop, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_PATTERN_START, PelcoCmdParm_T{mcu_dcmd_pattern_start, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_IRCUT_MODE, PelcoCmdParm_T{mcu_dcmd_ircut_mode, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},

        //     {std::make_pair(DOME_OPERA_PTZCTR_RESET, PelcoCmdParm_T{mcu_dcmd_reset, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)})},
        //     {std::make_pair(DOME_OPERA_PTZCTR_BELTS_TIMES_CLEAR, PelcoCmdParm_T{mcu_dcmd_belts_times_clear, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)})},/*0x01,0x01*/
        //     {std::make_pair(DOME_OPERA_PTZCTR_LENS_TYPE, PelcoCmdParm_T{mcu_dcmd_lens_type, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)})},
        // };

        struct PelcoCmd
        {
            bool            islegal;
            vector<char>    ctrlCode;
            PelcoCmd(char domeID, int len):islegal(true),ctrlCode(len, 0)
            {
                ctrlCode[0] = 0xff;
                ctrlCode[1] = domeID;
            }
            const vector<char> &getcode()const;
            const bool& islegalcode()const;
            void serialize(DOME_OPERA_CTRL_CMD_E ControlType, int arg1, int arg2);
            void serialize(DOME_OPERA_CTRL_CMD_E ControlType, int argX1, int argY1, int argX2, int argY2);
            void checksum();
        };

    };

    namespace viscapack
    {
         
        
        enum mcumoduleaddr
        {
            mcumoduleaddr_unknow_no_0x00 = 0x00,
            mcumoduleaddr_constvar_no_0x81 = 0x81, 
        };

        
        enum mcuupcode
        {
            mcuup_unknow_no_0 = 0,
            mcuup_command_no_1 = 1, 
            mcuup_inquiry_no_9 = 9, 
            mcuup_export_no_5 = 5, 
        };

        
        enum mcudevicefg
        {
            device_noknow_fg_0 = 0,
            device_ptzcamera1_fg_4 = 4, //PTZ_CAMERA1
        };

        enum viscacmdfg
        {
            viscacmd_n,
            viscacmd_p,
            viscacmd_d,
        };

        
        enum
        {
            MCUREP_ICR_CMD = 0x01,            
            MCUREP_ZOOM_CMD = 0x07,           
            MCUREP_FOCUS_CMD = 0x08,          
            MCUREP_ONE_PUSH_FOCUS = 0x18,     
            MCUREP_AUTO_FOCUS_CMD = 0x38,     
            MCUREP_ZOOM_DIR_CMD = 0x47,       
            MCUREP_FOCUS_DIR_CMD = 0x48,      
            MCUREP_AUTO_ICR_CMD = 0x51,       
            MCUREP_FIRMWARE_VERSION = 0x3A,   
            MCUREP_POS_RAD = 0x79,            
            MCUREP_UPGRADE_STATE = 0x3B,      
            MCUREP_REPORT_CRUISE_TIME = 0x3C, 
            MCUREP_FREEZE_CMD = 0x62,
            MCUREP_TYPE_LENS_DOME = 0x70,
            MCUREP_TYPE_LED_DOME = 0x71,
            MCUREP_PRESET_STATUS_DOME = 0x72,  
            MCUREP_PARAMETER_EXPORT = 0x74,  

        };

        typedef McuVisca2DomeManageArg_T cmdarg;

        struct ViscaCmd
        {
            int             cmdtype;
            bool            islegal;
            vector<char>    ctrlCode;
            ViscaCmd(char domeID, int len):cmdtype(viscacmd_p),islegal(false),ctrlCode(len, 0)
            {
                if(ctrlCode.size() == 7)
                {
                    ctrlCode[0] = 0x90;
                    ctrlCode[1] = 0x50;
                    ctrlCode[6] = 0xff;
                }
                else if(ctrlCode.size() == 4)
                {

                }
            }

            ViscaCmd(const vector<char>& cmd):cmdtype(viscacmd_d),islegal(false),ctrlCode(cmd)
            {
                if(!ctrlCode.empty() && ctrlCode[0] == mcumoduleaddr_constvar_no_0x81 && ctrlCode[2] == device_ptzcamera1_fg_4 && ctrlCode[1] != mcuup_export_no_5)
                {
                    if(ctrlCode[1] == mcuup_command_no_1 ||ctrlCode[1] == mcuup_inquiry_no_9)
                    {
                        islegal = true;
                    }
                }
                else if(!ctrlCode.empty() && ctrlCode[0] == mcumoduleaddr_constvar_no_0x81 && ctrlCode[1] == mcuup_export_no_5)
                {
                    islegal = true;
                }

            }
            const vector<char> &getcode() const;
            const bool& islegalcode() const;
            void serialize(DOME_OPERA_CTRL_CMD_E ControlType, int arg1);
            void deserialization(cmdarg& parseContent);
        };

    };

    namespace detail
    {
        class upgradeProtocol
        {
        public:
            upgradeProtocol(const std::shared_ptr<communicer>& sender):m_sender(sender)
            {}
            ~upgradeProtocol()
            {}
        public:
            int upgradeStmImpl(const char *pUpgradePackdata, int s32UpgradePackdataLen);
        private:
            std::shared_ptr<communicer> m_sender;
        };

        class importProtocol
        {
        public:
            importProtocol(const std::shared_ptr<communicer>& sender):m_sender(sender)
            {}
            ~importProtocol()
            {}
        public:
            int importStmImpl(const char *pImportPackdata, int s32ImportPackdataLen);
        private:
            std::shared_ptr<communicer> m_sender;
        };

        class pelcoProtocol
        {
        public:
            pelcoProtocol(char domeID, const std::shared_ptr<communicer>& sender):m_id(domeID),m_sender(sender)
            {}
            ~pelcoProtocol()
            {}
        public:
            void sendeMgs(const vector<int>& cmdwitharg);
        private:
            void parseMsg();
            std::shared_ptr<pelcopack::PelcoCmd> packMgs(const vector<int>& cmdwitharg);
        private:
            char                        m_id;
            std::shared_ptr<communicer> m_sender;
        };

        class viscaProtocol
        {
        public:
            viscaProtocol(char domeID, const std::shared_ptr<communicer>& sender, const std::shared_ptr<communicer>& reader, std::function<void(const void* addr, const size_t& size)> callback):m_id(domeID),m_brun(false),m_sender(sender),m_reader(reader),m_updatafunc(callback)
            {}
            ~viscaProtocol()
            {}
        public:
            std::shared_ptr<viscapack::ViscaCmd> packMgs(const vector<int>& cmdwitharg);
            void sendeMgs(const vector<int>& cmdwitharg);
            void startRecv();
            void stopRecv();
        private:
            void printfcode(const vector<char>& pcode);
            void parseMsg(const vector<char>& code);
            static void protocolProcess(void *param);
            void viscaRecvCmdFromMcuTask();
        private:
            char                            m_id;
            bool                            m_brun;
            std::shared_ptr<communicer>     m_sender;
            std::shared_ptr<communicer>     m_reader;
            std::shared_ptr<std::thread>    m_Thread;

            std::function<void(const void* addr, const size_t& size)>  m_updatafunc;
        };

    };
};


typedef mcuprotocol::detail::upgradeProtocol    UpgradeProtocol;
typedef mcuprotocol::detail::importProtocol     ImportProtocol;
typedef mcuprotocol::detail::pelcoProtocol      PelcoProtocol;
typedef mcuprotocol::detail::viscaProtocol      ViscaProtocol;
// typedef mcuprotocol::serialtocol Serialtocol;

namespace Viscapack = mcuprotocol::viscapack;
namespace Serialtocol = mcuprotocol::serialtocol;

class McuProtocolHandle : public protocolhandle
{
public:
    explicit McuProtocolHandle():protocolhandle()
    {
        m_ptrVisca.reset();
        m_ptrPelco.reset();
        m_ptrUpgrader.reset();
        m_ptrimport.reset();
    }
    ~McuProtocolHandle()
    {}
public:
    void init(const DomeSerialCfg_T& stDomeSerialCfg);
    void start();
    void recvCmd(const void* addr, const size_t& size);
    void sendCodeToMcu(const vector<int>& code);
    void repCodeToMcu(const vector<int>& code);
    int  upgradeStm(const char *pUpgradePackdata, int s32UpgradePackdataLen);
    int  importStm(const char *pImportPackdata, int s32ImportPackdataLen);
private:
    void initSerial(const DomeSerialCfg_T& stDomeSerialCfg);
private:
    std::shared_ptr<ViscaProtocol>      m_ptrVisca{};
    std::shared_ptr<PelcoProtocol>      m_ptrPelco{};
    std::shared_ptr<UpgradeProtocol>    m_ptrUpgrader{};
    std::shared_ptr<ImportProtocol>     m_ptrimport{};
};


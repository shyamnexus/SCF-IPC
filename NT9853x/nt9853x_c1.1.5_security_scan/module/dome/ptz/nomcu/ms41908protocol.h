#pragma once

#include "ptz_protocol.h"
#include "ms41908_ptzopera.h"

namespace ms41908protocol
{
        
    enum ms41908upcode
    {
        ms41908upcodeup_unknow_no_0 = 0,
        ms41908upcodeup_command_no_1 = 1, 
        ms41908upcodeup_command_no_2 = 2, 
    };

    namespace detail
    {
        class ctrMS41908Protocol
        {
        public:
            ctrMS41908Protocol():m_binit(false)
            {}
            ~ctrMS41908Protocol()
            {}
        public:
            int initMS41908Protocol(int Pan4type, bool isvail, int returnHPos, int returnVPos);
            void handleRecvCmd(const vector<int>& cmd);
            void handlesendCmd(MS41908_CODEACT_E cmd, MS41908_CMD_REP_ARG_T& arg);
        private:
            bool m_binit;
            //std::shared_ptr<Ms41908Opera> m_ptzMS41908er;
        };
    }
}

typedef ms41908protocol::detail::ctrMS41908Protocol MS41908Protocol;

class Ms41908ProtocolHandle : public protocolhandle
{
public:
    Ms41908ProtocolHandle():protocolhandle()
    {
        m_ptrMS41908.reset();
    }
    ~Ms41908ProtocolHandle()
    {}
public:
    void init(int Pan4type, bool isvail, int returnHPos, int returnVPos)
    {
        if(!m_binit)
        {
            m_ptrMS41908 = make_shared<MS41908Protocol>();
            m_ptrMS41908->initMS41908Protocol(Pan4type, isvail, returnHPos, returnVPos);
            m_binit = true;
        }
    }

    void start(){;}
    void recvCmd(const void* addr, const size_t& size){;}
    void sendCodeToMcu(const vector<int>& code)
    {
        m_ptrMS41908->handleRecvCmd(code);
    }
    void repCodeToMcu(const vector<int>& code)
    {
        ;
    }

    int  upgradeStm(const char *pUpgradePackdata, int s32UpgradePackdataLen){return 0;}
    int  importStm(const char *pImportPackdata, int s32ImportPackdataLen){return 0;}
    
private:
    std::shared_ptr<MS41908Protocol>        m_ptrMS41908;
};



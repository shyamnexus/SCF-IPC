#ifndef __COLLECT_VOICE_H__
#define __COLLECT_VOICE_H__
#if defined(_SUPPORT_COLLECTVOICE_)

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <string.h>
#include <vector>
#include <iostream>
#include <fstream>
#include <pthread.h>
#include <mutex>
#include <map>
#include <string.h>
#include "sgglobal.h"
#include "timerpool.h"
#include "commondebug.h"

#include <boost/enable_shared_from_this.hpp>

#include <malloc.h>
#include "sglist.h"
#include "sgvector.h"
#include <hl/mutex.h>
#include <rs_buffer/rs_buffer.h>
#include "rs_securec.h"

#define CVOICE_PATH "/tmp/voice.pcm"
#define CVOICE_ENCODE_SIZE 7*1024*1024

class Collect_voice : boost::enable_shared_from_this<Collect_voice>
{
public:
    Collect_voice();
    ~Collect_voice();

	static Collect_voice* Instance() {static Collect_voice s_obj; return &s_obj;}
	int creatreader();

	int StartCollect();         
	int CreateCollect();
	int StopCollect();          



	rs_buffer::shared_buffer GetData()
	{
		if(!_isSucc)
		{
			return rs_buffer::shared_buffer();
		}
		
		rs_buffer::shared_buffer sb = _wbuf;
		return sb;
	}

	unsigned int GetIsSucc() {return _isSucc;}
	RS_S32 read_file(const char* path, char* data, unsigned int dataLen);
	char m_filename[128];
	bool m_State;
	
private:

	void readViDataCb(const rs_buffer::weak_buffer& wb);
	int Writefile(const rs_buffer::weak_buffer& wb);

	//FILE* m_voiceFile;
	bool m_HasReader;
	unsigned char _isSucc;
	hl::json::document doc;
	rs_buffer::asyn_read _mViReader;
	rs_buffer::weak_buffer _wbuf;

};


#endif
#endif

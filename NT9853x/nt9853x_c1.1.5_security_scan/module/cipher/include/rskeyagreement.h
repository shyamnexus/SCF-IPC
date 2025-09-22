#pragma once
#include "commonfunc.h"
#include <map>
#include <memory>

using namespace std;
#define PBK_ITER 100086
class RSKeyAgreenment;
typedef shared_ptr<RSKeyAgreenment> ShardKeyAgreen;
class RSKeyAgreenment
{
public:
    RSKeyAgreenment();
    ~RSKeyAgreenment() {}
    static ShardKeyAgreen instance();
    void request_key(const RS_S32 &type, RS_S32 &suquece, string &outkey);
    bool auth(const RS_S32 &suquece, const string &enc_key, const RS_S32 &user_id);
    bool translate(const string &peer_key, const RS_S32 &suquece, const string &in_str, string &out_str);
	bool encrypt(const string &peer_key, string &self_key, const string &in_str, string &out_str);
	bool recoverauth(const RS_S32 &suquece, const string &enc_key, const RS_S32 &user_id,const RS_S32 &index);	
	bool pbkEncrypt(const string &pwd, const string &key, const int iter, string &cipher);
private:
    void init();
    void rand_key_produces(string &innerkey, string &outerkey);

    map<RS_S32, string> m_keyMap;
    RS_S32 m_sequece;    
    CMutLock m_lock;

    static ShardKeyAgreen m_spSelf;
};

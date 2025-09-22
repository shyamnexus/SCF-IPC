#include "rskeyagreement.h"
#include <sl/crypto/exchange.h>
#include <openssl/rand.h>
#include <sl/crypto/aes_gcm.h>
#include "commondebug.h"
#include "sgmap.h"
#include "json_param_manage.h"
#include "usermanage.h"

#define MAX_KEY_COUNT 50
ShardKeyAgreen RSKeyAgreenment::m_spSelf;

static sl::crypto::exchange g_exchange;

RSKeyAgreenment::RSKeyAgreenment() : m_sequece(0)
{
    init();
}

void RSKeyAgreenment::init()
{
    m_keyMap.clear();

    if (g_exchange.gen(sl::crypto::exchange::X25519))
    {
        string x_pubkey;

        if (g_exchange.get_raw_public_key(x_pubkey, true))
        {
            m_keyMap[m_sequece++] = x_pubkey;
        }
    }
}

ShardKeyAgreen RSKeyAgreenment::instance()
{
    if (!m_spSelf)
    {
        m_spSelf = make_shared<RSKeyAgreenment>();
    }

    return m_spSelf;
}

void RSKeyAgreenment::request_key(const RS_S32 &type, RS_S32 &suquece, string &outkey)
{
    string inner_key;
    suquece = -1;
    outkey.clear();

    if (m_keyMap.size() > MAX_KEY_COUNT)
    {
        return;
    }

    CObjectLock lock(&m_lock);

    if (type == 0)
    {
        rand_key_produces(inner_key, outkey);
        suquece = m_sequece;
        m_keyMap[suquece] = inner_key;
        m_sequece = (m_sequece + 1 > 1000000) ? 0 : m_sequece + 1;
    }
    else
    {
        auto iter = m_keyMap.find(0);

        if (iter == m_keyMap.end())
        {
            string x_pubkey;

            if (g_exchange.get_raw_public_key(x_pubkey, true))
            {
                m_keyMap[0] = x_pubkey;
            }
            else
            {
                return;
            }
        }
        else
        {
            suquece = iter->first;
            outkey = iter->second;
        }
    }

    if (outkey.empty())
    {
        return;
    }
}

bool RSKeyAgreenment::pbkEncrypt(const string &pwd, const string &key, const int iter, string &cipher)
{
    vector<char> pbk_data(32, 0);
    vector<char> byte_key(32, 0);

    if (1 != PKCS5_PBKDF2_HMAC(pwd.c_str(), pwd.size(), (const unsigned char *)key.c_str(), 32,
                               iter, EVP_sha256(), pbk_data.size(), (unsigned char *)pbk_data.data()))
    {
        CDEBUG(DBG_COLOR_RED, "PKCS5_PBKDF2_HMAC error!\n");
        return false;
    }

    if (!sl::crypto::base64::encode(pbk_data.data(), pbk_data.size(), cipher))
    {
        CDEBUG(DBG_COLOR_RED, "encode error!\n");
        return false;
    }

    return true;
}


bool RSKeyAgreenment::auth(const RS_S32 &suquece, const string &enc_key, const RS_S32 &user_id)
{
    if (user_id < 0 || user_id > MAX_USER_NUM)
    {
        return false;
    }

    bool bRet = false;
    vector<char> pbk_data(32, 0);
    vector<char> byte_key(32, 0);
    string key, out_enc_key;

    // const IpcSysJsonPara::UserParam_t* pstUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
    const IpcSysJsonPara::UserParam_t *pstUserParam = NULL;
    GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
    {
        CObjectLock lock(&m_lock);
        auto iter = m_keyMap.find(suquece);

        if (iter == m_keyMap.end())
        {
            return false;
        }

        key = iter->second;
        if (suquece != 0)
        {
            m_keyMap.erase(iter);
        }
    }

    if (!sl::crypto::base64::decode(key, byte_key))
    {
        return false;
    }

	if(user_id == MAX_USER_NUM)
	{
		 if(1 != PKCS5_PBKDF2_HMAC(UserManage::instance()->m_pRootParam.Password, strlen(UserManage::instance()->m_pRootParam.Password),
	                   (const unsigned char *)byte_key.data(), 32,
	                   PBK_ITER, EVP_sha256(),
	                   pbk_data.size(), (unsigned char *)pbk_data.data()))
	    {
	        DEBUG("PKCS5_PBKDF2_HMAC error!\n");
	        return false;
	    }
	}
	else
	{
	    if(1 != PKCS5_PBKDF2_HMAC(pstUserParam[user_id].Password, strlen(pstUserParam[user_id].Password),
	                   (const unsigned char *)byte_key.data(), 32,
	                   PBK_ITER, EVP_sha256(),
	                   pbk_data.size(), (unsigned char *)pbk_data.data()))
	    {
	        DEBUG("PKCS5_PBKDF2_HMAC error!\n");
	        return false;
	    }
	}

    if (!sl::crypto::base64::encode(pbk_data.data(), pbk_data.size(), out_enc_key))
    {
        return false;
    }

    if (enc_key == out_enc_key)
        bRet = true;

    return bRet;
}

bool RSKeyAgreenment::translate(const string &peer_key, const RS_S32 &suquece, const string &in_str, string &out_str)
{
    if (0 != suquece)
    {
        return false;
    }

    out_str.clear();

    string key, iv;
    if (!g_exchange.derive_key_iv(peer_key, key, iv))
    {
        CDEBUG(DBG_COLOR_RED, "derive_key_iv error!");
        return false;
    }

    if (!sl::crypto::aes_gcm::decrypt(key, in_str, out_str))
    {
        return false;
    }

    return true;
}

bool RSKeyAgreenment::encrypt(const string &peer_key, string &self_key, const string &in_str, string &out_str)
{
    out_str.clear();
    self_key.clear();
    self_key = m_keyMap[0];

    string key, iv;
    if (!g_exchange.derive_key_iv(peer_key, key, iv))
    {
        CDEBUG(DBG_COLOR_RED, "derive_key_iv error!");
        return false;
    }

    if (!sl::crypto::aes_gcm::encrypt(sl::crypto::aes_gcm::BIT_256, key, iv, in_str, out_str, true))
    {
        CDEBUG(DBG_COLOR_RED, "encrypt error!");
        return false;
    }

    return true;
}

bool RSKeyAgreenment::recoverauth(const RS_S32 &suquece, const string &enc_key, const RS_S32 &user_id, const RS_S32 &index)
{
    if (user_id < 0 || user_id > 3)
    {
        return false;
    }

    bool bRet = false;
    vector<char> pbk_data(32, 0);
    vector<char> byte_key(32, 0);
    string key, out_enc_key, str;
    SGMap<unsigned int, string> mapAnswer;

    IpcSysJsonPara::RecoverPwd_Param_t RecoverPwdParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, RecoverPwdParam);

    for (unsigned int i = 0; i < 3; ++i)
    {
        str = RecoverPwdParam._answer[i];
        mapAnswer.insert(i, str);
    }

    {
        CObjectLock lock(&m_lock);
        auto iter = m_keyMap.find(suquece);

        if (iter == m_keyMap.end())
        {
            return false;
        }

        key = iter->second;
        if (index >= 3)
            m_keyMap.erase(iter);
    }

    if (!sl::crypto::base64::decode(key, byte_key))
    {
        return false;
    }

    if (1 != PKCS5_PBKDF2_HMAC(mapAnswer[index].c_str(), strlen(mapAnswer[index].c_str()),
                               (const unsigned char *)byte_key.data(), 32,
                               PBK_ITER, EVP_sha256(),
                               pbk_data.size(), (unsigned char *)pbk_data.data()))
    {
        CDEBUG(DBG_COLOR_RED, "PKCS5_PBKDF2_HMAC error!");
        return false;
    }

    if (!sl::crypto::base64::encode(pbk_data.data(), pbk_data.size(), out_enc_key))
    {
        return false;
    }

    if (enc_key == out_enc_key)
    {
        bRet = true;
    }

    return bRet;
}

void RSKeyAgreenment::rand_key_produces(string &innerkey, string &outerkey)
{
    vector<RS_S8> tmpBuf(32, 0);
    RAND_bytes((RS_U8 *)tmpBuf.data(), 32);

    if (!sl::crypto::base64::encode(tmpBuf.data(), tmpBuf.size(), innerkey))
    {
        return;
    }

    outerkey.assign(innerkey); 
}

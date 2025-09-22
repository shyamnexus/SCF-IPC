#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/transform_width.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/pool/pool_alloc.hpp>
#include <boost/typeof/typeof.hpp>
#include <hl/smart_buffer.h>
#include <hl/json.h>
#include <openssl/x509.h>
#include <openssl/evp.h>
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
#include "opteemanage.h"
#endif
namespace __burn_verify_detail
{
	inline hl::shared_buffer  Base64Decode(const void *input, size_t size)
	{
		if (!input || size % 4 != 0)
			return hl::shared_buffer();

		typedef boost::archive::iterators::transform_width<boost::archive::iterators::binary_from_base64\
			<const unsigned char *>, 8, 6> Base64DecodeIter;

		size_t buf_size = size / 4 * 3;
		char *p;
		const unsigned char *input_end = (const unsigned char *)input + size;
		char *buf = (char *)malloc(buf_size);
		boost::shared_ptr<void> ret(buf, &free, boost::fast_pool_allocator<void>());

		try
		{
			p = std::copy(Base64DecodeIter(input),
				Base64DecodeIter(input_end),
				buf);
		}
		catch (...)
		{
			return hl::shared_buffer();
		}

		size_t real_size = p - buf;
		real_size -= *(input_end - 1) == '=';
		real_size -= *(input_end - 2) == '=';

		return hl::shared_buffer(ret, real_size);
	}

	inline bool VerifySignature(const std::string &message, const boost::string_view &sig_buf, boost::string_view & pubkey)
	{
		char *pRawData;
		unsigned int burnkeysize;
		const char *pOpteRawData = OpteeManage::Instance()->GetRawDataPtr(OpteeManage::BURN_VERIFY_KEY_E, &burnkeysize);
		size_t pRawData_size = strlen(pOpteRawData);
		bool iswrite = false;
		hl::shared_buffer decodePubKey;
		if(pRawData_size == 0 || pRawData_size > burnkeysize)
		{
			printf("pRawData is empty or size is error \n");
			if(pubkey.empty())
			{
				printf("pubkey is empty \n");
				return false;
			}
			else
			{
				//base64 decode pubkey
				decodePubKey = Base64Decode(pubkey.data(), pubkey.size());
				if(decodePubKey.data() == nullptr)
				{
					printf("decodePubKey is empty \n");
					return false;
				}
				pRawData = (char *)decodePubKey.data();
				pRawData_size = decodePubKey.size();
				iswrite = true;
			}
		}
		else
		{
			if(!pubkey.empty())
			{
				printf("pubkey not empty \n");
				return false;
			}
			decodePubKey = Base64Decode(pOpteRawData, pRawData_size);
			pRawData = (char *)decodePubKey.data();
			pRawData_size = decodePubKey.size();
		}
		unsigned char digest[EVP_MAX_MD_SIZE];
		unsigned int digest_len = 0;

		hl::shared_buffer signature;
		signature = Base64Decode(sig_buf.data(), sig_buf.size());

		EC_KEY *ec = NULL;
		d2i_EC_PUBKEY(&ec, (const unsigned char**)&pRawData, (long)pRawData_size);
		if (!ec)
		{
            printf("d2i_EC_PUBKEY fail \n");
			return false;
		}

		boost::shared_ptr<EC_KEY> ec_key(ec, EC_KEY_free);
		boost::shared_ptr<EVP_MD_CTX> md_ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);

        if (1 != EVP_DigestInit(md_ctx.get(), EVP_sha256()))
		{
			printf("EVP_digest fail \n");
			return false;
		}
        if (1 != EVP_DigestUpdate(md_ctx.get(), (const void *)message.data(), message.size()))
		{
			printf("EVP_DigestUpdate fail \n");
			return false;
		}
        if (1 != EVP_DigestFinal(md_ctx.get(), digest, &digest_len))
		{
			printf("EVP_DigestFinal fail \n");
			return false;
		}

        if (1 != ECDSA_verify(0, digest, digest_len, (const unsigned char *)signature.data(), (int)signature.size(), ec_key.get()))
		{
			printf("ECDSA_verify fail \n");
			return false;
		}

		if(iswrite)
		{
			//write to optee secure storage
			if(OpteeManage::Instance()->WriteData(OpteeManage::BURN_VERIFY_KEY_E, pubkey.data(), pubkey.size()) == 0)
			{
				printf("OpteeManage::Instance()->WriteRawData fail \n");
				return false;
			}
		}
		return true;
	}

}

inline bool burn_verify(const hl::json::Value &v, const boost::string_view &x_burn_token)
{
	std::vector<boost::string_view> str_vec;
	std::string verify_pubkey;
	boost::string_view verifyPubKey;

	hl::json::Value tas("TranscationID");
	hl::json::Value ord("OrderDeviceID");
	hl::json::Value ver("version");
	hl::json::Value aki("assembly_auth_key_id");
	hl::json::Value apk("assembly_auth_public_key");
	hl::json::Value verify("burn_verify_key");
	hl::json::Value ipcproduct("ipc_product_type");
	hl::json::Value mainboard("mainboard_name");
	hl::json::Value format("video_format");
	hl::json::Value mac("mac");
	hl::json::Value funcflage("UseFuncFlag");
	hl::json::Value sd("SDCardFunc");
	hl::json::Value audioin("AudioInFunc");
	hl::json::Value audioout("AudioOutFunc");
	hl::json::Value af("AFFunc");
	hl::json::Value iris("IRISFunc");
	hl::json::Value box485("Box485Func");
	hl::json::Value ircut("IRCutFunc");
	hl::json::Value pir("PirFunc");
	hl::json::Value photosensor("PhotosensoFunc");
	hl::json::Value df("DFFunc");
	hl::json::Value wifi("WifiFunc");
	hl::json::Value ioout("IOAlarmOutFunc");
	hl::json::Value ioin("IOAlarmInFunc");
	hl::json::Value sensor("SensorTypeFunc");
	hl::json::Value rocker("RockerFunc");
	hl::json::Value lensmode("LensModeFunc");
	hl::json::Value whitelight("WhiteLightFunc");
	hl::json::Value whitelighttype("WhiteLightTypeFunc");
	hl::json::Value warmlight("WarmLightFunc");
	hl::json::Value warmlighttype("WarmLightTypeFunc");
	hl::json::Value warmligh2ttype("WarmLight2TypeFunc");
	hl::json::Value enforcerlight("EnforcerLightFunc");
	hl::json::Value enforcerlighttype("EnforcerLightTypeFunc");
	hl::json::Value led("LEDFunc");
	hl::json::Value led1type("LED1TypeFunc");
	hl::json::Value led2type("LED2TypeFunc");
	hl::json::Value lenfactory("LenFactoryFunc");
	hl::json::Value lentype("LenTypeFunc");
	hl::json::Value rotation_angle("rotation_angle");
	hl::json::Value customercode("customer_code");
	hl::json::Value reset("ReSetButtonFunc");
	

	BOOST_AUTO(obj, v.FindMember("data"));
    if (obj != v.MemberEnd() && obj->value.IsObject())
    {
		for (BOOST_AUTO(i, obj->value.MemberBegin()); i != obj->value.MemberEnd(); i++)
		{
			if (i->name.GetString() != tas && i->name.GetString() != ord &&\
				i->name.GetString() != ver && i->name.GetString() != aki &&\
				i->name.GetString() != apk && i->value.IsString() &&\
				i->name.GetString() != verify && i->name.GetString() != ipcproduct &&\
				i->name.GetString() != mainboard && i->name.GetString() != format &&\
				i->name.GetString() != mac && i->name.GetString() != funcflage &&\
				i->name.GetString() != sd && i->name.GetString() != audioin &&\
				i->name.GetString() != audioout && i->name.GetString() != af &&\
				i->name.GetString() != iris && i->name.GetString() != box485 &&\
				i->name.GetString() != ircut && i->name.GetString() != pir &&\
				i->name.GetString() != photosensor && i->name.GetString() != df &&\
				i->name.GetString() != wifi && i->name.GetString() != ioout &&\
				i->name.GetString() != ioin && i->name.GetString() != sensor &&\
				i->name.GetString() != rocker && i->name.GetString() != lensmode &&\
				i->name.GetString() != whitelight && i->name.GetString() != whitelighttype &&\
				i->name.GetString() != warmlight && i->name.GetString() != warmlighttype &&\
				i->name.GetString() != warmligh2ttype && i->name.GetString() != enforcerlight &&\
				i->name.GetString() != enforcerlighttype && i->name.GetString() != led &&\
				i->name.GetString() != led1type && i->name.GetString() != led2type &&\
				i->name.GetString() != lenfactory && i->name.GetString() != lentype &&\
				i->name.GetString() != rotation_angle && i->name.GetString() != customercode &&\
				i->name.GetString() != reset)
				{
					str_vec.push_back(boost::string_view(i->value.GetString(), i->value.GetStringLength()));
					std::string name = i->name.GetString();
					std::string value = i->value.GetString();
				}
				

			if (i->name.GetString() == verify && i->value.IsString())
			{
				verifyPubKey = boost::string_view(i->value.GetString(), i->value.GetStringLength());
				verify_pubkey = i->value.GetString();
			}
		}
    }

    if (str_vec.empty())
        return true;

    std::sort(str_vec.begin(), str_vec.end());
    std::string message;
    for (unsigned int i = 0; i < str_vec.size(); i++)
	{
		message.append(str_vec[i].data(),str_vec[i].size());
	}
	
	if (message.empty())
	{
		return true;
	}
	
	if (x_burn_token.empty())
    {
        return false;
    }

	return __burn_verify_detail::VerifySignature(message, x_burn_token, verifyPubKey);
}

#include "product_category_manage.h"
#include <fstream>
#include <hl/json.h>
#include "commondebug.h"
#include "commonfunc.h"
#include "rs_securec.h"
#include <hl/crypto/pseudo_rand_bytes.h>
#include <hl/crypto/aes_256_gcm.h>
#include <sstream>

#define CONFIG_RAND_BYTES_LENGTH 62

ProductCategoryManage::ProductCategoryManage()
{
    m_productCategoryInfoMap.clear();
}


std::string ProductCategoryManage::DecryptConfig(const std::string &encrypt_str, const std::string &two_rand_bytes)
{
    if (encrypt_str.size() <= CONFIG_RAND_BYTES_LENGTH || two_rand_bytes.empty())
        return std::string();

    std::string root_key;
    root_key.resize(hl::crypto::aes_256_gcm::e_key_len);
    std::string rand_bytes = encrypt_str.substr(0, CONFIG_RAND_BYTES_LENGTH) + two_rand_bytes;
    hl::crypto::pseudo_rand_bytes(rand_bytes.data(), rand_bytes.size(), (unsigned char *)root_key.data(),
                                  root_key.size());

    std::vector<hl::buffer_view> aad;
    aad.emplace_back(rand_bytes);

    int out_length = hl::crypto::aes_256_gcm::double_decrypt_out_len(encrypt_str.size() - CONFIG_RAND_BYTES_LENGTH);

    std::string out;
    out.resize(out_length);

    if (out_length != hl::crypto::aes_256_gcm::double_decrypt(root_key.data(), root_key.size(),
                                                              encrypt_str.data() + CONFIG_RAND_BYTES_LENGTH, encrypt_str.size() - CONFIG_RAND_BYTES_LENGTH,
                                                              (unsigned char *)out.data(), out_length, aad))
    {
        return std::string();
    }

    return out;
}


std::string ProductCategoryManage::ParseProgramSign()
{
    std::ifstream fs("/mnt/config");
    if (!fs.is_open())
    {
        CDEBUG(DBG_COLOR_RED, "Not found config file.");
        return std::string();
    }

    std::string str;
    while (std::getline(fs, str))
    {
        if (str.empty() || (str[0] == '#'))
        {
            continue;
        }

        std::size_t start_pos, end_pos = str.find_first_of(";");
        if (end_pos == std::string::npos)
        {
            continue;
        }
        if (std::string::npos != str.find("PROGRAM_SIGN="))
        {
            start_pos = strlen("PROGRAM_SIGN=");
            std::string sub_str = str.substr(start_pos, end_pos - start_pos);
            if (sub_str.empty())
            {
                continue;
            }
            return sub_str;
        }
    }
    fs.close();

    CDEBUG(DBG_COLOR_RED, "Not Program Sign!");
    return std::string();
}


bool ProductCategoryManage::ParseProductCategoryConfig()
{
    std::ifstream fs("/mnt/product_category_config");
    if (!fs.is_open())
    {
        CDEBUG(DBG_COLOR_RED, "open /mnt/product_category_config failed!");
        return false;
    }

     
    std::string transfer = ParseProgramSign();
    m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_PROGRAM_SIGN, transfer));

    std::stringstream encrypt_str;
    encrypt_str << fs.rdbuf();
    fs.close();

    
    std::string randBytesStr = transfer.substr(4, 2);
    std::string decrypt_str = DecryptConfig(encrypt_str.str(), randBytesStr);
    if (decrypt_str.empty())
    {
        CDEBUG(DBG_COLOR_RED, "decrypt failed!");
        return false;
    }

    hl::json::document dataDoc;
    if (dataDoc.Parse((char *)decrypt_str.data(), decrypt_str.size()).HasParseError() ||
        !dataDoc.IsObject())
    {
        CDEBUG(DBG_COLOR_RED, "Json parse error!");
        return false;
    }

    
    if (dataDoc.HasMember("product_category") && dataDoc["product_category"].IsString())
    {
        transfer = dataDoc["product_category"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_CATEGORY, transfer));
    }
    
#ifdef _SUPPORT_SECURE_BOOT_
    if (dataDoc.HasMember("secure_boot_upgrade_tag") && dataDoc["secure_boot_upgrade_tag"].IsString())
    {
        transfer = dataDoc["secure_boot_upgrade_tag"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_UPGRADE_TAG, transfer));
    }
#else
    if (dataDoc.HasMember("upgrade_tag") && dataDoc["upgrade_tag"].IsString())
    {
        transfer = dataDoc["upgrade_tag"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_UPGRADE_TAG, transfer));
    }
#endif
    
    if (dataDoc.HasMember("cloud_service_domain_name") && dataDoc["cloud_service_domain_name"].IsString())
    {
        transfer = dataDoc["cloud_service_domain_name"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_Cloud_SERVICE_DOMAIN_NAME, transfer));
    }
    
    if (dataDoc.HasMember("self_developed_p2p_domain_name") && dataDoc["self_developed_p2p_domain_name"].IsString())
    {
        transfer = dataDoc["self_developed_p2p_domain_name"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_SELF_DEVELOPED_P2P_DOAMIN_NAME, transfer));
    }
    
    if (dataDoc.HasMember("old_self_developed_p2p_domain_name") && dataDoc["old_self_developed_p2p_domain_name"].IsString())
    {
        transfer = dataDoc["old_self_developed_p2p_domain_name"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_OLD_SELF_DEVELOPED_P2P_DOAMIN_NAME, transfer));
    }
    
    if (dataDoc.HasMember("push_domain_name") && dataDoc["push_domain_name"].IsString())
    {
        transfer = dataDoc["push_domain_name"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_PUSH_DOMAIN_NAME, transfer));
    }
	
	if(dataDoc.HasMember("old_push_domain_name") && dataDoc["old_push_domain_name"].IsString())
	{
		transfer = dataDoc["old_push_domain_name"].GetString();
		m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_OLD_PUSH_DOMAIN_NAME, transfer));
	}
    
    if (dataDoc.HasMember("hz_vv_p2p_domain") && dataDoc["hz_vv_p2p_domain"].IsString())
    {
        transfer = dataDoc["hz_vv_p2p_domain"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_HZ_VV_P2P_DOAMIN, transfer));
    }
    
    if (dataDoc.HasMember("self_vv_p2p_domain") && dataDoc["self_vv_p2p_domain"].IsString())
    {
        transfer = dataDoc["self_vv_p2p_domain"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_SELF_VV_P2P_DOAMIN, transfer));
    }
    
    if (dataDoc.HasMember("tutk_push_domain") && dataDoc["tutk_push_domain"].IsString())
    {
        transfer = dataDoc["tutk_push_domain"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_TUTK_PUSH_DOMAIN, transfer));
    }
    
    if (dataDoc.HasMember("dropbox_redirect_url") && dataDoc["dropbox_redirect_url"].IsString())
    {
        transfer = dataDoc["dropbox_redirect_url"].GetString();
        m_productCategoryInfoMap.insert(std::pair<ProductCategoryInfo_E, std::string>(PC_DROPBOX_REDRIECT_URL, transfer));
    }
    return true;
}


std::string ProductCategoryManage::GetProductCategoryInfo(ProductCategoryInfo_E type)
{
    auto it_set = m_productCategoryInfoMap.find(type);
    if (it_set != m_productCategoryInfoMap.end())
    {
        return it_set->second;
    }

    return std::string();
}


unsigned int ProductCategoryManage::GetUpgradeTag()
{
    unsigned int upgradeTag = 0;
    char arr[4] = {0};
    std::string tagStr = GetProductCategoryInfo(PC_UPGRADE_TAG);
    if (!tagStr.empty())
    {
        rs_memcpy_s(arr, sizeof(arr), tagStr.c_str(), sizeof(arr));
        upgradeTag = *(unsigned int *)arr;
    }
    return upgradeTag;
}


ProductCategoryState_E ProductCategoryManage::GetProductCategoryState()
{
    std::string prefix = GetCustomerCode(3);
    if (prefix.empty())
    {
        return PC_STATE_UNBURNED;
    }

    
    if (prefix != GetProductCategoryInfo(PC_CATEGORY))
    {
        return PC_STATE_MISMATCHED;
    }
    return PS_STATE_MATCHED;
}


bool ProductCategoryManage::IsSupportCloud()
{
	if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
	{
		return false;
	}
	else
	{
		return true;
	}

}


#pragma once
#include <string>
#include <map>

#define PROGRAM_SIGN_C1 "0xa0c1"
#define PROGRAM_SIGN_C2 "0xa0c2"
#define PROGRAM_SIGN_C3 "0xa0c3"

typedef enum
{			
	PC_CATEGORY, 
	PC_PROGRAM_SIGN,
	PC_UPGRADE_TAG, 
	PC_Cloud_SERVICE_DOMAIN_NAME, 
	PC_SELF_DEVELOPED_P2P_DOAMIN_NAME,
	PC_OLD_SELF_DEVELOPED_P2P_DOAMIN_NAME,
	PC_PUSH_DOMAIN_NAME,
	PC_OLD_PUSH_DOMAIN_NAME,
	PC_HZ_VV_P2P_DOAMIN,
	PC_SELF_VV_P2P_DOAMIN,
	PC_TUTK_PUSH_DOMAIN,
	PC_DROPBOX_REDRIECT_URL,
	PC_MAX
}ProductCategoryInfo_E;

typedef enum
{
	PS_STATE_MATCHED,
	PC_STATE_UNBURNED, 
	PC_STATE_MISMATCHED
}ProductCategoryState_E;

class ProductCategoryManage
{
public:
	static ProductCategoryManage *Instance() { static ProductCategoryManage obj; return &obj; }
	bool ParseProductCategoryConfig();
	std::string GetProductCategoryInfo(ProductCategoryInfo_E type);
	unsigned int GetUpgradeTag();
	bool IsSupportCloud(); 
	ProductCategoryState_E GetProductCategoryState();
private:
	ProductCategoryManage();
	std::string ParseProgramSign();
	std::string DecryptConfig(const std::string& encrypt_str, const std::string& two_rand_bytes);
	std::map<ProductCategoryInfo_E, std::string> m_productCategoryInfoMap;
};

#ifndef _NULLCLOUD_H_
#define _NULLCLOUD_H_
#include "cloudcontroller.h"

class NullCloud : public CloudController
{
public:
	static NullCloud* instance()
	{
		if(sInstance == NULL)
		{
			sInstance = new NullCloud();
		}
		return sInstance;
	}

	bool canUpload() const { return false; }
protected:
	void startImpl() {}
	void stopImpl() {}
	void uploadFile(FILE_TYPE_E, const std::string&, const char*, int) {}
	bool checkUploadEnableImpl() { return false; }
	bool genActivateMessageImpl(char*, int) { return false; }
	bool removeOldFiles() { return true; }
	const char* getCloudTypeName() const { return ""; }
private:
	NullCloud() {}

	static NullCloud* sInstance;
};

#endif // _NULLCLOUD_H_

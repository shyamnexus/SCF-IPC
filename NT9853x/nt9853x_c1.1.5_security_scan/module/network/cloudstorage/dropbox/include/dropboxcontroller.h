#ifndef _DROPBOXCONTROLLER_H_
#define _DROPBOXCONTROLLER_H_
#include "cloudcontroller.h"
class DropboxUploadSession;
class DropboxController : public CloudController
{
public:
	static DropboxController* instance()
	{
		if(sInstance == NULL)
		{
			sInstance = new DropboxController();
		}
		return sInstance;
	}
	bool canUpload() const;

protected:
	void startImpl();
	void stopImpl();
	void uploadFile(FILE_TYPE_E type, const std::string& filename,
                    const char* path, int fileSize);
	bool checkUploadEnableImpl();
	bool genActivateMessageImpl(char *data, int dataLen);
	bool removeOldFiles();
	const char* getCloudTypeName() const;
    ~DropboxController();

private:
	void refreshCloud();
	bool removeFolder(const char* path);
	DropboxController();
    DropboxUploadSession *mSession[FILE_BUTT];
	static DropboxController* sInstance;
	std::string mCode;
};

#endif // _DROPBOXCONTROLLER_H_

#ifndef _GDRIVEDIRCACHE_H_
#define _GDRIVEDIRCACHE_H_
#include <string>
#include "config.h"
#include "cloudcommondefine.h"
#include "driveclient.h"


void splitPath(const std::string& path, std::list<std::string> &list);


bool queryIdOfDir(DriveClient& client, const std::string &path,
				  std::string& id);


class GDriveDirCache
{
public:
	GDriveDirCache(DriveClient& client);
	~GDriveDirCache();
	void clearCache();
	
	std::string syncDir(int ch, FILE_TYPE_E type, const std::string& path);
	
	std::string recreateDir(int ch, FILE_TYPE_E type, const std::string& path);
private:
	bool createDir(int ch, FILE_TYPE_E type);

	struct Dir
	{
		std::string path;
		std::string id;
	};
	Dir mDirCache[MAX_PARA_CHN_NUM][FILE_BUTT];	
	DriveClient& mClient;
	GDrive::Mutex mCacheLock;
};

#endif // _GDRIVEDIRCACHE_H_

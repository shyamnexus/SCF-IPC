#include "cloudpro.h"
#if defined(CLOUDSTORAGEV2)
#include <set>
#include <dirent.h>
#include "cloudcommondefine.h"
#include "rslock.h"
#include "mainthread.h"
#include "systimemanage.h"

extern bool sortFileNameWithoutPrefix(const std::string& a,
									  const std::string& b);
namespace cloudpro_internal {
struct compare
{
	bool operator()(const std::string& left, const std::string& right)
	{
		return sortFileNameWithoutPrefix(left, right);
	}
};
}

CloudPro *CloudPro::mpCloudPro = NULL;
CloudPro::CloudPro():
    mCount(mMaxCnt), mStat(true)
{
    RsMuteLock::RsObjLock lock(mLock);
    mPath.append(CLOUD_STORAGE_PIC_PATH);
    DEBUG("cloud path:%s, maxCnt:%d, rmCnt:%d ...",mPath.data(), mMaxCnt, mRmCnt);
}

CloudPro *CloudPro::instance()
{
    if (!mpCloudPro)
	{
		mpCloudPro = new CloudPro;
	}
	
    return mpCloudPro;
}

void CloudPro::updateFiles()
{
	if (mCount < mMaxCnt)
	{
		return;
	}
	struct dirent *entry;
	std::set<std::string, cloudpro_internal::compare> files;
	
	DIR *dp = opendir(mPath.data());
	
	if (dp == NULL)
	{
        DEBUG("open %s err ...", mPath.data());
        return;
    }

    while ((entry = readdir(dp)) != NULL)
    {
        if (!strcmp(entry->d_name,".") || \
        	!strcmp(entry->d_name,"..") || \
             strlen(entry->d_name) < 5)
		{
			continue;
		}

        files.insert(std::string(entry->d_name));
    }
    closedir(dp);

	while(mStat && (int)files.size() > mMaxCnt - mRmCnt)
	{
        DEBUG("remove file:%s  filesize=%d  maxcnt=%d  rmcnt=%d  mcnt=%d ...",
                        files.begin()->c_str(), files.size(), mMaxCnt, mRmCnt, mCount);
                        
        remove((mPath + "/" + *files.begin()).data());
		files.erase(files.begin());
	}
	
	mCount = files.size();
}

std::string CloudPro::getFileName(int chn, const DateTime_t &stTime)
{
    std::string path = mPath;
    MakeDirectory(path.data());
    char str[128];
    
    rs_sprintf_s(str, sizeof(str), "%s/CH%02d_%02d_%02d_%02d_%02d_%02d_%02d.jpg",
            path.data(), chn + 1,
            stTime.year, stTime.month, stTime.day,
            stTime.hour, stTime.minute, stTime.second);
            
    return std::string(str);
}

void CloudPro::stop()
{
    RsMuteLock::RsObjLock lock(mLock);
    mStat = false;
}

void CloudPro::start()
{
    RsMuteLock::RsObjLock lock(mLock);
    mStat = true;
}

int CloudPro::write(int chn, void *pData, int size)
{
    RsMuteLock::RsObjLock lock(mLock);
    if (!mStat)
    {
        DEBUG("write cloud file is closed ...");
        return -1;
    }

    updateFiles();
    
    DateTime_t stDateTime = SysTimeManage::GetSysTime();
    stDateTime.year -= 2000;

    std::string filename = getFileName(chn, stDateTime);
    int fd = open(filename.data(), O_RDWR | O_CREAT, 0666);
    
    if (fd < 0)
    {
        DEBUG("open %s err ...", filename.data());
        return -1;
    }

    if (::write(fd, pData, size) != size)
    {
        close(fd);
        DEBUG("fwrite err ...");
        remove(filename.data());
        return -1;
    }

    close(fd);
    mCount++;
    return 0;
}
#endif


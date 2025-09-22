#include "gdrivedircache.h"
#include <cassert>
#include <cstdio>
#include <iterator>
#include <list>

#include <boost/format.hpp>

static const char* QUERY_FOLDERS_IN_FOLDER =
		"'%1%' in parents and name = '%2%' and mimeType = '" GDRIVE_MIMETYPE_FOLDER "'";

void splitPath(const std::string &path, std::list<std::string> &list)
{
	std::string::size_type firstPos = 0;
	std::string::size_type lastPos = 0;
	while((lastPos = path.find('/', firstPos)) != std::string::npos)
	{
		if(lastPos - firstPos > 0)
		{
			list.push_back(path.substr(firstPos, lastPos - firstPos));
		}

		if(lastPos + 1 >= path.size())
			break;
		firstPos = lastPos + 1;
	}
}

bool queryIdOfDir(DriveClient &client, const std::string &path, std::string &id)
{
	std::list<std::string> listPath;
	splitPath(path, listPath);

	std::string curId = GDrive::ID_ROOTDIR;
	GDrive::ListFileOption queryOption;
	queryOption.limit = 1;
	for(std::list<std::string>::iterator itr = listPath.begin();
		itr != listPath.end(); ++itr)
	{
		queryOption.queryRule =
				boost::str(boost::format(QUERY_FOLDERS_IN_FOLDER)
						   % curId % *itr);
		std::list<GDrive::FileMeta> fileList;

		if(client.queryFileList(fileList, queryOption) != DriveClient::SUCCESS)
			return false;

		if(fileList.empty())
			return true;

		curId = fileList.front().id;
	}
	id.swap(curId);
	return true;
}

GDriveDirCache::GDriveDirCache(DriveClient &client)
	: mClient(client)
{
}

GDriveDirCache::~GDriveDirCache()
{
	assert(false);
}

void GDriveDirCache::clearCache()
{
	for(int i=0; i < MAX_PARA_CHN_NUM; i++)
		for(int j=0; j < FILE_BUTT; j++)
			mDirCache[i][j] = Dir();
}

std::string GDriveDirCache::syncDir(int ch, FILE_TYPE_E type, const std::string &path)
{
	GDrive::LockGuard<GDrive::Mutex> _lock(mCacheLock);
	if(ch >= MAX_PARA_CHN_NUM)
		return std::string();

	if(mDirCache[ch][type].path == path && !mDirCache[ch][type].id.empty())
		return mDirCache[ch][type].id;
	//create dir for ch*
	mDirCache[ch][type].path = path;
	std::string().swap(mDirCache[ch][type].id);
	if(!createDir(ch, type))
		return std::string();

	return mDirCache[ch][type].id;
}

std::string GDriveDirCache::recreateDir(int ch, FILE_TYPE_E type, const std::string &path)
{
	GDrive::LockGuard<GDrive::Mutex> _lock(mCacheLock);
	if(ch >= MAX_PARA_CHN_NUM)
		return std::string();

	mDirCache[ch][type].path = path;
	mDirCache[ch][type].id.clear();

	createDir(ch, type);
	return mDirCache[ch][type].id;
}

bool GDriveDirCache::createDir(int ch, FILE_TYPE_E type)
{
	std::list<std::string> listPath;
	splitPath(mDirCache[ch][type].path, listPath);

	std::string parentId = GDrive::ID_ROOTDIR;
	GDrive::ListFileOption queryOption;
	queryOption.limit = 1;
	for(std::list<std::string>::iterator itr = listPath.begin();
		itr != listPath.end(); ++itr)
	{
		
		queryOption.queryRule =
				boost::str(boost::format(QUERY_FOLDERS_IN_FOLDER)
						   % parentId % *itr);
		std::list<GDrive::FileMeta> fileList;

		if(mClient.queryFileList(fileList, queryOption) != DriveClient::SUCCESS)
			return false;

		if(!fileList.empty())
		{
			parentId = fileList.front().id;
			continue;
		}
		
		GDrive::FileMeta folder;
		folder.parents.push_back(parentId);
		folder.name = *itr;
		folder.createdTime = time(0);
		if(mClient.createFolder(folder) != DriveClient::SUCCESS)
			return false;

		parentId = folder.id;
	}
	
	mDirCache[ch][type].id = parentId;
	return true;
}


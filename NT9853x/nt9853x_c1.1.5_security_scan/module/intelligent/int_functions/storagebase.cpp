#include <sys/stat.h>
#include <sys/types.h>
#include <pthread.h>

#include "storagebase.h"
#include "rs_securec.h"

StorageBase::StorageBase(int chn, TaskQueue *pTQ)
    : m_pTQ(pTQ), mChn(chn), m_bInitOk(false)
{
    pthread_rwlock_init(&mLocker, NULL);
}

void StorageBase::init(bool bCreate)
{
    m_bInitOk = false;

    SGString fName(fileName());
    SGString fPath(fName.left(fName.lastIndexOf('/')));
    ::mkdir(fPath.toUtf8().constData(), 0777);

    mFName = fName.toUtf8();
		
    if (!validate(mFName))
    {
        if (exist(mFName))
        {
            remove(mFName.constData());
		}
		
        if (bCreate)
        {
            createStorage(mFName);
        }
    }
	
    if (!exist(mFName))
    {
        return;
	}
	
    m_bInitOk = true;
}

void StorageBase::createStorage(const SGByteArray &fName)
{
    int fd = open(fName.constData(), O_RDWR | O_CREAT);
    if (fd < 0)
    {
        return;
	}

    int fileBytes = storageTotalBytes();
    int rc = lseek(fd, fileBytes - 1, SEEK_SET);
    if (rc < 0)
    {
        perror("lseek failed:");
    }
    else
    {
        DEBUG("[StorageBase]: createStorage(%s) @@@\n", fName.constData());

        char end = 0;
        sg_safe_write(fd, &end, sizeof(end));

        lseek(fd, 0, SEEK_SET);
        FileHeader_t  fh;
        rs_memset_s(&fh, sizeof(fh), 0, sizeof(fh));

        rs_strncpy_s(fh.FileTag, sizeof(fh.FileTag), fileTag(), sizeof(fh.FileTag) - 1);
        fh.FileBytes = fileBytes;
        fh.Version = 0;

        sg_safe_write(fd, &fh, sizeof(fh));
    }

    ::close(fd);
}

bool StorageBase::validate(const SGByteArray &fName)
{
    if (!exist(fName))
    {
        return false;
	}

    FILE *fp = fopen(fName.constData(), "rb");
    if (!fp)
    {
        return false;
	}

    FileHeader_t fh;
    bool bOk = fread(&fh, sizeof(fh), 1, fp) == 1;
    fseek(fp, 0, SEEK_END);
    uint32_t fileBytes = ftell(fp);
    if (bOk)
    {
        if (fileBytes != fh.FileBytes || memcmp(fh.FileTag, fileTag(),sizeof(fileTag())) != 0)
        {
            bOk = false;
		}
    }
	
    fclose(fp);

    return bOk;
}

int StorageBase::readData(FILE *fp, uint32_t offset, void *buf, int bytes)
{
    fseek(fp, offset, SEEK_SET);
    return fread(buf, bytes, 1, fp);
}

int StorageBase::writeData(FILE *fp, uint32_t offset, const void *buf, int bytes)
{
    fseek(fp, offset, SEEK_SET);
    return fwrite(buf, bytes, 1, fp);
}

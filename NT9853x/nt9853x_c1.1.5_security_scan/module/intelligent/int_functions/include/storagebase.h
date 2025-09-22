#ifndef STORAGEBASE_H
#define STORAGEBASE_H

#include <stdint.h>
#include <sgstring.h>
#include <sgbytearray.h>
#include <sgdatetime.h>


class TaskQueue;

class StorageBase
{
public:
    StorageBase(int chn, TaskQueue *pTQ);

protected:
    struct FileHeader_t {
        char FileTag[64];
        uint32_t Version;
        uint32_t FileBytes;
    };

    virtual uint32_t storageTotalBytes() const = 0;
    virtual SGString fileName() const = 0;
    virtual const char *fileTag() const = 0;

    void init(bool bCreate);
    void createStorage(const SGByteArray &fName);
    bool validate(const SGByteArray &fName);
    int readData(FILE *fp, uint32_t offset, void *buf, int bytes);
    int writeData(FILE *fp, uint32_t offset, const void *buf, int bytes);

    bool exist(const SGByteArray &f) const
    { return ::access(f.constData(), F_OK) == 0; }

    uint32_t headerOffset() const
    { return 0; }

    int headerSize() const
    { return sizeof(FileHeader_t); }


    pthread_rwlock_t mLocker;
    SGByteArray mFName;
    TaskQueue *m_pTQ;
    int mChn;
    bool m_bInitOk;
};

#endif // STORAGEBASE_H

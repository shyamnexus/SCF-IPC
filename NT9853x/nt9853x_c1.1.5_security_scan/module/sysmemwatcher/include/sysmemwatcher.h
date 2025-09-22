#ifndef __SYSMEMWATCHER_H__
#define __SYSMEMWATCHER_H__

/**
 * @brief The SysMemWatcher class
 
 
 */
class SysMemWatcher
{
public:
    static SysMemWatcher *Instance() { static SysMemWatcher obj; return &obj; }
    void Init();
    void DeInit();

private:
    enum RowType_e {
        RT_Total,
        RT_Free,
        RT_Available,
        RT_Buffers,
        RT_Cached,
        RT_Count
    };

    SysMemWatcher() : m_s32TimerId(0), m_bClearing(false) {}
    ~SysMemWatcher() {}

    void _getMemInfo(int mem[], int memberCnt);
    void _checkMemory();
	static void *_mallocProcess(void *para);

	int mMemInfo[RT_Count];
    int m_s32TimerId;
	bool m_bClearing;
};

#endif


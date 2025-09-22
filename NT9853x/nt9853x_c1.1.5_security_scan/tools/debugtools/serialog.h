#include <pthread.h>
#include <deque>

class SerialLog
{
public:
    struct SLogDataBuf
    {
        SLogDataBuf() : _pbuf(NULL), _lens(0), _bufsz(1024) {}

        unsigned char *_pbuf;
        unsigned _lens;
        unsigned int _bufsz;
    };

    static SerialLog *Instance()
    {
        static SerialLog sobj;
        return &sobj;
    }

    void lock_dbuf() { pthread_mutex_lock(&_buf_mutex); }
    void unlock_dbuf() { pthread_mutex_unlock(&_buf_mutex); }
    int start();
    int stop();
    int GetMfd() { return _mfd; }
    int GetFgExit() { return _fg_exit; }

    int PushLogToDeque(SLogDataBuf &bufdata);
    void CheckDequeLens();
    int PopLog4Deque(SLogDataBuf &bufdata);

private:
    SerialLog();
    ~SerialLog();

    static void *_run_cb(void *pContext);

    unsigned _max_deque_sz;
    int _mfd;
    int _tty;
    pthread_t _threadId;
    unsigned int _fg_exit;

    std::deque<SLogDataBuf> _data_deque;
    pthread_mutex_t _buf_mutex;
};
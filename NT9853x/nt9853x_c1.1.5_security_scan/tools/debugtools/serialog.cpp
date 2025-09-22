#include "serialog.h"
#include <string.h>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

SerialLog::SerialLog() : _max_deque_sz(20), _mfd(-1), _tty(-1), _threadId(0), _fg_exit(0)
{
    pthread_mutex_init(&_buf_mutex, NULL);
}

SerialLog::~SerialLog()
{
    pthread_mutex_destroy(&_buf_mutex);
    _data_deque.clear();
}

int SerialLog::PushLogToDeque(SLogDataBuf &bufdata)
{
    lock_dbuf();
    _data_deque.push_back(bufdata);
    unlock_dbuf();

    return 0;
}

int SerialLog::PopLog4Deque(SLogDataBuf &bufdata)
{
    lock_dbuf();
    if (_data_deque.empty())
    {
        // printf("SerialLog::PopLog4Deque is empty!!!\r\n");
        unlock_dbuf();
        return -1;
    }

    bufdata = _data_deque.front();
    _data_deque.pop_front();

    unlock_dbuf();
    return 0;
}

void SerialLog::CheckDequeLens()
{
    lock_dbuf();
    if (_data_deque.empty())
    {
        unlock_dbuf();
        return;
    }

    if (_data_deque.size() > _max_deque_sz)
    {
        SLogDataBuf tbuf;

        // printf("_data_deque.size(%d)>%d!!!\r\n", (int)_data_deque.size(), _max_deque_sz);
        tbuf = _data_deque.front();
        _data_deque.pop_front();

        if (NULL != tbuf._pbuf)
        {
            free(tbuf._pbuf);
        }
    }
    unlock_dbuf();
}

void *SerialLog::_run_cb(void *pContext)
{
    SerialLog *pself = NULL;
    int t_mfd = -1;
    int t_trys = 0;
    int retval;
    fd_set FdSet;
    struct timeval TimeOut;

    // pself = static_case<SerialLog *>(pContext);
    pself = (SerialLog *)pContext;
    t_mfd = pself->GetMfd();

    while (0 == pself->GetFgExit())
    {
        TimeOut.tv_sec = 1;
        TimeOut.tv_usec = 0;
        FD_ZERO(&FdSet);
        FD_SET(t_mfd, &FdSet);
        retval = select(t_mfd + 1, &FdSet, NULL, NULL, &TimeOut);

        switch (retval)
        {
        case -1:
            break;
        case 0:
            usleep(1000 * 50);
            break;
        default:
        {
            SLogDataBuf t_buf;
            unsigned int t_ret = 0, t_pos = 0;

            t_buf._pbuf = (unsigned char *)malloc(t_buf._bufsz);
            memset(t_buf._pbuf, 0, t_buf._bufsz);

            for (t_trys = 0; t_trys < 20;)
            {
                t_ret = read(t_mfd, t_buf._pbuf + t_pos, t_buf._bufsz - t_pos - 1);
                if (-1 == t_ret)
                {
                    usleep(100 * 1000);
                    t_trys++;
                    continue;
                }

                t_pos += t_ret;
                // printf("read .... t_ret(%d),t_pos(%d)\r\n", t_ret, t_pos);
                if (t_pos >= t_buf._bufsz - 1)
                    break;
            }

            if (t_pos > 0)
            {
                t_buf._lens = t_pos;
                if (t_buf._lens > 0)
                {
                    // printf("read t_buf._lens=%d\r\n", t_buf._lens);
                    pself->PushLogToDeque(t_buf);
                }

                pself->CheckDequeLens();
            }
            else
            {
                if (NULL != t_buf._pbuf)
                    free(t_buf._pbuf);
            }
        }
        break;
        }

        usleep(100 * 1000);
    }

    // printf("SerialLog::_run_cb(exit)!\r\n");
    return NULL;
}

int SerialLog::start()
{
    int ret = 0;
#if defined(_SDK_SC369G_128M_)
    _mfd = open("/dev/RSconsole", O_RDWR | O_NOCTTY);
#else
    _mfd = open("/dev/Kconsole", O_RDWR | O_NOCTTY);
#endif

    if (_mfd < 0)
    {
        printf("SerialLog::start failure: _tty=%d, _mfd=%d\r\n", _tty, _mfd);
        return -1;
    }

    ret = pthread_create(&_threadId, NULL, _run_cb, (void *)this);
    if (0 != ret)
    {
        printf("pthread_create called error: ret=%d\r\n", ret);
        return -2;
    }

    return 0;
}

int SerialLog::stop()
{
    _fg_exit = 1;
    pthread_join(_threadId, NULL);

    lock_dbuf();
    do
    {
        std::deque<SLogDataBuf>::iterator it;

        if (_data_deque.empty())
            break;
        for (it = _data_deque.begin(); it != _data_deque.end(); it++)
        {
            SLogDataBuf tbuf;

            tbuf = *(it);
            if (NULL != tbuf._pbuf)
                free(tbuf._pbuf);
        }
    } while (0);

    _data_deque.clear();
    unlock_dbuf();

    close(_mfd);
    _mfd = -1;
    return 0;
}
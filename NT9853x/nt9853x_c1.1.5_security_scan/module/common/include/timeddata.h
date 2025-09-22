#ifndef __TIMEDDATA__
#define __TIMEDDATA__

#include "timerpool.h"
#include <memory>
#include <list>
#include <map>


/***************************************************************************
TimedData   ：
1、              ，            ，         
2、             ，           
3、TimedData        ，            ，       ，      
***************************************************************************/


template <typename DataType, typename IndexType = unsigned int>
class TimedData
{
public:
    typedef std::function<void(DataType, IndexType)> TimeoutCb;

    /**
     * @brief   TimedData
 
 
     * @description
 
     */
    TimedData(unsigned int u32MaxDataNum = 10, TimeoutCb cb = NULL)
         : m_u32MaxDataNum(u32MaxDataNum), m_TimeoutCb(cb)
    {
        
        pthread_mutex_init(&m_DataLock, NULL);

        
        m_u32TimerId = TimerPool::startTimer(1000, std::bind(&TimedData::CheckData, this));
    }

    ~TimedData()
    {
        
        TimerPool::killTimer(m_u32TimerId);

        
        pthread_mutex_destroy(&m_DataLock);
    }

    /**
     * @brief   SetMaxNum
 
     * @description
 
     */
    void SetMaxNum(unsigned int u32MaxDataNum)
    {
        m_u32MaxDataNum = u32MaxDataNum;
    }

    /**
     * @brief   SetTimeoutCb
 
     * @description
 
     */
    void SetTimeoutCb(TimeoutCb cb)
    {
        m_TimeoutCb = cb;
    }

    /**
     * @brief   AddData
 
 
 
     * @description
 
     */
    IndexType AddData(const DataType Data, const unsigned int u32Timeout)
    {
        DataInfo_S stDataInfo {};
        stDataInfo.index = ++m_u32DefaultIndex;
        stDataInfo.data = std::make_shared<DataType>(Data);
        clock_gettime(CLOCK_MONOTONIC, &stDataInfo.time);
        stDataInfo.timeout = u32Timeout;

        pthread_mutex_lock(&m_DataLock);
        m_lstData.push_back(stDataInfo);
        pthread_mutex_unlock(&m_DataLock);

        return stDataInfo.index;
    }

    /**
     * @brief   AddData
 
 
 
     * @description
 
     */
    void AddData(const IndexType Index, const DataType Data, const unsigned int u32Timeout)
    {
        DataInfo_S stDataInfo {};
        stDataInfo.index = Index;
        stDataInfo.data = std::make_shared<DataType>(Data);
        clock_gettime(CLOCK_MONOTONIC, &stDataInfo.time);
        stDataInfo.timeout = u32Timeout;

        pthread_mutex_lock(&m_DataLock);
        m_lstData.push_back(stDataInfo);
        pthread_mutex_unlock(&m_DataLock);
    }

    /**
     * @brief   RemoveData
 
     * @description
 
     */
    void RemoveData(const IndexType Index)
    {
        pthread_mutex_lock(&m_DataLock);
        auto iter_data = std::find(m_lstData.begin(), m_lstData.end(), Index);
        if(iter_data != m_lstData.end())
        {
            m_lstData.erase(iter_data);
        }
        pthread_mutex_unlock(&m_DataLock);
    }

    /**
     * @brief   ClearData
     * @description
 
     */
    void ClearData()
    {
        pthread_mutex_lock(&m_DataLock);
        m_lstData.clear();
        pthread_mutex_unlock(&m_DataLock);
    }

    /**
     * @brief   FindData
 
 
     * @description
 
     */
    bool FindData(const IndexType Index)
    {
        bool bFind = false;
        pthread_mutex_lock(&m_DataLock);
        auto iter_data = std::find(m_lstData.begin(), m_lstData.end(), Index);
        if(iter_data != m_lstData.end())
        {
            bFind = true;
        }
        pthread_mutex_unlock(&m_DataLock);
        return bFind;
    }

    /**
     * @brief   GetCurDataNum
 
     * @description
 
     */
    unsigned int GetCurDataNum()
    {
        return m_lstData.size();
    }

    /**
     * @brief   GetData
 
 
     * @description
 
     */
    DataType GetData(const IndexType Index)
    {
        DataType data {};
        pthread_mutex_lock(&m_DataLock);
        auto iter_data = std::find(m_lstData.begin(), m_lstData.end(), Index);
        if(iter_data != m_lstData.end())
        {
            data = *(iter_data->data);
        }
        pthread_mutex_unlock(&m_DataLock);
        return data;
    }

    /**
     * @brief   GetAllDataNoIndex
 
     * @description
 
     */
    std::list<DataType> GetAllDataNoIndex()
    {
        std::list<DataType> lstData;
        pthread_mutex_lock(&m_DataLock);
        for(auto iter_data = m_lstData.begin(); iter_data != m_lstData.end(); iter_data++)
        {
            lstData.push_back(*(iter_data->data));
        }
        pthread_mutex_unlock(&m_DataLock);
        return lstData;
    }

    /**
     * @brief   GetAllDataWithIndex
 
     * @description
 
     */
    std::map<IndexType, DataType> GetAllDataWithIndex()
    {
        std::map<IndexType, DataType> mapData;
        pthread_mutex_lock(&m_DataLock);
        for(auto iter_data = m_lstData.begin(); iter_data != m_lstData.end(); iter_data++)
        {
            mapData.insert(std::pair<IndexType, DataType>(iter_data->index, *(iter_data->data)));
        }
        pthread_mutex_unlock(&m_DataLock);
        return mapData;
    }

    /**
     * @brief   ResetDataTimer
 
     * @description
 
     */
    void ResetDataTimer(const IndexType Index)
    {
        pthread_mutex_lock(&m_DataLock);
        auto iter_data = std::find(m_lstData.begin(), m_lstData.end(), Index);
        if(iter_data != m_lstData.end())
        {
            clock_gettime(CLOCK_MONOTONIC, &(iter_data->time));
        }
        pthread_mutex_unlock(&m_DataLock);
    }

private:
    struct DataInfo_S
    {
        IndexType index;                
        std::shared_ptr<DataType> data; 
        struct timespec time;           
        unsigned int timeout;           

        bool operator == (const IndexType index)
        {
            return (this->index == index) ? true : false;
        }
    };

    /**
     * @brief   CheckData
     * @description
 
     */
    void CheckData()
    {
        
        if(0 != pthread_mutex_trylock(&m_DataLock))
        {
            return;
        }

        
        if(m_lstData.size() >= m_u32MaxDataNum)
        {
            m_lstData.pop_front();
        }

        
        struct timespec stCurTime {};
        clock_gettime(CLOCK_MONOTONIC, &stCurTime);
        for(auto iter_data = m_lstData.begin(); iter_data != m_lstData.end();)
        {
            if(stCurTime.tv_sec - iter_data->time.tv_sec >= iter_data->timeout)
            {
                if(m_TimeoutCb)
                {
                    m_TimeoutCb(*(iter_data->data), iter_data->index);
                }

                iter_data = m_lstData.erase(iter_data);
            }
            else
            {
                iter_data++;
            }
        }

        pthread_mutex_unlock(&m_DataLock);
    }

    TimeoutCb m_TimeoutCb;              
    unsigned int m_u32MaxDataNum;       
    unsigned int m_u32TimerId;          
    unsigned int m_u32DefaultIndex;     
    pthread_mutex_t m_DataLock;         
    std::list<DataInfo_S> m_lstData;    
};

#endif

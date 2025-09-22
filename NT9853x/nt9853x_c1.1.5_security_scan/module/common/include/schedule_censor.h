#pragma once

#include <list>
#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif
#include <boost/function.hpp>
#include <boost/asio/steady_timer.hpp>
#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
#include "aidbengine.h"
#endif

namespace ipccommon
{
    namespace paramter
    {
        namespace schedule_censor
        {
            typedef boost::function<unsigned int(unsigned int, unsigned char)> check_schedule_cb;
			typedef boost::function<unsigned int(qint64, unsigned int, unsigned char)> check_sql_schedule_cb;
    		namespace __detail
            {
            #ifndef USE_IOSERVICE_POOL
                struct _ipc_param_schedule_censor_service_;
        		typedef ho::net_service2<_ipc_param_schedule_censor_service_> processScheduleService;
			#endif

                class impl
                {
                    bool enable;
                    boost::asio::steady_timer handle_timer;
                    check_schedule_cb checking_schedule;
                    std::map<unsigned int, unsigned int> schedule_list[MAX_CHN_NUM];
					check_sql_schedule_cb checking_sql_schedule;
					std::map<unsigned int, std::map<qint64, unsigned int>> sql_schedule_list[MAX_CHN_NUM];
					pthread_mutex_t mSqlListLocker;

                    void start_timer()
                    {
						for(int chn = 0; chn < MAX_CHN_NUM; chn++)
						{
							for(std::map<unsigned int, unsigned int>::iterator iter = schedule_list[chn].begin(); \
									iter != schedule_list[chn].end(); ++iter)
							{
								schedule_list[chn][iter->first] = checking_schedule(iter->first, chn);
							}

							if(!sql_schedule_list[chn].empty())
							{
								for(std::map<unsigned int, std::map<qint64, unsigned int>>::iterator iter = sql_schedule_list[chn].begin(); \
										iter != sql_schedule_list[chn].end(); ++iter)
								{
									for(std::map<qint64, unsigned int>::iterator grpIter = iter->second.begin(); grpIter != iter->second.end(); ++grpIter)
									{
										grpIter->second = checking_sql_schedule(iter->first, grpIter->first, chn);
									}
								}
							}
						}

                        handle_timer.expires_after(boost::asio::chrono::seconds(1));
        				handle_timer.async_wait(std::bind(&impl::on_timer, this));
                    }

                    void on_timer()
                    {
                        start_timer();
                    }

                    void go()
                    {
                        start_timer();
                    }

                public:
                #ifdef USE_IOSERVICE_POOL
					impl() : enable(false), handle_timer(IoSThreadPool::get_io_service()), checking_schedule(NULL)
				#else
                    impl() : enable(false), handle_timer(processScheduleService::get_io_service()), checking_schedule(NULL)
            	#endif        
                    {
						pthread_mutex_init(&mSqlListLocker, NULL);
                    }

                    void _init(std::list<unsigned int> type_list, const check_schedule_cb& check_schedule)
                    {
                        if(!enable && !type_list.empty() && check_schedule)
                        {
                            enable = true;
                            checking_schedule = check_schedule;

                            do
                            {
                                unsigned int u32NoneSchedule = 0;
                                unsigned int schedule_type = type_list.front();
                                type_list.pop_front();
								for(int chn = 0; chn < MAX_CHN_NUM; chn++)
                                	schedule_list[chn].insert(std::make_pair(schedule_type, u32NoneSchedule));
                            }while(type_list.size() > 0);

						#ifdef USE_IOSERVICE_POOL
							IoSThreadPool::async_call(std::bind(&impl::go, this));
						#else
                            processScheduleService::async_call(std::bind(&impl::go, this));
						#endif
                        }
                    }
					
					void _init_sql(std::list<unsigned int> sql_type_list, const check_sql_schedule_cb& check_sql_schedule)
					{
						#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
						if(!sql_type_list.empty() && check_sql_schedule)
						{
							checking_sql_schedule = check_sql_schedule;

							pthread_mutex_lock(&mSqlListLocker);
							do
							{
								unsigned int u32NoneSchedule = 0;
								std::map<qint64, unsigned int> mapGrpSche;
								AIDBEngine *pDb = AIDBEngine::self();
								SGVector<SharedDLGroup> grps(pDb->getFaceGroupConfigs(~0x0, false));
								for(int i = 0; i < grps.size(); i++)
								{
									mapGrpSche.insert(std::make_pair(grps[i]->Id, u32NoneSchedule));
								}
								unsigned int sql_schedule_type = sql_type_list.front();
								sql_type_list.pop_front();
								if(grps.size())
								{
									for(int chn = 0; chn < MAX_CHN_NUM; chn++)
										sql_schedule_list[chn].insert(std::make_pair(sql_schedule_type, mapGrpSche));
								}
								else
								{
									DEBUG("sql_schedule_type[%u] The data is invalid and cannot be added",sql_schedule_type);
								}
							}while(sql_type_list.size() > 0);
							pthread_mutex_unlock(&mSqlListLocker);
						}
						#endif
					}
					
                    unsigned int _check_schedule(unsigned int schedule_type, int chn)
                    {
                        if(enable)
                        {
                            std::map<unsigned int, unsigned int>::iterator iter = schedule_list[chn].find(schedule_type);
                            if(iter != schedule_list[chn].end())
                            {
                                //unsigned int u8Vaule = iter->second;
                                //return ((u8Vaule >> chn) & 0x1);
                                return iter->second;
                            }
                        }

                        return 0;
                    }

					unsigned int _check_sql_schedule(qint64 grpid, unsigned int schedule_type, int chn)
					{
						if(enable)
						{
							std::map<unsigned int, std::map<qint64, unsigned int>>::iterator iter = sql_schedule_list[chn].find(schedule_type);
							if(iter != sql_schedule_list[chn].end())
							{
								std::map<qint64, unsigned int>::iterator it = iter->second.find(grpid);
								if(it != iter->second.end())
								{
									return it->second;
								}
							}
						}

						return 0;
					}

					unsigned int _modify_sql_schedule(qint64 grpid, bool add_grp, bool rm_grp, int chn)
					{
						if(enable)
						{
							if(add_grp && rm_grp)
							{
								return 0;
							}

							pthread_mutex_lock(&mSqlListLocker);
							if(add_grp)
							{
								for(auto &iter : sql_schedule_list[chn])
								{
									unsigned int u32NoneSchedule = 0;
									std::map<qint64, unsigned int> mapGrpSche;
									mapGrpSche.insert(std::make_pair(grpid, u32NoneSchedule));
									sql_schedule_list[chn].insert(std::make_pair(iter.first, mapGrpSche));
								}
							}

							if(rm_grp)
							{
								for(auto iter = sql_schedule_list[chn].begin(); iter != sql_schedule_list[chn].end(); iter++)
								{
									auto it = iter->second.find(grpid);
									if(it != iter->second.end())
									{
										it->second = 0;
										iter->second.erase(it);
									}
								}
							}
							pthread_mutex_unlock(&mSqlListLocker);
							return 1;
						}

						return 0;
					}

                    static impl & instance()
                    {
                        static impl s_impl;
                        return s_impl;
                    }
                };
            }

            inline unsigned int check_schedule(unsigned int schedule_type, int chn = 0)
            {
                return __detail::impl::instance()._check_schedule(schedule_type, chn);
            }

			inline unsigned int check_sql_schedule(qint64 grpid, unsigned int schedule_type, int chn = 0)
			{
				return __detail::impl::instance()._check_sql_schedule(grpid, schedule_type, chn);
			}

			inline unsigned int modify_sql_schedule(qint64 grpid, bool add_grp = false, bool rm_grp = false, int chn = 0)
			{
				return __detail::impl::instance()._modify_sql_schedule(grpid, add_grp, rm_grp, chn);
			}

            inline void init(std::list<unsigned int> type_list, const check_schedule_cb& check_schedule)
            {
                return __detail::impl::instance()._init(type_list, check_schedule);
            }

			inline void init_sql(std::list<unsigned int> sql_type_list, const check_sql_schedule_cb& check_sql_schedule)
            {
                return __detail::impl::instance()._init_sql(sql_type_list, check_sql_schedule);
            }
        }
    }
}


#pragma once

#include <hl/smart_buffer.h>
#include <hl/mutex.h>
#include <hl/net_driver.h>
#include <hl/module_versions_manager.h>
#include <boost/function.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/make_shared.hpp>
#include <boost/asio/steady_timer.hpp>
#include <functional>
#include <list>
#include "rs_securec.h"
namespace ipccommon
{
    namespace json_config_store
    {
        struct SyncKeyParam
        {
            unsigned int size;
            unsigned int seq;
            unsigned int crc;
            char reserve[12];
        };
        BOOST_STATIC_ASSERT(sizeof(SyncKeyParam) == 24);
    
        #ifndef FIELD_OFFSET
        #define FIELD_OFFSET(type,field)     ((long)(long)&(((type *)0)->field))
        #endif
    
        struct _my_service_tag_own;
        typedef ho::net_service2<_my_service_tag_own> my_service;
        typedef std::function<void(bool)> frontend_cb;
        typedef std::function<size_t()> storage_block_size_cb;
        typedef std::function<bool(bool, void*, size_t, void*, bool)> storage_cb;
        typedef std::function<bool(void*, size_t)> crypt_cb;
    
        struct pretreatment
        {
            storage_block_size_cb _sbs;
            storage_cb _wts, _rfs;
            crypt_cb _enc, _dec;
            //unsigned int _Crc32Table[256];

			const unsigned int Crc32Table[256] = {
					0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL, 0x076dc419L,
					0x706af48fL, 0xe963a535L, 0x9e6495a3L, 0x0edb8832L, 0x79dcb8a4L,
					0xe0d5e91eL, 0x97d2d988L, 0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L,
					0x90bf1d91L, 0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
					0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L, 0x136c9856L,
					0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL, 0x14015c4fL, 0x63066cd9L,
					0xfa0f3d63L, 0x8d080df5L, 0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L,
					0xa2677172L, 0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
					0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L, 0x32d86ce3L,
					0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L, 0x26d930acL, 0x51de003aL,
					0xc8d75180L, 0xbfd06116L, 0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L,
					0xb8bda50fL, 0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
					0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL, 0x76dc4190L,
					0x01db7106L, 0x98d220bcL, 0xefd5102aL, 0x71b18589L, 0x06b6b51fL,
					0x9fbfe4a5L, 0xe8b8d433L, 0x7807c9a2L, 0x0f00f934L, 0x9609a88eL,
					0xe10e9818L, 0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
					0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL, 0x6c0695edL,
					0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L, 0x65b0d9c6L, 0x12b7e950L,
					0x8bbeb8eaL, 0xfcb9887cL, 0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L,
					0xfbd44c65L, 0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
					0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL, 0x4369e96aL,
					0x346ed9fcL, 0xad678846L, 0xda60b8d0L, 0x44042d73L, 0x33031de5L,
					0xaa0a4c5fL, 0xdd0d7cc9L, 0x5005713cL, 0x270241aaL, 0xbe0b1010L,
					0xc90c2086L, 0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
					0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L, 0x59b33d17L,
					0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL, 0xedb88320L, 0x9abfb3b6L,
					0x03b6e20cL, 0x74b1d29aL, 0xead54739L, 0x9dd277afL, 0x04db2615L,
					0x73dc1683L, 0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
					0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L, 0xf00f9344L,
					0x8708a3d2L, 0x1e01f268L, 0x6906c2feL, 0xf762575dL, 0x806567cbL,
					0x196c3671L, 0x6e6b06e7L, 0xfed41b76L, 0x89d32be0L, 0x10da7a5aL,
					0x67dd4accL, 0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
					0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L, 0xd1bb67f1L,
					0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL, 0xd80d2bdaL, 0xaf0a1b4cL,
					0x36034af6L, 0x41047a60L, 0xdf60efc3L, 0xa867df55L, 0x316e8eefL,
					0x4669be79L, 0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
					0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL, 0xc5ba3bbeL,
					0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L, 0xc2d7ffa7L, 0xb5d0cf31L,
					0x2cd99e8bL, 0x5bdeae1dL, 0x9b64c2b0L, 0xec63f226L, 0x756aa39cL,
					0x026d930aL, 0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
					0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L, 0x92d28e9bL,
					0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L, 0x86d3d2d4L, 0xf1d4e242L,
					0x68ddb3f8L, 0x1fda836eL, 0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L,
					0x18b74777L, 0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
					0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L, 0xa00ae278L,
					0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L, 0xa7672661L, 0xd06016f7L,
					0x4969474dL, 0x3e6e77dbL, 0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L,
					0x37d83bf0L, 0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
					0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L, 0xbad03605L,
					0xcdd70693L, 0x54de5729L, 0x23d967bfL, 0xb3667a2eL, 0xc4614ab8L,
					0x5d681b02L, 0x2a6f2b94L, 0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL,
					0x2d02ef8dL
			};
    
            pretreatment()
            {
				#if 0
                unsigned int Crc32Table[256] = {
                        0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL, 0x076dc419L,
                        0x706af48fL, 0xe963a535L, 0x9e6495a3L, 0x0edb8832L, 0x79dcb8a4L,
                        0xe0d5e91eL, 0x97d2d988L, 0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L,
                        0x90bf1d91L, 0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
                        0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L, 0x136c9856L,
                        0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL, 0x14015c4fL, 0x63066cd9L,
                        0xfa0f3d63L, 0x8d080df5L, 0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L,
                        0xa2677172L, 0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
                        0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L, 0x32d86ce3L,
                        0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L, 0x26d930acL, 0x51de003aL,
                        0xc8d75180L, 0xbfd06116L, 0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L,
                        0xb8bda50fL, 0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
                        0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL, 0x76dc4190L,
                        0x01db7106L, 0x98d220bcL, 0xefd5102aL, 0x71b18589L, 0x06b6b51fL,
                        0x9fbfe4a5L, 0xe8b8d433L, 0x7807c9a2L, 0x0f00f934L, 0x9609a88eL,
                        0xe10e9818L, 0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
                        0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL, 0x6c0695edL,
                        0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L, 0x65b0d9c6L, 0x12b7e950L,
                        0x8bbeb8eaL, 0xfcb9887cL, 0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L,
                        0xfbd44c65L, 0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
                        0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL, 0x4369e96aL,
                        0x346ed9fcL, 0xad678846L, 0xda60b8d0L, 0x44042d73L, 0x33031de5L,
                        0xaa0a4c5fL, 0xdd0d7cc9L, 0x5005713cL, 0x270241aaL, 0xbe0b1010L,
                        0xc90c2086L, 0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
                        0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L, 0x59b33d17L,
                        0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL, 0xedb88320L, 0x9abfb3b6L,
                        0x03b6e20cL, 0x74b1d29aL, 0xead54739L, 0x9dd277afL, 0x04db2615L,
                        0x73dc1683L, 0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
                        0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L, 0xf00f9344L,
                        0x8708a3d2L, 0x1e01f268L, 0x6906c2feL, 0xf762575dL, 0x806567cbL,
                        0x196c3671L, 0x6e6b06e7L, 0xfed41b76L, 0x89d32be0L, 0x10da7a5aL,
                        0x67dd4accL, 0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
                        0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L, 0xd1bb67f1L,
                        0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL, 0xd80d2bdaL, 0xaf0a1b4cL,
                        0x36034af6L, 0x41047a60L, 0xdf60efc3L, 0xa867df55L, 0x316e8eefL,
                        0x4669be79L, 0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
                        0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL, 0xc5ba3bbeL,
                        0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L, 0xc2d7ffa7L, 0xb5d0cf31L,
                        0x2cd99e8bL, 0x5bdeae1dL, 0x9b64c2b0L, 0xec63f226L, 0x756aa39cL,
                        0x026d930aL, 0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
                        0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L, 0x92d28e9bL,
                        0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L, 0x86d3d2d4L, 0xf1d4e242L,
                        0x68ddb3f8L, 0x1fda836eL, 0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L,
                        0x18b74777L, 0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
                        0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L, 0xa00ae278L,
                        0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L, 0xa7672661L, 0xd06016f7L,
                        0x4969474dL, 0x3e6e77dbL, 0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L,
                        0x37d83bf0L, 0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
                        0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L, 0xbad03605L,
                        0xcdd70693L, 0x54de5729L, 0x23d967bfL, 0xb3667a2eL, 0xc4614ab8L,
                        0x5d681b02L, 0x2a6f2b94L, 0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL,
                        0x2d02ef8dL
                };
    
                rs_memcpy_s(_Crc32Table, 256, Crc32Table, 256);
				#endif
            }
    
            unsigned int GenerateCrc(unsigned int crc, const void *pBuffer, size_t len)
            {
                const char *s = (const char *)pBuffer;
    
                if (s == NULL)
                {
                    return crc;
                }
    
                while (len)
                {
                    crc = Crc32Table[(crc ^ *s++) & 0xff] ^ (crc >> 8);
                    len--;
                }
    
                return crc;
            }

			unsigned int GenerateCrc_old(unsigned int crc, const void *pBuffer, size_t len) 
            {
                const char *s = (const char *)pBuffer;
				unsigned int Crc32Table_temp[256] = {0};
				rs_memcpy_s(Crc32Table_temp, 256, Crc32Table, 256);

				if (s == NULL)
                {
                    return crc;
                }
    
                while (len)
                {
                    crc = Crc32Table_temp[(crc ^ *s++) & 0xff] ^ (crc >> 8);
                    len--;
                }
    
                return crc;
            }
    
            bool write_to_storage(bool block, void* buf, size_t size, bool cp_key, void* pGcmSaltTag)
            {
                return _wts(block, buf, size, pGcmSaltTag, cp_key);
            }
    
             bool read_from_storage(bool block, void* buf, size_t size, bool cp_key, void* pGcmSaltTag)
            {
                return _rfs(block, buf, size, pGcmSaltTag, cp_key);
            }
    
            size_t storage_block_size()
            {
                return _sbs();
            }
    
            bool encrypt(void* buf, size_t size)
            {
                return _enc(buf,size);
            }
    
            bool decrypt(void* buf, size_t size)
            {
                return _dec(buf, size);
            }
    
            void init(storage_block_size_cb sbs, storage_cb wts, storage_cb rfs, crypt_cb enc, crypt_cb dec)
            {
                _sbs = sbs;
                _wts = wts;
                _rfs = rfs;
                _enc = enc;
                _dec = dec;
            }
    
            static pretreatment& instance()
            {
                return hl::singleton<pretreatment>::instance();
            }
        };
    
        inline void do_free(SyncKeyParam *buf)
        {
            free(buf);
        }
    
        inline void do_nothing(const boost::shared_ptr<SyncKeyParam>&) {}
    
        inline void *my_malloc(size_t size)
        {
            void *pdata = malloc(size);
            return pdata;
        }
    
        struct stored_data
        {
            boost::shared_ptr<SyncKeyParam> _buf;
    
            void fill_buf(const void *buf, const size_t size)
            {
            	#if defined(_SDK_SC335X_16M_)
                _buf = boost::shared_ptr<SyncKeyParam>((SyncKeyParam *)my_malloc(pretreatment::instance().storage_block_size()), &do_free);
				#else
				_buf = boost::shared_ptr<SyncKeyParam>((SyncKeyParam *)my_malloc(size + sizeof(SyncKeyParam)+32), &do_free);//pretreatment::instance().storage_block_size()
				#endif
				rs_memcpy_s(_buf.get() + 1, size, buf, size);
                rs_memset_s(_buf.get(), sizeof(SyncKeyParam), 0, sizeof(SyncKeyParam));
                _buf->size = size;
            }
    
            bool check()
            {
                if (_buf->size > pretreatment::instance().storage_block_size() - sizeof(SyncKeyParam))
                {
                    return false;
                }
    
                unsigned int crc;
    
                int crclen = FIELD_OFFSET(SyncKeyParam, crc);
                crc = pretreatment::instance().GenerateCrc(0, _buf.get(), crclen);
                crc = pretreatment::instance().GenerateCrc(crc, (char *)_buf.get() + crclen + sizeof(_buf->crc), _buf->size + sizeof(*_buf.get()) - crclen - sizeof(_buf->crc));
    
                if (crc == _buf->crc)
                {
                    return true;
                }
                else
                {
					unsigned int crc_old;
					crc_old = pretreatment::instance().GenerateCrc_old(0, _buf.get(), crclen);
					crc_old = pretreatment::instance().GenerateCrc_old(crc_old, (char *)_buf.get() + crclen + sizeof(_buf->crc), _buf->size + sizeof(*_buf.get()) - crclen - sizeof(_buf->crc));

					if(crc_old == _buf->crc)
					{
						return true;
					}
					else
					{
                    	return false;
					}
                }
            }
    
            void calc_check(unsigned int seq)
            {
                pretreatment::instance().encrypt(_buf.get() + 1, _buf->size);
                _buf->seq = seq;
                int crclen = FIELD_OFFSET(SyncKeyParam, crc);
                _buf->crc = pretreatment::instance().GenerateCrc(0, _buf.get(), crclen);
                _buf->crc = pretreatment::instance().GenerateCrc(_buf->crc, (char *)_buf.get() + crclen + sizeof(_buf->crc), _buf->size + sizeof(*_buf.get()) - crclen - sizeof(_buf->crc));
            }
    
            void prepare_read(size_t buf_size)
            {
                _buf = boost::shared_ptr<SyncKeyParam>((SyncKeyParam *)my_malloc(buf_size), &do_free);
            }
    
            hl::shared_buffer get_shared_data()
            {
                if (pretreatment::instance().decrypt(_buf.get() + 1, _buf->size))
                {
                    hl::shared_buffer sb(boost::shared_ptr<void>(_buf.get() + 1, std::bind(&do_nothing, _buf)), _buf->size);
                    return sb;
                }
                else
                {
                    return hl::shared_buffer();
                }
            }
        };
    
        struct data_cache
        {
            typedef std::function<void(const stored_data &sd, const std::list<frontend_cb> &cb_list)>  background_cb;
    
            hl::mutex _mutex;
            stored_data _sd;
            background_cb _cb;
            std::list<frontend_cb> _cb_list;
    
            data_cache(){}
    
            void get_data_cb(background_cb cb)
            {
                hl::mutex::scoped_lock lock(_mutex);
                _cb = cb;
                try_invoke();
            }
    
            void try_invoke()
            {
                if (_sd._buf.get() && _cb)
                {
                    _cb(_sd, _cb_list);
                    _sd._buf.reset();
                    _cb = NULL;
                    _cb_list.clear();
                }
            }
    
            void write(const stored_data &sd, const frontend_cb &cb)
            {
                hl::mutex::scoped_lock lock(_mutex);
                _sd = sd;
    
                if (cb)
                {
                    _cb_list.push_back(cb);
                }
    
                try_invoke();
            }
    
            static data_cache& instance()
            {
                return hl::singleton<data_cache>::instance();
            }
        };
    
        struct background_writer
        {
            boost::tribool _main_block;
            unsigned int _seq;
            boost::asio::steady_timer _timer;
    
            background_writer() : _main_block(boost::indeterminate), _seq(0), _timer(my_service::get_io_service())
            {
                hl::module_versions_manager::add("json_config_store", "1.0");
                start();
            }
    
            void start()
            {
                data_cache::instance().get_data_cb(std::bind(&background_writer::on_data, this, std::placeholders::_1, std::placeholders::_2));
            }
    
            void on_data(const stored_data &sd, const std::list<frontend_cb> &cb_list)
            {
                my_service::async_call(std::bind(&background_writer::on_data_internal, this, sd, cb_list));
            }
    
            void on_data_internal(stored_data &sd, const std::list<frontend_cb> &cb_list)
            {
                bool ret;
                void* pgcm = NULL;
                ensure_readed();
                _seq++;
                _main_block = !_main_block;
                sd.calc_check(_seq);

                pgcm = (unsigned char*)(sd._buf.get()+1)+sd._buf->size;
                for(int i=0;i<32;i++)
                {
                    printf("0x%x ", ((unsigned char*)pgcm)[i]);
                    if(i==15) printf("\r\n");
                }
                printf("\r\n");

				#if defined(_SDK_SC335X_16M_)
                ret = pretreatment::instance().write_to_storage((bool)_main_block, sd._buf.get(), pretreatment::instance().storage_block_size(), true,pgcm);
    			#else
				ret = pretreatment::instance().write_to_storage((bool)_main_block, sd._buf.get(), sd._buf->size + sizeof(SyncKeyParam), true,pgcm);//pretreatment::instance().storage_block_size()
				#endif
                if (ret)
                {
                    DEBUG("write_to_storage ret=%d, _main_block=%d,seq=%u,size=%u,crc=%u\n", ret, (bool)_main_block, _seq, sd._buf->size, sd._buf->crc);
                }
                else
                {
                    _main_block = !_main_block;
					#if defined(_SDK_SC335X_16M_)
					ret = pretreatment::instance().write_to_storage((bool)_main_block, sd._buf.get(), pretreatment::instance().storage_block_size(), true, pgcm);
					#else
					ret = pretreatment::instance().write_to_storage((bool)_main_block, sd._buf.get(), sd._buf->size + sizeof(SyncKeyParam), true, pgcm);//pretreatment::instance().storage_block_size()
					#endif
					DEBUG("write_to_storage ret=%d, _main_block=%d,seq=%u,size=%u,crc=%u\n", ret, (bool)_main_block, _seq, sd._buf->size, sd._buf->crc);
                }
    
                for (BOOST_AUTO(cb_iter, cb_list.begin()); cb_iter != cb_list.end(); cb_iter++)
                {
                    (*cb_iter)(ret);
                }
    
                start_timer();
            }
    
            void start_timer()
            {
                _timer.expires_from_now(boost::asio::chrono::seconds(1));
                _timer.async_wait(std::bind(&background_writer::start, this));
            }
    
            void on_read(hl::shared_buffer &sb)
            {
                my_service::sync_call(std::bind(&background_writer::on_read_internal, this, boost::ref(sb)));
            }

#if 0    
            void on_read_internal(hl::shared_buffer& sb)
            {
                boost::shared_ptr<stored_data> sd_temp;
    
                if (!ensure_readed())
                {
                    DEBUG("read all faild!!!!!!!!!!!!!\n");
                    return;
                }
    
                if (!(sd_temp = read_one_block((bool)_main_block, _seq, true)) && (sd_temp = read_one_block(!(bool)_main_block, _seq, true)))
                {
                    _main_block = !_main_block;
                }
    
                if (sd_temp)
                {
                    sb = sd_temp->get_shared_data();
                    DEBUG("read_from_storage _main_block=%d,_seq=%u,size=%u,crc=%u\n", (bool)_main_block, _seq, sd_temp->_buf->size, sd_temp->_buf->crc);
                }
            }
#endif
 
            void on_read_internal(hl::shared_buffer& sb)
            {
                boost::shared_ptr<stored_data> sd_temp;
    
                if (!ensure_readed())
                {
                    printf("read all faild!!!!!!!!!!!!!\n");
                    return;
                }

                if((sd_temp = read_one_block((bool)_main_block, _seq, true)))
                {
                    if(sd_temp)
                    {
                        sb = sd_temp->get_shared_data();
                        if(sb.size()>0)
                        {                            
                            printf("read_from_storage _main_block=%d,_seq=%u,size=%u,crc=%u,line=%d\n", (bool)_main_block, _seq, sd_temp->_buf->size, sd_temp->_buf->crc,__LINE__);
                            return;
                        }
                        else
                        {
                            printf("get_shared_data error: _main_block=%d,_seq=%u,size=%u,crc=%u,line=%d\n", (bool)_main_block, _seq, sd_temp->_buf->size, sd_temp->_buf->crc,__LINE__);
                        }
                    }

                    _main_block = !_main_block;
                    if((sd_temp = read_one_block((bool)_main_block, _seq, true)))
                    {
                        if(sd_temp)
                        {
                            sb = sd_temp->get_shared_data();
                            if(sb.size()>0)
                            {
                                printf("read_from_storage _main_block=%d,_seq=%u,size=%u,crc=%u,line=%d\n", (bool)_main_block, _seq, sd_temp->_buf->size, sd_temp->_buf->crc,__LINE__);
                                return;
                            }
                            else
                            {
                                printf("get_shared_data error: _main_block=%d,_seq=%u,size=%u,crc=%u,line=%d\n", (bool)_main_block, _seq, sd_temp->_buf->size, sd_temp->_buf->crc,__LINE__);
                            }  
                        }
                    }                    
                }

                printf("read one and one block all failure!!!\r\n");
            }

            boost::shared_ptr<stored_data> read_one_block(bool main, unsigned int &seq, bool cp_key)
            {
                boost::shared_ptr<stored_data> sd_temp = boost::make_shared<stored_data>();
    
                sd_temp->prepare_read(pretreatment::instance().storage_block_size());
                pretreatment::instance().read_from_storage(main, sd_temp->_buf.get(), pretreatment::instance().storage_block_size(), cp_key, NULL);
    
                if (sd_temp->check())
                {
                    seq = sd_temp->_buf->seq;
                    return sd_temp;
                }
    
                DEBUG("%d crc failed\n", main);
                return boost::shared_ptr<stored_data>();
            }
    
            bool ensure_readed()
            {
                if (indeterminate(_main_block))
                {
                    unsigned int seq_main = 0, seq_sub = 0;
    
                   if (read_one_block(true, seq_main, false))
                    {
                        _main_block = true;
                        _seq = seq_main;
                    }
    
                    if (read_one_block(false, seq_sub, false) && seq_sub > seq_main)
                    {
                        _main_block = false;
                        _seq = seq_sub;
                    }
    
                    if (indeterminate(_main_block))
                    {
                        _main_block = true;
                        return false;
                    }
                }
    
                return true;
            }
    
            static background_writer& instance()
            {
                return hl::singleton<background_writer>::instance();
            }
        };
    
        inline hl::shared_buffer sync_read()
        {
            hl::shared_buffer pdata;
    
            background_writer::instance().on_read(pdata);
            return pdata;
        }
    
        inline void async_write(const void *data, const size_t size, const frontend_cb &cb)
        {
            if (size + sizeof(SyncKeyParam) > pretreatment::instance().storage_block_size())
            {
                return;
            }
    
            stored_data sd;
    
            sd.fill_buf(data, size);
            data_cache::instance().write(sd, cb);
        }
    
        inline void init(storage_block_size_cb sbs, storage_cb wts, storage_cb rfs, crypt_cb enc, crypt_cb dec)
        {
            pretreatment::instance().init(sbs, wts, rfs, enc, dec);
        }
    }
}
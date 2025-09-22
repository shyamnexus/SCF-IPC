#pragma once
#include <boost/typeof/typeof.hpp>
#include <boost/function.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/make_shared.hpp>

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <hl/mutex.h>
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>
#include <hl/net_driver.h>
#include <hl/crypto/aes_256_gcm.h>
#include <hl/crypto/pseudo_rand_bytes.h>
#include <flash_store/flash_store.h>
#include <algorithm>
#include <iostream>
//#include <sys/time.h>

namespace hl
{
	namespace flash_store
	{
		namespace __detail
		{
			enum magic_number
			{
				e_rand_byte_size = 50,
				e_iv_size = 12,
				e_tag_size = 16
			};

			struct store_data
			{
				boost::shared_ptr<boost::container::vector<unsigned char> > ciphertext_byte;
				boost::shared_ptr<boost::container::vector<unsigned char> > common_byte;

				store_data()
				{
					ciphertext_byte = boost::make_shared<boost::container::vector<unsigned char> >();
					common_byte = boost::make_shared<boost::container::vector<unsigned char> >();
				}
			};

			template<class T>
			inline bool produce_key(T& v, unsigned char* id)
			{
				int err;
				if (err != 1)
				{
					std::cout << __FUNCTION__ << ":" << __LINE__ << "  RAND_bytes fail\n";
					return false;
				}

				return true;
			}

			inline bool read_1_byte(unsigned char*& p, unsigned char& v, unsigned char* p_end)
			{
				if (p + sizeof(v) > p_end || *p > UCHAR_MAX)
					return false;

				v = *p;
				p += sizeof(v);
				return true;
			}

			inline bool read_2_byte(unsigned char*& p, unsigned short& v, unsigned char* p_end)
			{
				if (p + sizeof(v) > p_end)
					return false;

				unsigned char* mst = (unsigned char*)&v;
				for (unsigned int i = 0; i < sizeof(v); i++)
					*mst++ = *p++;
				if (v > USHRT_MAX)
					return false;
	
				return true;
			}

			inline bool read_4_byte(unsigned char*& p, unsigned int& v, unsigned char* p_end)
			{
				if (p + sizeof(v) > p_end)
					return false;

				unsigned char* mst = (unsigned char*)&v;
				for (unsigned int i = 0; i < sizeof(v); i++)
					*mst++ = *p++;
				if (v > UINT_MAX)
					return false;

				return true;
			}

			inline bool read_8_byte(unsigned char*& p, unsigned long long& v, unsigned char* p_end)
			{
				if (p + sizeof(v) > p_end)
					return false;

				unsigned char* mst = (unsigned char*)&v;
				for (unsigned int i = 0; i < sizeof(v); i++)
					*mst++ = *p++;
				if (v > ULLONG_MAX)
					return false;

				return true;
			}

			template<class T>
			inline bool read_bytes(unsigned char*& p, T& v, unsigned int len, unsigned char* p_end)
			{
				if (p + len > p_end)
					return false;

				std::copy(p, p + len, v.elems);
				p += len;
				return true;
			}

			inline bool read_bytes(unsigned char*& p, boost::container::vector<unsigned char>& v, unsigned int len, unsigned char* p_end)
			{
				if (p + len > p_end)
					return false;

				v.assign(p, p + len);
				p += len;
				return true;
			}

			inline void write_data(boost::container::vector<unsigned char>& buf, const void* buffer, unsigned int len, unsigned char id)
			{
				buf.emplace_back((unsigned char)id);
				buf.insert(buf.end(), (unsigned char*)&len, (unsigned char*)&len + sizeof(len));

				if (buffer == NULL)
					buf.resize(buf.size() + len);
				else
					buf.insert(buf.end(), (unsigned char*)buffer, (unsigned char*)buffer + len);
			}

			struct flash_store_tag {};
			struct write_flash : public hl::strand::basic<flash_store_tag>
			{
				hl::shared_buffer _write_buffer;

			public:
				void write(const write_flash_fun& wf, const hl::strand::callback<void(bool)>& callback, const hl::shared_buffer& buf, e_param_type area)
				{
					HL_STRAND_ENSURE(&write_flash::write, this, wf, callback, buf, area);

					HL_CALL_STACK_FRAME("factory_write_to_flash");
					{
						wf((void*)buf.data(), (size_t)buf.size(), area);
						if (callback)
							callback(true);
					}
				}

				static write_flash& instance()
				{
					static write_flash s_write_flash;
					return s_write_flash;
				}
			};

			namespace factory_store
			{
				enum
				{
					e_id_common_len = 1,
					e_id_rand_byte,
					e_id_encrypted_data
				};

				bool read(boost::array<hl::shared_buffer, 3>& out_data, const read_flash_fun& read_flash, size_t factory_size)
				{
					store_data factory_data;
					boost::array<unsigned char, hl::crypto::aes_256_gcm::e_key_len> factory_root_key;
					boost::array<unsigned char, e_rand_byte_size> rand_factory_byte;
					size_t half_factory_size = factory_size / 2;
					unsigned char id = 0;
					unsigned int size = 0;
					unsigned int len = 0;

					boost::container::vector<unsigned char> buffer;
					buffer.resize(factory_size);
					read_flash(buffer.data(), buffer.size(), e_factory_param);

					unsigned char* offset = (unsigned char*)buffer.data() + half_factory_size;
					unsigned char* common_buffer = (unsigned char*)buffer.data();

					if (offset == NULL || !read_4_byte(offset, size, (unsigned char*)buffer.data() + factory_size)
						|| size > factory_size - half_factory_size)
						return false;


					for (; offset < (unsigned char*)buffer.data() + half_factory_size + size;)
					{
						if (!read_1_byte(offset, id, (unsigned char*)buffer.data() + half_factory_size + size) ||
							!read_4_byte(offset, len, (unsigned char*)buffer.data() + half_factory_size + size))
							return false;

						switch (id)
						{
						case e_id_common_len:
						{
							if (!read_4_byte(offset, len, (unsigned char*)buffer.data() + factory_size) || len > half_factory_size ||
								!read_bytes(common_buffer, *factory_data.common_byte, len, (unsigned char*)buffer.data() + half_factory_size))
								return false;
							break;
						}

						case e_id_rand_byte:
						{
							if (len != e_rand_byte_size || !read_bytes(offset, rand_factory_byte, len, (unsigned char*)buffer.data() + half_factory_size + size))
								return false;
							break;
						}

						case e_id_encrypted_data:
						{
							if (!read_bytes(offset, *factory_data.ciphertext_byte, len, (unsigned char*)buffer.data() + half_factory_size + size))
								return false;
							break;
						}
						default:
						{
							return false;
							break;
						}
						}
					}

					boost::container::vector<hl::buffer_view> aad;
					aad.push_back(hl::buffer_view(rand_factory_byte.elems, rand_factory_byte.size()));
					aad.push_back(hl::buffer_view(factory_data.common_byte->data(), factory_data.common_byte->size()));

					size_t decrypt_size = hl::crypto::aes_256_gcm::double_decrypt_out_len(factory_data.ciphertext_byte->size());

					boost::shared_ptr<boost::container::vector<unsigned char> > decrypt_buffer = boost::make_shared<boost::container::vector<unsigned char> >();
					decrypt_buffer->resize(decrypt_size);

					size_t err = hl::crypto::aes_256_gcm::double_decrypt(factory_root_key.elems, hl::crypto::aes_256_gcm::e_key_len, factory_data.ciphertext_byte->data(),
						factory_data.ciphertext_byte->size(), decrypt_buffer->data(), decrypt_buffer->size(), aad);
					if (err == 0)
						return false;
					else
					{
						out_data[0] = hl::shared_buffer(factory_data.common_byte->data(), factory_data.common_byte->size(), factory_data.common_byte);;
						out_data[1] = hl::shared_buffer(decrypt_buffer->data(), decrypt_buffer->size(), decrypt_buffer);
					}

					factory_root_key.fill((unsigned char)0);
					rand_factory_byte.fill((unsigned char)0);
					return true;
				}

				void write(const hl::shared_buffer& factory_common, const hl::shared_buffer& factory_personal,
					const hl::strand::callback<void(bool)>& write_callback, const write_flash_fun& wf, size_t factory_size
				)
				{
					size_t half_factory_size = factory_size / 2;
					if (!factory_common.data() || factory_common.size() > half_factory_size || !factory_personal.data() || factory_personal.size() >= half_factory_size)
					{
						if (write_callback)
							write_callback(false);
						return;
					}

					boost::array<unsigned char, hl::crypto::aes_256_gcm::e_key_len> factory_root_key;
					boost::array<unsigned char, e_rand_byte_size> rand_factory_byte;
					if (!produce_key(rand_factory_byte, factory_root_key.elems))
					{
						if (write_callback)
							write_callback(false);
						return;
					}

					boost::container::vector<hl::buffer_view> aad;
					aad.push_back(hl::buffer_view(rand_factory_byte.elems, rand_factory_byte.size()));
					aad.push_back(hl::buffer_view(factory_common.data(), factory_common.size()));

					size_t size = hl::crypto::aes_256_gcm::double_encrypt_out_len(factory_personal.size());
					if (size >= half_factory_size)
					{
						if (write_callback)
							write_callback(false);
						return;
					}

					boost::shared_ptr<boost::container::vector<unsigned char> > buf = boost::make_shared< boost::container::vector<unsigned char> >();
					buf->reserve(factory_personal.size() + half_factory_size + 1024);

					buf->insert(buf->end(), (unsigned char*)factory_common.data(), (unsigned char*)factory_common.data() + factory_common.size());
					buf->resize(half_factory_size + 4);

					unsigned int len = factory_common.size();
					write_data(*buf, &len, sizeof(len), e_id_common_len);
					write_data(*buf, rand_factory_byte.elems, e_rand_byte_size, e_id_rand_byte);
					unsigned char* encrypt_buffer = buf->data() + buf->size() + 5;
					write_data(*buf, NULL, size, e_id_encrypted_data);

					size_t err = hl::crypto::aes_256_gcm::double_encrypt(factory_root_key.elems, hl::crypto::aes_256_gcm::e_key_len, factory_personal.data(), factory_personal.size(), encrypt_buffer, size, aad);
					if (err == 0)
					{
						if (write_callback)
							write_callback(false);
						return;
					}

					unsigned int s_size = buf->size() - half_factory_size;
					std::copy((unsigned char*)&s_size, (unsigned char*)&s_size + sizeof(s_size), buf->data() + half_factory_size);

					if (buf->size() > factory_size)
					{
						if (write_callback)
							write_callback(false);
						return;
					}
					else
					{
						factory_root_key.fill((unsigned char)0);
						rand_factory_byte.fill((unsigned char)0);
						write_flash::instance().write(wf, write_callback, hl::shared_buffer(buf->data(), buf->size(), buf), e_factory_param);
					}
				}
			};

			namespace user_store
			{
				enum
				{
					e_id_seq = 1,
					e_id_rand_byte,
					e_id_encrypted_data
				};

				hl::shared_buffer gzip_compress(const hl::shared_buffer& data)
				{
					if (data.data() == NULL || data.size() == 0)
					{
						return hl::shared_buffer();
					}

					unsigned int compress_size = compressBound(data.size());

					boost::shared_ptr<boost::container::vector<unsigned char> > compress_buffer = boost::make_shared<boost::container::vector<unsigned char> >();

					compress_buffer->resize(compress_size + 4);
					*(unsigned int*)compress_buffer->data() = data.size();

					unsigned long olen = compress_size;
					int err = compress(compress_buffer->data() + 4, &olen, (const Bytef*)data.data(), data.size());
					if (err != Z_OK)
						return hl::shared_buffer();

					return hl::shared_buffer(compress_buffer->data(), olen + 4, compress_buffer);
				}

				hl::shared_buffer gzip_decompress(const hl::shared_buffer& data)
				{
					if (data.data() == NULL || data.size() == 0)
					{
						return hl::shared_buffer();
					}

					boost::shared_ptr<boost::container::vector<unsigned char> > decompress_buffer = boost::make_shared<boost::container::vector<unsigned char> >();

					unsigned int decompress_buffer_size = *(unsigned int*)data.data();
					if (decompress_buffer_size > 10 * 1024 * 1024)
						return hl::shared_buffer();
					if (decompress_buffer_size > 10 * 1024 * 1024)
						return hl::shared_buffer();

					decompress_buffer->resize(decompress_buffer_size);

					uLong olen = (uLong)decompress_buffer_size;
					int err = uncompress(decompress_buffer->data(), &olen, (const Bytef*)data.data() + 4, data.size() - 4);

					if (err != Z_OK)
						return hl::shared_buffer();

					return hl::shared_buffer(decompress_buffer->data(), decompress_buffer->size(), decompress_buffer);
				}

				unsigned long long mast_data(store_data& user_data, const read_flash_fun& read_flash, boost::array<unsigned char, e_rand_byte_size>& rand_byte, e_param_type area, size_t user_size)
				{
					unsigned char id = 0;
					unsigned int len = 0;
					unsigned int size = 0;
					unsigned long long seq = 0;

					boost::container::vector<unsigned char> buf;
					buf.resize(user_size);

					read_flash(buf.data(), buf.size(), area);

					unsigned char* offset = buf.data();

					if (offset == NULL || !read_4_byte(offset, size, (unsigned char*)buf.data() + user_size) || size > user_size)
						return ULLONG_MAX;

					unsigned char* offset_end = buf.data() + size;

					for (; offset < offset_end;)
					{
						if (!read_1_byte(offset, id, offset_end) ||
							!read_4_byte(offset, len, offset_end))
							return ULLONG_MAX;

						switch (id)
						{
						case e_id_seq:
						{
							if (!read_8_byte(offset, seq, offset_end))
								return ULLONG_MAX;
							break;
						}

						case e_id_rand_byte:
						{
							if (len != e_rand_byte_size || !read_bytes(offset, rand_byte, len, offset_end))
								return ULLONG_MAX;
							break;
						}

						case e_id_encrypted_data:
						{
							if (!read_bytes(offset, *user_data.ciphertext_byte, len, offset_end))
								return ULLONG_MAX;
							break;
						}

						default:
						{
							return ULLONG_MAX;
							break;
						}
						}
					}

					return seq;
				}

				bool read_data(hl::shared_buffer& out_data, boost::array<unsigned char, hl::crypto::aes_256_gcm::e_key_len>& root_key,
					boost::array<unsigned char, e_rand_byte_size>& rand_byte, unsigned long long& seq, store_data& user_data)
				{
					boost::container::vector<hl::buffer_view> aad;
					aad.push_back(hl::buffer_view((unsigned char*)&seq, sizeof(seq)));
					aad.push_back(hl::buffer_view((unsigned char*)rand_byte.elems, e_rand_byte_size));

					size_t decryot_size = hl::crypto::aes_256_gcm::double_decrypt_out_len(user_data.ciphertext_byte->size());

					boost::shared_ptr<boost::container::vector<unsigned char> > decrypt_buffer = boost::make_shared<boost::container::vector<unsigned char> >();
					decrypt_buffer->resize(decryot_size);

					size_t err = hl::crypto::aes_256_gcm::double_decrypt(root_key.elems, hl::crypto::aes_256_gcm::e_key_len, user_data.ciphertext_byte->data(),
						user_data.ciphertext_byte->size(), decrypt_buffer->data(), decrypt_buffer->size(), aad);
					if (err > 0)
					{
						hl::shared_buffer src_buffer = hl::shared_buffer(decrypt_buffer->data(), decrypt_buffer->size(), decrypt_buffer);

						/*out_data[2] = gzip_decompress(src_buffer);
						if (!out_data[2].data() && !out_data[2].size())
						{
							out_data[2] = src_buffer;
						}*/
						out_data = src_buffer;

						//++seq;
						return true;
					}

					return false;
				}

				bool read(boost::array<hl::shared_buffer, 3>& out_data, const read_flash_fun& read_flash, size_t user_size,
					boost::array<unsigned char, hl::crypto::aes_256_gcm::e_key_len>& root_key,
					boost::array<unsigned char, e_rand_byte_size>& rand_byte, e_param_type& area, unsigned long long& seq
				)
				{
					store_data user_left_data;
					store_data user_right_data;
					boost::array<unsigned char, e_rand_byte_size> rand_left_byte;
					boost::array<unsigned char, e_rand_byte_size> rand_right_byte;
					hl::shared_buffer left_buffer;
					hl::shared_buffer right_buffer;
					unsigned long long left_seq = 0;
					unsigned long long right_seq = 0;

					left_seq = mast_data(user_left_data, read_flash, rand_left_byte, e_user_param_left, user_size);
					if (left_seq != ULLONG_MAX)
					{
						if (!read_data(left_buffer, root_key, rand_left_byte, left_seq, user_left_data))
						{
							std::cout << __FUNCTION__ << ":" << __LINE__ << "  [flash_store]left data error\n";
							left_seq = ULLONG_MAX;
						}
					}
					else
						std::cout << __FUNCTION__ << ":" << __LINE__ << "  [flash_store]left data size error\n";

					right_seq = mast_data(user_right_data, read_flash, rand_right_byte, e_user_param_right, user_size);
					if (right_seq != ULLONG_MAX)
					{
						if (!read_data(right_buffer, root_key, rand_right_byte, right_seq, user_right_data))
						{
							std::cout << __FUNCTION__ << ":" << __LINE__ << "  [flash_store]right data error\n";
							right_seq = ULLONG_MAX;
						}
					}
					else
						std::cout << __FUNCTION__ << ":" << __LINE__ << " [flash_store]right data size error\n";

					if (left_seq != ULLONG_MAX && right_seq != ULLONG_MAX)
					{
						if (left_seq >= right_seq)
						{
							seq = left_seq;
							area = e_user_param_right;
							rand_byte = rand_left_byte;
							out_data[2] = left_buffer;
						}
						else
						{
							seq = right_seq;
							area = e_user_param_left;
							rand_byte = rand_right_byte;
							out_data[2] = right_buffer;
						}
						seq++;
					}
					else if (right_seq == ULLONG_MAX && left_seq != ULLONG_MAX)
					{
						std::cout << __FUNCTION__ << ":" << __LINE__ << " [flash_store]read right data error��use left data!!!\n";
						seq = left_seq;
						area = e_user_param_right;
						rand_byte = rand_left_byte;
						out_data[2] = left_buffer;
						seq++;
					}
					else if (left_seq == ULLONG_MAX && right_seq != ULLONG_MAX)
					{
						std::cout << __FUNCTION__ << ":" << __LINE__ << " [flash_store]read left data error, use right data!!!\n";
						seq = right_seq;
						area = e_user_param_left;
						rand_byte = rand_right_byte;
						out_data[2] = right_buffer;
						seq++;
					}
					else
					{
						std::cout << __FUNCTION__ << ":" << __LINE__ << "  [flash_store]left and right data error\n";
						return false;
					}

					return true;
				}

				void write(const hl::shared_buffer& user_personal, const hl::strand::callback<void(bool)>& write_result,
					const write_flash_fun& wf, size_t user_size, boost::array<unsigned char, hl::crypto::aes_256_gcm::e_key_len> root_key,
					boost::array<unsigned char, e_rand_byte_size> rand_byte, e_param_type area, unsigned long long seq
				)
				{
					if (!user_personal.data() || user_personal.size() > user_size)
					{
						if (write_result)
							write_result(false);
						return;
					}

					boost::container::vector<hl::buffer_view> aad;
					aad.push_back(hl::buffer_view((unsigned char*)&seq, sizeof(seq)));
					aad.push_back(hl::buffer_view((unsigned char*)rand_byte.elems, e_rand_byte_size));

					hl::shared_buffer compress = user_personal;//gzip_compress(user_personal);
					if (!compress.data())
					{
						if (write_result)
							write_result(false);
						return;
					}

					size_t size = hl::crypto::aes_256_gcm::double_encrypt_out_len(compress.size());
					if (size > user_size)
					{
						if (write_result)
							write_result(false);
						return;
					}

					boost::shared_ptr<boost::container::vector<unsigned char> > buf = boost::make_shared< boost::container::vector<unsigned char> >();
					buf->reserve(user_personal.size() + 1024);

					unsigned int buf_size;
					buf->insert(buf->end(), (unsigned char*)&buf_size, (unsigned char*)&buf_size + sizeof(buf_size));
					write_data(*buf, (unsigned char*)&seq, sizeof(seq), e_id_seq);
					write_data(*buf, rand_byte.elems, e_rand_byte_size, e_id_rand_byte);
					unsigned char* encrypt_buffer = buf->data() + buf->size() + 5;
					write_data(*buf, NULL, size, e_id_encrypted_data);
					*(unsigned int*)buf->data() = buf->size();

					size_t err = hl::crypto::aes_256_gcm::double_encrypt(root_key.elems, hl::crypto::aes_256_gcm::e_key_len, compress.data(), compress.size(), encrypt_buffer, size, aad);
					if (err == 0)
					{
						if (write_result)
							write_result(false);
						return;
					}

					if (buf->size() > user_size)
					{
						if (write_result)
							write_result(false);
						return;
					}

					write_flash::instance().write(wf, write_result, hl::shared_buffer(buf->data(), buf->size(), buf), area);
				}
			};

			class cache : public hl::strand::cpu
			{
				bool _can_write;
				boost::container::deque<hl::strand::callback<void(bool)> > _cbs;
				boost::asio::steady_timer _timer;
				hl::shared_buffer _write_buffer;
				write_flash_fun _write_flash_fun;
				e_param_type _area;
				boost::array<unsigned char, hl::crypto::aes_256_gcm::e_key_len> _root_key;
				boost::array<unsigned char, e_rand_byte_size> _rand_byte;
				unsigned long long _seq;
				size_t _user_size;

				void callback(bool result, const boost::container::deque<hl::strand::callback<void(bool)> >& cbs)
				{
					for (BOOST_AUTO(it, cbs.begin()); it != cbs.end(); ++it)
					{
						if (*it)
							(*it)(result);
					}

					if (result)
					{
						if (_area == e_user_param_left)
						{
							_area = e_user_param_right;
							++_seq;
						}
						else
						{
							_area = e_user_param_left;
							++_seq;
						}
					}

					_timer.expires_from_now(std::chrono::seconds(1));
					_timer.async_wait(HL_STRAND_BIND(&cache::on_timer, this));
				}

				void on_timer()
				{
					_can_write = true;
					try_to_write();
				}

				void try_to_write()
				{
					if (_can_write && _write_buffer.size())
					{
						_can_write = false;
						user_store::write(_write_buffer, HL_STRAND_BIND(&cache::callback, this, std::placeholders::_1, _cbs), _write_flash_fun, _user_size, _root_key, _rand_byte, _area, _seq);
						_write_buffer.reset();
						_cbs.clear();
					}
				}
			public:
				cache() : _can_write(true), _timer(get_strand()), _area(e_user_param_left), _seq(0), _user_size(0)
				{
				}

				bool read(boost::array<hl::shared_buffer, 3>& out_data, read_flash_fun rf, size_t user_size)
				{
					if (!user_store::read(out_data, rf, user_size, _root_key, _rand_byte, _area, _seq))
					{
						produce_key(_rand_byte, _root_key.elems);
						return false;
					}
					return true;
				}

				void write(const hl::shared_buffer& buf, const hl::strand::callback<void(bool)>& write_back, write_flash_fun wf, size_t user_size)
				{
					HL_STRAND_ENSURE(&cache::write, this, buf, write_back, wf, user_size);

					_user_size = user_size;
					_write_flash_fun = wf;
					_cbs.push_back(write_back);
					_write_buffer = buf;
					try_to_write();
				}
			};

			class impl : public hl::strand::cpu
			{
				bool _inited;
				hl::mutex _mutex;
				size_t _factory_size;
				size_t _user_size;
				cache _cache;
				write_flash_fun _write_flash_func;

			public:
				impl() : _inited(false), _factory_size(0), _user_size(0)
				{
				}

				boost::array<hl::shared_buffer, 3> init(const write_flash_fun& wf, const read_flash_fun& rf, size_t factory_size, size_t user_size)
				{
					boost::array<hl::shared_buffer, 3> out_data;
					{
						hl::mutex::scoped_lock lock(_mutex);
						if (_inited)
						{
							std::cout << __FUNCTION__ << ":" << __LINE__ << "  flash_store init again\n";
							return out_data;
						}
						_inited = true;
					}

					_factory_size = factory_size;
					_user_size = user_size;
					_write_flash_func = wf;

					if (!factory_store::read(out_data, rf, factory_size))
						std::cout << __FUNCTION__ << ":" << __LINE__ << "  factory datas have been tampered\n";

					if (!_cache.read(out_data, rf, user_size))
						std::cout << __FUNCTION__ << ":" << __LINE__ << "  user datas have been tampered\n";

					return out_data;
				}

				void flash_write_factory(const hl::shared_buffer& factory_common, const hl::shared_buffer& factory_personal, const hl::strand::callback<void(bool)>& write_callback)
				{
					HL_STRAND_ENSURE(&impl::flash_write_factory, this, factory_common, factory_personal, write_callback);

					if (!_inited)
					{
						std::cout << __FUNCTION__ << ":" << __LINE__ << "  Without init!!!\n";
						if (write_callback)
							write_callback(false);
						return;
					}

					factory_store::write(factory_common, factory_personal, write_callback, _write_flash_func, _factory_size);
				}

				void flash_write_user(const hl::shared_buffer& user_personal, const hl::strand::callback<void(bool)>& write_callback)
				{
					HL_STRAND_ENSURE(&impl::flash_write_user, this, user_personal, write_callback);

					if (!_inited)
					{
						std::cout << __FUNCTION__ << ":" << __LINE__ << "  Without init!!!\n";
						if (write_callback)
							write_callback(false);
						return;
					}

					_cache.write(user_personal, write_callback, _write_flash_func, _user_size);
				}

				static impl& instance()
				{
					static impl s_impl;
					return s_impl;
				}
			};
		}

		boost::array<hl::shared_buffer, 3> init(const write_flash_fun& write_flash_func, const read_flash_fun& read_flash_func, size_t flash_factory_size, size_t flash_user_size)
		{
			return __detail::impl::instance().init(write_flash_func, read_flash_func, flash_factory_size, flash_user_size);
		}

		void write_factory(const hl::shared_buffer& factory_common, const hl::shared_buffer& factory_personal, const hl::strand::callback<void(bool)>& write_callback)
		{
			return __detail::impl::instance().flash_write_factory(factory_common, factory_personal, write_callback);
		}

		void write_user(const hl::shared_buffer& user_personal, const hl::strand::callback<void(bool)>& write_callback)
		{
			return __detail::impl::instance().flash_write_user(user_personal, write_callback);
		}
	}
}

void test()
{

}
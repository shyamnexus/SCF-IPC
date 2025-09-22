#pragma once
#include <iostream>
#include <string>
#include <cctype>
#include <sstream>
#include <openssl/conf.h>
#include <openssl/x509v3.h>
#include <openssl/pem.h>
#include <openssl/rand.h>
#include <boost/typeof/typeof.hpp>
#include <boost/function.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/algorithm/hex.hpp>
#include <boost/container/vector.hpp>
#include <boost/format.hpp>
#include <boost/asio/ip/address.hpp>
#include <hl/mutex.h>
#include <hl/ipchg_notify.h>
#include <hl/strand.h>
#include <hl/certificate_upload.h>
#include <app_interface/app_interface.h>
#include <boost/algorithm/string.hpp>
#include <sl/scope_exit.h>

#ifdef _MSC_VER
#include <WS2tcpip.h>
#pragma comment(lib,"ws2_32.lib")
extern "C"
{
#include <openssl/applink.c>
};
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ddns/detail/dyndns/detail/dyndns.h>
#include <upnp_client/upnp_client.h>
#endif // _MSC_VER

namespace hl
{
	namespace certificate
	{
		namespace __detail
		{
			static const char* CERT_ISSUER = "C=CN, O=SE, CN=SERVER";
			static const char* CERT_SUBJECT = "C=CN, O=SE, CN=DEFAULT";

			inline boost::shared_ptr<X509_NAME> parse_name(const char *cp, long chtype)
			{
				char *work;
				X509_NAME *n;

				n = X509_NAME_new();
				if (n == NULL)
					return boost::shared_ptr<X509_NAME>();
				work = OPENSSL_strdup(cp);
				if (work == NULL)
					goto err;

				while (*cp) {
					char *bp = work;
					char *typestr = bp;
					unsigned char *valstr;
					int nid;

					/* Collect the type */
					for (; *cp && *cp != '='; *bp++ = *cp++);
					*bp++ = '\0';
					++cp;

					/* Collect the value. */
					valstr = (unsigned char *)bp;
					for (; *cp && *cp != ','; *bp++ = *cp++);
					*bp++ = '\0';
					if (*cp != '\0')
						cp += 2;

					/* Parse */
					nid = OBJ_txt2nid(typestr);
					if (nid == NID_undef) {
						continue;
					}
					if (*valstr == '\0') {
						continue;
					}
					if (!X509_NAME_add_entry_by_NID(n, nid, chtype,
						valstr, (int)strlen((char *)valstr),
						-1, 0))
						goto err;
				}

				OPENSSL_free(work);
				return boost::shared_ptr<X509_NAME>(n, X509_NAME_free);

			err:
				X509_NAME_free(n);
				OPENSSL_free(work);
				return boost::shared_ptr<X509_NAME>();
			}

			inline boost::shared_ptr<EVP_PKEY> generate_key()
			{
				RSA *rsa = RSA_new();
				BIGNUM* bne = BN_new();
				BN_set_word(bne, RSA_F4);
				RSA_generate_key_ex(rsa, 3072, bne, NULL);
				EVP_PKEY * pkey = EVP_PKEY_new();
				if (!EVP_PKEY_set1_RSA(pkey, rsa))
				{
					CE_DBG("Unable to generate 3072-bit RSA key.");
					EVP_PKEY_free(pkey);
					RSA_free(rsa);
					BN_free(bne);
					return boost::shared_ptr<EVP_PKEY>();
				}

				RSA_free(rsa);
				BN_free(bne);
				return boost::shared_ptr<EVP_PKEY>(pkey, EVP_PKEY_free);
			}

			inline int add_ext(X509 *cert, int nid, const char *value)
			{
				X509_EXTENSION *ex;
				X509V3_CTX ctx;

				X509V3_set_ctx_nodb(&ctx);
				X509V3_set_ctx(&ctx, cert, cert, NULL, NULL, 0);
				ex = X509V3_EXT_conf_nid(NULL, &ctx, nid, (char*)value);
				if (!ex)
					return 0;

				X509_add_ext(cert, ex, -1);
				X509_EXTENSION_free(ex);
				return 1;
			}

			inline std::string makeup_subject_alt_name(std::vector<std::string> &ip_map)
			{
				std::string ip_list;
				
				if (ip_map.empty())
					return std::string();

				for (auto& ip : ip_map)
				{
					if(ip.size())
						ip_list += (",IP:" + ip);
				}
				
				if (ip_list.size() > 0)
					return ip_list.substr(1);
				else
					return std::string();
			}

			inline boost::shared_ptr<X509> gen_selfsign_cert(std::string cert_issure, 
				EVP_PKEY * pcakey, std::vector<std::string> &ip_map, EVP_PKEY *pkey, bool is_regular, long time_offset)
			{
				X509 * x509 = X509_new();
				if (!x509)
				{
					CE_DBG("Unable to create X509 structure.");
					return boost::shared_ptr<X509>();
				}

				BIGNUM* btmp = BN_new();
				if (btmp == NULL)
				{
					CE_DBG("Error to BN_new.");
					X509_free(x509);
					return boost::shared_ptr<X509>();
				}

				BN_rand(btmp, 159, BN_RAND_TOP_ANY, BN_RAND_BOTTOM_ANY);
				BN_to_ASN1_INTEGER(btmp, X509_get_serialNumber(x509));
				BN_free(btmp);

				X509_set_version(x509, 2);
				X509_gmtime_adj(X509_get_notBefore(x509), 0 - time_offset);
				if (is_regular)
					X509_gmtime_adj(X509_get_notAfter(x509), 31536000L - time_offset);
				else
					X509_gmtime_adj(X509_get_notAfter(x509), 31536000L - time_offset);
					
				X509_set_pubkey(x509, pkey);
				BOOST_AUTO(subject, parse_name(CERT_SUBJECT, MBSTRING_ASC));
				X509_set_subject_name(x509, subject.get());
				BOOST_AUTO(issuer, parse_name(cert_issure.c_str(), MBSTRING_ASC));
				X509_set_issuer_name(x509, issuer.get());
				add_ext(x509, NID_key_usage, "digitalSignature,keyEncipherment");
				add_ext(x509, NID_basic_constraints, "critical,CA:FALSE");

				std::string ip_list = makeup_subject_alt_name(ip_map);
				if (!ip_list.empty())
					add_ext(x509, NID_subject_alt_name, ip_list.c_str());

				add_ext(x509, NID_ext_key_usage, "serverAuth");

				if (!X509_sign(x509, pcakey, EVP_sha256()))
				{
					CE_DBG("Error signing certificate.");
					X509_free(x509);
					return boost::shared_ptr<X509>();
				}
				return boost::shared_ptr<X509>(x509, X509_free);
			}

			inline boost::shared_ptr<X509> gen_ca_cert(EVP_PKEY * pcakey, long time_offset)
			{
				X509 * x509 = X509_new();
				if (!x509)
				{
					CE_DBG("Unable to create X509 structure.");
					return boost::shared_ptr<X509>();
				}

				//ASN1_INTEGER_set(X509_get_serialNumber(x509), 1);
				BIGNUM* btmp = BN_new();
				if (btmp == NULL)
				{
					CE_DBG("Error to BN_new.");
					X509_free(x509);
					return boost::shared_ptr<X509>();
				}
				BN_rand(btmp, 159, BN_RAND_TOP_ANY, BN_RAND_BOTTOM_ANY);
				BN_to_ASN1_INTEGER(btmp, X509_get_serialNumber(x509));
				BN_free(btmp);

				X509_set_version(x509, 2);
				X509_gmtime_adj(X509_get_notBefore(x509), 0 - time_offset);
				X509_gmtime_adj(X509_get_notAfter(x509), 315360000L - time_offset);
				X509_set_pubkey(x509, pcakey);
				BOOST_AUTO(issuer, parse_name(CERT_ISSUER, MBSTRING_ASC));
				X509_set_issuer_name(x509, issuer.get());
				X509_set_subject_name(x509, issuer.get());
				add_ext(x509, NID_basic_constraints, "CA:TRUE");
				add_ext(x509, NID_ext_key_usage, "serverAuth");

				if (!X509_sign(x509, pcakey, EVP_sha256()))
				{
					CE_DBG("Error signing certificate.");
					X509_free(x509);
					return boost::shared_ptr<X509>();
				}

				return boost::shared_ptr<X509>(x509, X509_free);
			}

			inline std::string generate_pwd()
			{
				unsigned char buf[16] = { 0 };
				RAND_bytes(buf, sizeof(buf));
				return boost::algorithm::hex(std::string((const char *)buf, sizeof(buf)));
			}

			inline bool cover_to_string(EVP_PKEY * pkey, X509 * x509, 
				std::string &key, std::string &cert, std::string &pwd)
			{
				pwd = generate_pwd();

				BUF_MEM *bio_buf;
				BOOST_AUTO(bio_out, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()),BIO_free_all));
				if (!bio_out)
					return 0;

				if (!PEM_write_bio_PrivateKey(bio_out.get(), pkey, EVP_aes_256_cbc(), (unsigned char*)pwd.data(), (int)pwd.size(), NULL, NULL))
					return 0;

				BIO_get_mem_ptr(bio_out.get(), &bio_buf);
				key = std::string(bio_buf->data, bio_buf->length);

				BIO_reset(bio_out.get());

				if (!PEM_write_bio_X509(bio_out.get(), x509))
					return 0;

				BIO_get_mem_ptr(bio_out.get(), &bio_buf);
				cert = std::string(bio_buf->data, bio_buf->length);

				return 1;
			}

			inline void subject_alt_names(const std::string& certificate, std::vector<std::string> &ip_map)
			{
				BOOST_AUTO(x509, pem_cert(certificate.c_str(), certificate.size()));
				if (x509.get())
				{
					GENERAL_NAMES* subjectAltNames = (GENERAL_NAMES*)X509_get_ext_d2i(x509.get(), NID_subject_alt_name, NULL, NULL);
					for (int i = 0; i < sk_GENERAL_NAME_num(subjectAltNames); i++)
					{
						GENERAL_NAME* gen = sk_GENERAL_NAME_value(subjectAltNames, i);
						if (gen->type == GEN_URI || gen->type == GEN_DNS || gen->type == GEN_EMAIL)
						{
							// 						ASN1_IA5STRING *asn1_str = gen->d.uniformResourceIdentifier;
							// 						std::string san = std::string((char*)ASN1_STRING_data(asn1_str), ASN1_STRING_length(asn1_str));
							// 						list.push_back(san);
						}
						else if (gen->type == GEN_IPADD)
						{
							unsigned char *p = gen->d.ip->data;
							if (gen->d.ip->length == 4)
							{
								std::stringstream ip;
								ip << (int)p[0] << '.' << (int)p[1] << '.' << (int)p[2] << '.' << (int)p[3];
								ip_map.emplace_back(ip.str());
							}
							else if (gen->d.ip->length == 16) //ipv6?
							{
								std::string ipv6_str;
								for (int j = 0; j < 8; j++)
								{
									char htmp[5] = { 0 };
									BIO_snprintf(htmp, sizeof(htmp), "%X", p[0] << 8 | p[1]);
									p += 2;
									ipv6_str += htmp;

									if (j != 7)
										ipv6_str += ":";
								}

								ip_map.emplace_back(ipv6_str);
							}
						}
						else
						{
							CE_DBG("Not implemented: parse sans.");
						}
					}
					GENERAL_NAMES_free(subjectAltNames);
				}
			}

			inline std::string read_file(const std::string& path)
			{
				unsigned char context[4096] = {};
				FILE* cafile = fopen(path.c_str(), "r");
				if (!cafile)
					return std::string();

				SL_SCOPE_EXIT{ fclose(cafile); };

				size_t len = fread(context, 1, 4096, cafile);
				if (!len)
					return std::string();

				std::string file_str = std::string((char*)context, len);

				return file_str;
			}

			inline boost::shared_ptr<X509> cert_read(const std::string& cert_path)
			{
				FILE* ca_cert = fopen(cert_path.c_str(), "r");
				if (!ca_cert)
					return NULL;

				SL_SCOPE_EXIT{ fclose(ca_cert); };

				X509* x509 = X509_new();
				BOOST_AUTO(x509_ptr, boost::shared_ptr<X509>(x509, X509_free));

				if (!PEM_read_X509(ca_cert, &x509, NULL, NULL))
					return NULL;

				return x509_ptr;
			}

			inline bool ipv6_cmp(const std::string &ip1, const std::string &ip2)
			{
				struct in6_addr addr1;
				struct in6_addr addr2;

				if (ip1 == ip2)
					return 1;

				int res1 = inet_pton(AF_INET6, ip1.c_str(), &addr1);
				if (res1 <= 0)
				{
					return 0;
				}

				int res2 = inet_pton(AF_INET6, ip2.c_str(), &addr2);
				if (res2 <= 0)
				{
					return 0;
				}

				if (memcmp(&addr1, &addr2, sizeof(struct in6_addr)) == 0)
					return 1;
				else
					return 0;

			}

			inline bool ips_is_include(std::vector<std::string> &ip_map, const hl::extern_ips2 &ips, const std::string& extern_ip)
			{
				bool is_include = true;
				int ipv6_count = 0;
				int lan_count = 0;
				int wan_count = 0;

				std::set<std::string> src_ip;
				for (auto& vip : ip_map)
					src_ip.emplace(boost::asio::ip::address::from_string(vip).to_string());

				for (auto& nip : ips.ips)
				{
					if (nip.size() && src_ip.find(nip) == src_ip.end() 
						&& std::string::npos == nip.find("127.0.0.1")
						&& std::string::npos == nip.find("10.10.")
						&& std::string::npos == nip.find("169.254."))
					{
						ip_map.insert(ip_map.begin(), nip);
						is_include = false;
					}
				}
				if(!extern_ip.empty())
				{
					if (src_ip.find(extern_ip) == src_ip.end())
					{
						ip_map.insert(ip_map.begin(), extern_ip);
						is_include = false;
					}
				}

				for(auto iter = ip_map.begin(); iter != ip_map.end(); )
				{
					if (std::string::npos != iter->find("127.0.0.1")
						|| std::string::npos != iter->find("10.10.")
						|| std::string::npos != iter->find("169.254."))
					{
						ip_map.erase(iter);
						is_include = false;
						continue;
					}
					else if (std::string::npos != iter->find("172.")
						|| std::string::npos != iter->find("192."))
					{
						lan_count++;
						if (lan_count > 5)
						{
							ip_map.erase(iter);
							is_include = false;
							continue;
						}
					}
					else if (std::string::npos != iter->find(":"))
					{
						ipv6_count++;
						if (ipv6_count > 3)
						{
							ip_map.erase(iter);
							is_include = false;
							continue;
						}
					}
					else
					{
						wan_count++;
						if (wan_count > 2 || iter->data() != extern_ip)
						{
							ip_map.erase(iter);
							is_include = false;
							continue;
						}
					}
					iter++;
				}

				return is_include;
			}


			struct certificate_info
			{
				std::string cert;
				std::string key;
				std::string pwd;
				hl::extern_ips2 ips;

				certificate_info()
				{

				}

				certificate_info(const std::string& cert, const std::string& key, const std::string& pwd, const hl::extern_ips2 &ips)
					: cert(cert), key(key), pwd(pwd), ips(ips)
				{

				}
			};

			class manager : public hl::strand::cpu
			{
				app_interface::param _param;
				hl::mutex _mutex;
				typedef hl::strand::callback<void(const certificate_info&)> notify_certificate_cb;
				std::map<std::string, notify_certificate_cb> _cert_notify_map;
				boost::shared_ptr<EVP_PKEY> _pcakey, _pkey;
				hl::extern_ips2 _ips;
				boost::asio::steady_timer _timer;
				boost::asio::steady_timer _timer2;
				std::string _extern_ip;
				boost::shared_ptr<void> _ipchg_notify_id;
				boost::shared_ptr<X509> _ca;
				bool _is_regular;
				bool _is_need_extern_ip;
				std::string _tls_file_path;
				std::string _regular_ca;
				std::string _regular_key;
				std::string _regular_pwd;
				long _time_offset;

				manager() : _timer(get_strand()), _timer2(get_strand()), _is_regular(0), _is_need_extern_ip(0), _time_offset(0)
				{
					init();
				}

				~manager()
				{
					hl::ipchg_notify::unregister_server(_ipchg_notify_id);
				}

				void init()
				{
					HL_STRAND_ENSURE(&manager::init, this);
					pretreat();
					start_check_time_and_ip_change_timer();
					if (_is_need_extern_ip)
						start_check_time_and_extern_ip_change_timer(10);
				}

				void start_check_time_and_ip_change_timer()
				{
					_timer.expires_after(boost::asio::chrono::seconds(10));
					_timer.async_wait(HL_STRAND_BIND(&manager::on_timer, this));
				}

				void start_check_time_and_extern_ip_change_timer(time_t seconds)
				{
					_timer2.expires_after(boost::asio::chrono::seconds(seconds));
					_timer2.async_wait(HL_STRAND_BIND(&manager::on_timer_extern_ip, this));
				}

				void on_timer()
				{
					hl::mutex::scoped_lock lock(_mutex);
					if (_param.is_default && _ips != hl::extern_ips2())
					{
						time_t now = (time(NULL) - 5 - _time_offset);
						boost::shared_ptr<X509> cert;
						if (!_is_regular)
						{
							cert = pem_cert(_param.default_cacert.c_str(), _param.default_cacert.size());
						}
						else
						{
							cert = pem_cert(_param.default_cert.c_str(), _param.default_cert.size());
						}

						int not_yet_valid = X509_cmp_time(X509_get0_notBefore(cert.get()), &now);
						int has_expired = X509_cmp_time(X509_get0_notAfter(cert.get()), &now);
						if (not_yet_valid > 0 || has_expired < 0)
						{
							generate_all_param();
							for (BOOST_AUTO(cn_iter, _cert_notify_map.begin()); cn_iter != _cert_notify_map.end(); cn_iter++)
							{
								cn_iter->second(certificate_info(_param.default_cert, _param.default_key, _param.default_pwd, _ips));
							}
						}
					}

					start_check_time_and_ip_change_timer();
				}

				void on_timer_extern_ip()
				{
#ifndef _WIN32
					upnp_client_name_spec::startUpnpSearch(HL_STRAND_BIND(&manager::search_cb, this, std::placeholders::_1,
						std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));
#endif
				}

				void set_param()
				{
					if (_is_regular && _param.is_default)
					{
						_param.default_cacert.clear();
						_param.default_cakey.clear();
						_param.default_capwd.clear();
						app_interface::set_param(_param);
						_param.default_cacert = _regular_ca;
						_param.default_cakey = _regular_key;
						_param.default_capwd = _regular_pwd;
					}
					else
						app_interface::set_param(_param);
				}

				void generate_selfsign_param(std::vector<std::string> &ip_map)
				{
					app_interface::get_mode(_is_regular, _is_need_extern_ip, _tls_file_path, _regular_pwd, _time_offset);

					if (_is_regular)
					{
						std::string cert_issure = subject_one_line(_ca.get());
						size_t pos = cert_issure.find_first_of("/");
						if (pos != std::string::npos)
							cert_issure = cert_issure.substr(0, pos);
						
						BOOST_AUTO(cert, gen_selfsign_cert(cert_issure, _pcakey.get(), ip_map, _pkey.get(), _is_regular, _time_offset));
						cover_to_string(_pkey.get(), cert.get(), _param.default_key, _param.default_cert, _param.default_pwd);
					}
					else
					{
						BOOST_AUTO(cert, gen_selfsign_cert(CERT_ISSUER, _pcakey.get(), ip_map, _pkey.get(), _is_regular, _time_offset));
						cover_to_string(_pkey.get(), cert.get(), _param.default_key, _param.default_cert, _param.default_pwd);
					}

					set_param();
				}

				void generate_all_param()
				{
					app_interface::get_mode(_is_regular, _is_need_extern_ip, _tls_file_path, _regular_pwd, _time_offset);

					std::vector<std::string> ip_map;
					subject_alt_names(_param.default_cert, ip_map);
					if (!_is_regular)
					{
						BOOST_AUTO(ca, gen_ca_cert(_pcakey.get(), _time_offset));
						cover_to_string(_pcakey.get(), ca.get(), _param.default_cakey, _param.default_cacert, _param.default_capwd);
						BOOST_AUTO(cert, gen_selfsign_cert(CERT_ISSUER, _pcakey.get(), ip_map, _pkey.get(), _is_regular, _time_offset));
						cover_to_string(_pkey.get(), cert.get(), _param.default_key, _param.default_cert, _param.default_pwd);
					}
					else
					{
						std::string cert_issure = subject_one_line(_ca.get());
						size_t pos = cert_issure.find_first_of("/");
						if (pos != std::string::npos)
							cert_issure = cert_issure.substr(0, pos);
						
						BOOST_AUTO(cert, gen_selfsign_cert(cert_issure, _pcakey.get(), ip_map, _pkey.get(), _is_regular, _time_offset));
						cover_to_string(_pkey.get(), cert.get(), _param.default_key, _param.default_cert, _param.default_pwd);
					}

					set_param();
				}

				void cert_cb(bool flag)
				{
					if (flag)
					{
						for (BOOST_AUTO(cn_iter, _cert_notify_map.begin()); cn_iter != _cert_notify_map.end(); cn_iter++)
						{
							cn_iter->second(certificate_info(_param.default_cert, _param.default_key, _param.default_pwd, _ips));
						}
					}
					else
					{
						for (BOOST_AUTO(cn_iter, _cert_notify_map.begin()); cn_iter != _cert_notify_map.end(); cn_iter++)
						{
							cn_iter->second(certificate_info(_param.user_cert, _param.user_key, _param.user_pwd, _ips));
						}
					}
				}

				bool verify_cert_chain(boost::shared_ptr<X509> ca_x509, boost::shared_ptr<X509> cert_x509)
				{
					EVP_PKEY *pubkey = X509_get_pubkey(ca_x509.get());
					if (pubkey == NULL)
						return 0;

					int result = X509_verify(cert_x509.get(),pubkey);
					EVP_PKEY_free(pubkey);

					if (result > 0)
						return 1;
					else
						return 0;
				}

				void pretreat()
				{
					hl::mutex::scoped_lock lock(_mutex);
					app_interface::get_param(_param);
					app_interface::get_mode(_is_regular, _is_need_extern_ip, _tls_file_path, _regular_pwd, _time_offset);

					if (_is_regular)
					{
						_param.default_capwd = _regular_pwd;
						_ca = cert_read(_tls_file_path + "ca.pem");
						_param.default_cacert = read_file(_tls_file_path + "ca.pem");
						if (_param.default_cacert.empty())
						{
							CE_DBG("_param.default_cacert read failed!");
							return;
						}
						_regular_ca = _param.default_cacert;

						_param.default_cakey = read_file(_tls_file_path + "key.pem");
						if (_param.default_cakey.empty())
						{
							CE_DBG("_param.default_cakey read failed!");
							return;
						}
						_regular_key = _param.default_cakey;
					}

					BOOST_AUTO(ca, pem_cert(_param.default_cacert.c_str(), _param.default_cacert.size()));
					BOOST_AUTO(cert, pem_cert(_param.default_cert.c_str(), _param.default_cert.size()));
					_pcakey = pem_key(_param.default_cakey.c_str(), _param.default_cakey.size(), _param.default_capwd);
					_pkey = pem_key(_param.default_key.c_str(), _param.default_key.size(), _param.default_pwd);

					if (ca.get() == NULL || cert.get() == NULL || _pcakey.get() == NULL || _pkey.get() == NULL \
						|| !X509_check_private_key(ca.get(), _pcakey.get()) || !X509_check_private_key(cert.get(), _pkey.get()) \
						|| x509_invalid_time(ca.get()) || x509_invalid_time(cert.get()) \
						|| !verify_cert_chain(ca, cert) || issuer_one_line(ca.get()) != CERT_ISSUER \
						|| issuer_one_line(cert.get()) != CERT_ISSUER || subject_one_line(cert.get()) != CERT_SUBJECT)
					{
						if(!_is_regular)
							_pcakey = generate_key();
						_pkey = generate_key();

						if (_pcakey.get() == NULL || _pkey.get() == NULL)
						{
							CE_DBG("generate_key failed!");
							return;
						}

						generate_all_param();
					}

					BOOST_AUTO(user_cert, pem_cert(_param.user_cert.c_str(), _param.user_cert.size()));
					BOOST_AUTO(user_key, pem_key(_param.user_key.c_str(), _param.user_key.size(),_param.user_pwd));
					if (user_key.get() == NULL || user_cert.get() == NULL || !X509_check_private_key(user_cert.get(), user_key.get()) || x509_invalid_time(cert.get()))
					{
						_param.user_cert.clear();
						_param.user_key.clear();
						_param.user_pwd.clear();
						_param.is_default = 1;
					}

					if (_is_need_extern_ip)
					{
#ifndef _WIN32
						upnp_client_name_spec::startUpnpSearch(HL_STRAND_BIND(&manager::search_cb, this, std::placeholders::_1,
							std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));
#endif
					}

					_ipchg_notify_id = hl::ipchg_notify::register_server(HL_STRAND_BIND(&manager::ip_change_notify_internal, &instance(), std::placeholders::_1));
				}

				void ip_change_notify_internal(const std::map<std::string, extern_ips> &ip)
				{
					hl::mutex::scoped_lock lock(_mutex);
					std::vector<std::string> ip_map;

					_ips = ip;
					subject_alt_names(_param.default_cert, ip_map);

					if (_param.is_default && !ips_is_include(ip_map, _ips, _extern_ip))
					{
						generate_selfsign_param(ip_map);
					}

					cert_cb(_param.is_default);
				}

				void search_cb(const std::string& ip, const std::string& port,
					const std::string& lc, const std::string& interip, const std::string& resp)
				{
					hl::mutex::scoped_lock lock(_mutex);
					std::string extern_ip = ip;
					CE_DBG("[startUpnpSearch]get extern_ip: %s", extern_ip.c_str());
					if (extern_ip.empty())
					{
						char extern_ip_ptr[16] = { 0 };
#ifndef _WIN32
						//DDNS_GetExternIP(DYNDNS_DNS_SERVER_NOIP, extern_ip_ptr);
#endif
						extern_ip = extern_ip_ptr;
						CE_DBG("startUpnpSearch failed! [DDNS_GetExternIP]get extern_ip: %s", extern_ip.c_str());
					}

					if (!extern_ip.empty())
					{
						if (extern_ip != _extern_ip)
						{
							_extern_ip = extern_ip;
							std::vector<std::string> ip_map;
							subject_alt_names(_param.default_cert, ip_map);

							if (_param.is_default && !ips_is_include(ip_map, _ips, _extern_ip))
							{
								CE_DBG("extern ip changed. selfsign again.");
								generate_selfsign_param(ip_map);
							}

							cert_cb(_param.is_default);
						}
					}
					else
					{
						start_check_time_and_extern_ip_change_timer(10);
						return;
					}

					start_check_time_and_extern_ip_change_timer(600);
				}

				void registering_internal(const std::string &server_name, const notify_certificate_cb &cb)
				{
					HL_STRAND_ENSURE(&manager::registering_internal, this, server_name, cb);
					hl::mutex::scoped_lock lock(_mutex);

					_cert_notify_map[server_name] = cb;
					if (!(_ips != hl::extern_ips2()))
						return;

					if (!_param.is_default)
					{
						cb(certificate_info(_param.user_cert, _param.user_key, _param.user_pwd, _ips));
					}
					else
					{
						cb(certificate_info(_param.default_cert, _param.default_key, _param.default_pwd, _ips));
					}
						
				}

				void unregistering_internal(const std::string &server_name)
				{
					HL_STRAND_ENSURE(&manager::unregistering_internal, this, server_name);

					hl::mutex::scoped_lock lock(_mutex);
					_cert_notify_map.erase(server_name);
				}

				upload_cert_code upload_internal(const std::string& cert = "", const std::string& key = "", const std::string& pwd = "",const std::string &cacert = "")
				{
					hl::mutex::scoped_lock lock(_mutex);

					if (cert.empty() && key.empty())
					{
						_param.user_cert.clear();
						_param.user_key.clear();
						_param.user_pwd.clear();
						_param.user_cacert.clear();
						set_param();

						return upload_success;
					}
					
					hl::certificate::upload_cert_code code{};

					std::vector<std::string> ip_map;
					subject_alt_names(cert, ip_map);
					
					if (!ip_map.empty())
					{
						for (auto& ip : _ips.ips)
						{
							for (auto& san : ip_map)
							{
								if (ip == san)
								{
									code = valid_san;
									break;
								}
							}
						}
						if (code != valid_san)
							return invalid_san;
					}
					
					code = hl::certificate::check_server_cert(cert, key, pwd, cacert);
					if (code != upload_success && code != unsafe_siganature)
						return code;
					else 
					{
						_param.user_pwd = generate_pwd();
						BUF_MEM *bio_buf;
						BOOST_AUTO(bio_out, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()), BIO_free_all));
						if (!bio_out.get())
							return upload_failed;

						BOOST_AUTO(pkey, pem_key(key.c_str(), key.size(), pwd));
						if (!PEM_write_bio_PrivateKey(bio_out.get(), pkey.get(), EVP_aes_256_cbc(), (unsigned char*)_param.user_pwd.c_str(), (int)_param.user_pwd.size(), NULL, NULL))
							return upload_failed;

						BIO_get_mem_ptr(bio_out.get(), &bio_buf);
						_param.user_key = std::string(bio_buf->data, bio_buf->length);
						_param.user_cert = cert;
						_param.user_cacert = cacert;

						set_param();
						return code;
					}
				}

				bool switching_internal(bool is_default)
				{
					hl::mutex::scoped_lock lock(_mutex);
					std::vector<std::string> ip_map;

					if (!is_default && (_param.user_cert.empty() ||_param.user_key.empty()||_param.user_pwd.empty()))
						return 0;

					if (_param.is_default == is_default)
						return 1;

					_param.is_default = is_default;
					subject_alt_names(_param.default_cert, ip_map);

					if (is_default && !(_ips != hl::extern_ips2()))
					{
						if (_is_need_extern_ip)
						{
							if (ip_map.end() != std::find(ip_map.begin(), ip_map.end(), _extern_ip))
							{
								set_param();
								return 1;
							}
						}
						else
						{
							set_param();
							return 1;
						}
					}

					if (is_default && !ips_is_include(ip_map, _ips, _extern_ip))
					{
						generate_selfsign_param(ip_map);
					}
					else
						set_param();
						
					cert_cb(is_default);

					return 1;
				}

				cert_info user_cert_info_internal()
				{
					hl::mutex::scoped_lock lock(_mutex);
					cert_info info;

					BOOST_AUTO(cert, pem_cert(_param.user_cert.c_str(), _param.user_cert.size()));
					if (cert.get())
					{
						info.issuer = issuer_one_line(cert.get());
						info.subject = subject_one_line(cert.get());
						get_certificate_time(cert.get(), info.not_before, info.not_after);
					}

					return info;
				}

				std::string get_ca_internal()
				{
					hl::mutex::scoped_lock lock(_mutex);

					if (_param.is_default)
						return _param.default_cacert;
					else
						return _param.user_cacert;
				}

				std::map<std::string,std::vector<cert_info> > get_all_cert_info_internal()
				{
					hl::mutex::scoped_lock lock(_mutex);

					return get_cert_info_buffer(_param.user_cacert,_param.user_cert);
				}

				static manager& instance()
				{
					static manager cm;
					return cm;
				}

			public:
				static bool switching(bool is_default)
				{
					return instance().switching_internal(is_default);
				}

				static upload_cert_code upload(const std::string& cert = "", const std::string& key = "", 
					const std::string& pwd = "", const std::string& cacert = "")
				{
					return instance().upload_internal(cert, key, pwd, cacert);
				}

				static void registering(const std::string &server_name, const notify_certificate_cb &cb)
				{
					instance().registering_internal(server_name, cb);
				}

				static void unregistering(const std::string &server_name)
				{
					instance().unregistering_internal(server_name);
				}

				static cert_info user_cert_info()
				{
					return instance().user_cert_info_internal();
				}

				static std::string get_ca()
				{
					return instance().get_ca_internal();
				}
				
				static std::map<std::string, std::vector<cert_info> > get_all_cert_info()
				{
					return instance().get_all_cert_info_internal();
				}
			};
		}

		using __detail::certificate_info;
		using __detail::manager;
	}
}


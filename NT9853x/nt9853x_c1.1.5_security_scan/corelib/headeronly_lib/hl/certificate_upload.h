#pragma once
#include <string>
#include <map>
#include <vector>
#include <boost/typeof/typeof.hpp>
#include <hl/pp.h>

#include <openssl/x509.h>

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 19)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __CE_DBG_I(const std::string& module, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%] : ") % module % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#endif

#define CE_DBG(...)  __CE_DBG_I("HL::CertManager", __LINE__, ##__VA_ARGS__)

namespace hl
{
	namespace certificate
	{
		namespace __detail
		{
			enum upload_cert_code
			{
				upload_failed = 0,
				upload_success,
				length_too_long,
				unsafe_siganature,
				cert_key_not_match,
				invalid_cert_time,
				invalid_private_key,
				invalid_cert,
				invalid_key_usage,
				invalid_cert_chain,
				invalid_cacert,
				invalid_cacert_time,
				valid_san,
				invalid_san
			};

			struct cert_info
			{
				std::string not_before;
				std::string not_after;
				std::string issuer;
				std::string subject;
			};

			inline bool x509_invalid_time(X509 *x)
			{
				time_t *ptime = NULL;

				if (X509_cmp_time(X509_get0_notAfter(x), ptime) >= 0 && X509_cmp_time(X509_get0_notBefore(x), ptime) <= 0)
					return 0;
				else
					return 1;
			}

			inline bool x509_unsafe_signature(X509 *x)
			{
#ifndef _XLR_DBG
				int mdnid, pknid;

				if (X509_get_signature_info(x, &mdnid, &pknid, NULL, NULL))
				{
					if (mdnid == 64)
						return 1;

					EVP_PKEY * public_key = X509_get_pubkey(x);
					int bits = EVP_PKEY_bits(public_key);
					EVP_PKEY_free(public_key);

					if ((pknid == 6 && bits < 2048) || (pknid == 408 && bits < 256))
						return 1;
				}
				else
					return 1;
#endif
				return 0;

			}

			inline std::string _subject_as_line(X509_NAME *subj_or_issuer)
			{
				BIO * bio_out = BIO_new(BIO_s_mem());
				X509_NAME_print(bio_out, subj_or_issuer, 0);
				BUF_MEM *bio_buf;
				BIO_get_mem_ptr(bio_out, &bio_buf);
				std::string issuer = std::string(bio_buf->data, bio_buf->length);
				BIO_free(bio_out);
				return issuer;
			}

			inline std::string issuer_one_line(X509* x509)
			{
				return _subject_as_line(X509_get_issuer_name(x509));
			}

			inline std::string subject_one_line(X509* x509)
			{
				return _subject_as_line(X509_get_subject_name(x509));
			}

			inline boost::shared_ptr<X509> pem_cert(const char *certstr, size_t certlen)
			{
				BOOST_AUTO(bio_mem, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()), BIO_free));
				BIO_write(bio_mem.get(), certstr, (int)certlen);
				X509* certX509 = PEM_read_bio_X509(bio_mem.get(), NULL, NULL, NULL);

				return boost::shared_ptr<X509>(certX509, X509_free);
			}

			inline boost::shared_ptr<EVP_PKEY> pem_key(const char *keystr, size_t keylen, const std::string &pwd)
			{
				BOOST_AUTO(keyBio, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()), BIO_free));
				BIO_write(keyBio.get(), keystr, (int)keylen);
				EVP_PKEY* pkey = PEM_read_bio_PrivateKey(keyBio.get(), NULL, NULL, (void*)pwd.c_str());

				return boost::shared_ptr<EVP_PKEY>(pkey, EVP_PKEY_free);
			}

			inline bool eof_file(BIO *bio)
			{
				char ch;
				while (BIO_read(bio, &ch, 1) == 1)
				{
					if ((ch == '\n') || (ch == '\r') || (ch == ' ') || (ch == '\t'))
						continue;
					else
						break;
				}

				if (BIO_eof(bio))
					return 1;

				int ofs = BIO_tell(bio);
				BIO_seek(bio, ofs - 1);
				return 0;
			}

			inline bool eof_mem(BIO *bio)
			{
				BUF_MEM *bptr;
				BIO_get_mem_ptr(bio, &bptr);

				if (bptr->data == NULL)
					return 1;

				if (bptr->length == 0)
				{
					bptr->data = NULL;
					BUF_MEM_free(bptr);
					return 1;
				}

				while ((*bptr->data == '\n') || (*bptr->data == '\r') || (*bptr->data == ' ') || (*bptr->data == '\t'))
				{
					bptr->data++;
					if (--bptr->length == 0)
					{
						bptr->data = NULL;
						BUF_MEM_free(bptr);
						return 1;
					}
				}

				return 0;
			}

			inline bool valid_chain(const std::string& cert)
			{
				if (cert.empty())
					return 0;

				BOOST_AUTO(bio_mem, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()), BIO_free));
				BIO_set_close(bio_mem.get(), BIO_NOCLOSE);
				BIO_write(bio_mem.get(), cert.c_str(), (int)cert.size());
				if (!bio_mem.get())
					return 0;

				boost::shared_ptr<X509>  prev_x509;
				while (!eof_mem(bio_mem.get()))
				{
					BOOST_AUTO(curent_x509, boost::shared_ptr<X509>(PEM_read_bio_X509(bio_mem.get(), NULL, NULL, NULL), X509_free));
					BOOST_AUTO(curent_pkey, boost::shared_ptr<EVP_PKEY>(X509_get_pubkey(curent_x509.get()), EVP_PKEY_free));

					if (!curent_x509.get() || hl::certificate::__detail::x509_invalid_time(curent_x509.get()))
						return 0;

					if (X509_check_ca(curent_x509.get()) && X509_get_version(curent_x509.get()) == 2 && (X509_check_ca(curent_x509.get()) != 1\
						|| !(X509_get_key_usage(curent_x509.get())&KU_KEY_CERT_SIGN)))
						return 0;

					if (prev_x509 && curent_pkey && !X509_verify(prev_x509.get(), curent_pkey.get()))
						return 0;

					if (X509_get_extension_flags(curent_x509.get()) & EXFLAG_SI)
					{
						if(!X509_verify(curent_x509.get(), curent_pkey.get()) \
							|| !eof_mem(bio_mem.get()))
							return 0;
						else
							return 1;
					}

					prev_x509 = curent_x509;
				}

				return 1;
			}

			inline upload_cert_code is_valid_cacert(const std::string &cacert)
			{
				BOOST_AUTO(bio_mem, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()), BIO_free));
				BIO_set_close(bio_mem.get(), BIO_NOCLOSE);
				BIO_write(bio_mem.get(), cacert.c_str(), (int)cacert.size());
				if (!bio_mem.get())
					return invalid_cacert;

				while (!eof_mem(bio_mem.get()))
				{					
					BOOST_AUTO(ca, boost::shared_ptr<X509>(PEM_read_bio_X509(bio_mem.get(), NULL, NULL, NULL), X509_free));
					if (!ca.get()) 
						return invalid_cacert;

					if (hl::certificate::__detail::x509_invalid_time(ca.get()))
						return invalid_cacert_time;
				}

				return upload_success;
			}

			inline upload_cert_code check(const std::string& cert, const std::string& key, const std::string& pwd, const std::string &cacert, bool is_ssl_server, bool peer_is_same_ca)
			{
				if (cert.size() > 10240 || key.size() > 10240 || pwd.size() > 10240 || cacert.size() > 10240)
					return length_too_long;

				std::string full_chain;
				BOOST_AUTO(cert_x509, __detail::pem_cert(cert.c_str(), cert.size()));
				BOOST_AUTO(pkey, __detail::pem_key(key.c_str(), key.size(), pwd));
				if (!cert_x509)
					return invalid_cert;

				if (!pkey)
					return invalid_private_key;

				if (__detail::x509_unsafe_signature(cert_x509.get()))
					return unsafe_siganature;

				if (!X509_check_private_key(cert_x509.get(), pkey.get()))
					return cert_key_not_match;

				if (__detail::x509_invalid_time(cert_x509.get()))
					return 	invalid_cert_time;

				if (is_ssl_server && X509_get_version(cert_x509.get()) == 2 && (!(X509_get_key_usage(cert_x509.get())&KU_KEY_AGREEMENT) || \
					!(X509_get_key_usage(cert_x509.get())&KU_KEY_ENCIPHERMENT)) && !(X509_get_extended_key_usage(cert_x509.get())&XKU_SSL_SERVER))
					return invalid_key_usage;

				if (!is_ssl_server && X509_get_version(cert_x509.get()) == 2 && !(X509_get_key_usage(cert_x509.get())&KU_DIGITAL_SIGNATURE) \
					&& !(X509_get_extended_key_usage(cert_x509.get())&XKU_SSL_CLIENT))
					return invalid_key_usage;

				if (peer_is_same_ca)
					full_chain = cert + cacert;
				else
					full_chain = cert;

				if (!valid_chain(full_chain))
					return invalid_cert_chain;

				if (!cacert.empty())
				{
					upload_cert_code ret = is_valid_cacert(cacert);
					if (ret != upload_success)
						return ret;
				}

				return upload_success;
			}

			inline int convert_ASN1TIME(ASN1_TIME *t, char* buf, size_t len)
			{
				int rc;
				BIO *b = BIO_new(BIO_s_mem());
				rc = ASN1_TIME_print(b, t);
				if (rc <= 0) {
					CE_DBG("ASN1_TIME_print failed or wrote no data.");
					BIO_free(b);
					return 0;
				}
				rc = BIO_gets(b, buf, (int)len);
				if (rc <= 0) {
					CE_DBG("BIO_gets call failed to transfer contents to buf.");
					BIO_free(b);
					return 0;
				}
				BIO_free(b);
				return rc;
			}

			inline bool get_certificate_time(X509 *cert, std::string &not_before_str, std::string &not_after_str)
			{
				ASN1_TIME *not_before = X509_get_notBefore(cert);
				ASN1_TIME *not_after = X509_get_notAfter(cert);
				char not_after_arr[128] = { 0 };
				int not_after_length = convert_ASN1TIME(not_after, not_after_arr, 128);
				if (not_after_length == 0)
					return 0;

				char not_before_arr[128] = { 0 };
				int not_before_length = convert_ASN1TIME(not_before, not_before_arr, 128);
				if (not_before_length == 0)
					return 0;

				not_before_str = std::string(not_before_arr, not_before_length);
				not_after_str = std::string(not_after_arr, not_after_length);

				return 1;
			}
			typedef std::function<bool(BIO*)> eof_func;
			inline bool get_cert_info(const boost::shared_ptr<BIO> &bio, std::vector<cert_info> &vec_info,eof_func eof)
			{
				while (!eof(bio.get()))
				{
					BOOST_AUTO(cert_x509, boost::shared_ptr<X509>(PEM_read_bio_X509(bio.get(), NULL, NULL, NULL), X509_free));
					if (!cert_x509.get())
						return 0;

					cert_info info;
					info.issuer = issuer_one_line(cert_x509.get());
					info.subject = subject_one_line(cert_x509.get());
					get_certificate_time(cert_x509.get(), info.not_before, info.not_after);

					vec_info.push_back(info);
				}

				if (!vec_info.empty())
					return 1;
				else
					return 0;
			}

		}
		using  __detail::upload_cert_code;
		using  __detail::cert_info;

		inline upload_cert_code check_server_cert(const std::string &cert, const std::string &key, const std::string &pwd, const std::string &cacert)
		{
			return __detail::check(cert, key, pwd, cacert, 1, 1);
		}

		inline upload_cert_code check_client_cert(const std::string &cert, const std::string &key, const std::string &pwd, const std::string &cacert, bool peer_is_same_ca)
		{
			if (cacert.empty())
				return __detail::invalid_cacert;
			else
				return __detail::check(cert, key, pwd, cacert, 0, peer_is_same_ca);
		}

		inline 	std::map<std::string, std::vector<cert_info> >get_cert_info_buffer(const std::string &cacert, const std::string &cert)
		{
			std::map<std::string, std::vector<cert_info> > map_cert_info;
			std::vector<cert_info> vec_cainfo, vec_cert_info;

			BOOST_AUTO(cabio_mem, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()), BIO_free));
			BIO_set_close(cabio_mem.get(), BIO_NOCLOSE);
			BIO_write(cabio_mem.get(), cacert.c_str(), (int)cacert.size());
			if (cabio_mem && __detail::get_cert_info(cabio_mem, vec_cainfo,__detail::eof_mem))
				map_cert_info["cacert"] = vec_cainfo;

			BOOST_AUTO(bio_mem, boost::shared_ptr<BIO>(BIO_new(BIO_s_mem()), BIO_free));
			BIO_set_close(bio_mem.get(), BIO_NOCLOSE);
			BIO_write(bio_mem.get(), cert.c_str(), (int)cert.size());
			if (bio_mem && __detail::get_cert_info(bio_mem, vec_cert_info,__detail::eof_mem))
				map_cert_info["cert"] = vec_cert_info;

			return map_cert_info;
		}

		inline 	std::map<std::string, std::vector<cert_info> >get_cert_info_file(const char* cacert_file, const char* cert_file)
		{
			std::map<std::string, std::vector<cert_info> > map_cert_info;
			std::vector<cert_info> vec_cainfo,vec_cert_info;

			BOOST_AUTO(cabio_file, boost::shared_ptr<BIO>(BIO_new_file(cacert_file, "r"), BIO_free));
			if (cabio_file && __detail::get_cert_info(cabio_file, vec_cainfo,__detail::eof_file))
				map_cert_info["cacert"] = vec_cainfo;

			BOOST_AUTO(bio_file, boost::shared_ptr<BIO>(BIO_new_file(cert_file, "r"), BIO_free));
			if (bio_file && __detail::get_cert_info(bio_file, vec_cert_info,__detail::eof_file))
				map_cert_info["cert"] = vec_cert_info;
				
			return map_cert_info;
		}
	}
}


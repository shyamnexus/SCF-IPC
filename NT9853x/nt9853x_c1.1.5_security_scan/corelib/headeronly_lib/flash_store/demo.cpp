#include <hl/version_check/boost_impl.h>
#include <hl/version_check/openssl_impl.h>
#include <hl/version_check/curl_impl.h>
#include <functional>
#include <stdio.h>
#include <flash_store.h>

FILE* file3;
FILE* file4;
FILE* file5;

static unsigned char gcm_ct[] = {
	0xf7, 0x26, 0x44, 0x13, 0xa8, 0x4c, 0x0e, 0x7c, 0xd5, 0x36, 0x86, 0x7e,
	0xb9, 0xf2, 0x17, 0x36
};

static unsigned char gcm_pt[] = {
	0xf5, 0x6e, 0x87, 0x05, 0x5b, 0xc3, 0x2d, 0x0e, 0xeb, 0x31, 0xb2, 0xea,
	0xcc, 0x2b, 0xf2, 0xa5, 0x05, 0x5b, 0xc3, 0x2d, 0x0e, 0xeb, 0x31, 0xb2, 
	0xf7, 0x26, 0x44, 0x13, 0xa8, 0x4c, 0x0e, 0x7c, 0xd5, 0x36, 0x86, 0x7e,
	0xf5, 0x6e, 0x87, 0x05, 0x5b, 0xc3, 0x2d, 0x0e, 0xeb, 0x31, 0xb2, 0xea,
	0xb9, 0xf2, 0x17, 0x36, 0xa8, 0x4c, 0x0e, 0x7c, 0xd5, 0x36, 0x86, 0x7e,
	0x7c, 0xd5, 0x36, 0x86
};

void write_callback(bool result)
{
	if (result)
		printf("write flash success!!!!");
	else
		printf("write flash fail!!!!");
}

void write_flash_func(void* buffer, size_t size,hl::flash_store::e_param_type type)
{
	if (type == hl::flash_store::e_factory_param)
	{
		file3 = fopen("./flash3.txt", "wb+");
		fwrite(buffer, 1, size, file3);
		fclose(file3);
		file3 = NULL;
	}
	else if (type == hl::flash_store::e_user_param_left)
	{
		file4 = fopen("./flash4.txt", "wb+");
		fwrite(buffer, 1, size, file4);
		fclose(file4);
		file4 = NULL;
	}
	else
	{
		file5 = fopen("./flash5.txt", "wb+");
		fwrite(buffer, 1, size, file5);
		fclose(file5);
		file5 = NULL;
	}
}

void read_flash_func(void* buffer, size_t size, hl::flash_store::e_param_type type)
{						
	if (type == hl::flash_store::e_factory_param)		
		fread(buffer, 1, size, file3);					
	else if (type == hl::flash_store::e_user_param_left)
		fread(buffer, 1, size, file4);					
	else												
		fread(buffer, 1, size, file5);				
}											
											
   											
int main(int argc, char** argv)				
{		
	file3 = fopen("./flash3.txt", "rb+");
	file4 = fopen("./flash4.txt", "rb+");
	file5 = fopen("./flash5.txt", "rb+");

	hl::shared_buffer sb1(gcm_ct, 16);
	//hl::shared_buffer sb2(gcm_pt, 60);

	boost::array<hl::shared_buffer, 3> buffer = hl::flash_store::init(std::bind(&write_flash_func, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), std::bind(&read_flash_func, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), 1024 * 1024, 1024 * 1024);

	//printf("plaintext2:\n");
	//BIO_dump_fp(stdout, (char*)buffer[0].data(), buffer[0].size());

	//printf("ciphertext3:\n");
	//BIO_dump_fp(stdout, (char*)buffer[1].data(), buffer[1].size());

	//printf("ciphertext4:\n");
	//BIO_dump_fp(stdout, (char*)buffer[2].data(), buffer[2].size());

	boost::container::vector<unsigned char> buf;
	buf.reserve(1024 * 1022);

	for (int i = 0; i <= 1024 * 1021; i += 64)
	{
		buf.insert(buf.end(), gcm_pt, gcm_pt + 64);
	}

	hl::shared_buffer sb2 = hl::shared_buffer(buf.data(), buf.size() / 2 - 1024, buf);
	hl::shared_buffer sb3 = hl::shared_buffer(buf.data(), buf.size(), buf);

	hl::flash_store::write_factory(sb1, sb2, HL_STRAND_BIND(&write_callback, std::placeholders::_1));
	for (;;)
	{
		for (int i = 0; i < 100; ++i)
		{
			*((char*)sb3.data() + 2) = i;
			hl::flash_store::write_user(sb3, HL_STRAND_BIND(&write_callback, std::placeholders::_1));
			ho::thread::sleep(10);
		}
	}

	while (1)
	{
		ho::thread::sleep(1000);
	}
	return 0;
}






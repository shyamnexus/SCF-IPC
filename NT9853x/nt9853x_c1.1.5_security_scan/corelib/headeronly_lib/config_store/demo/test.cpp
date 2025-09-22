#pragma warning(disable:4996)
#include "config_store.h"
#include <iostream>
// #include <stdio.h>
#include <fcntl.h>
#include <hl/version_check/boost_impl.h>
#include <windows.h>

struct TmpParam
{
	int a;
	int b;
};
namespace config_store
{
	size_t storage_block_size() //dev impl
{
	return 384 * 1024;
}

bool read_from_storage(bool main, void *buf, size_t size) //dev impl
{
	std::string file_name;
	if (main)
		file_name = "6.txt";
	else
		file_name = "8.txt";
	std::cout << "read_from_storage:" <<file_name<< std::endl;

	FILE *fp = fopen(file_name.c_str(), "r");
	int ret = fread(buf, 32, 1, fp);
	fflush(fp);
	fclose(fp);
	if (ret == 1)
		return 1;
	else
		return 0;
}

bool write_to_storage(bool main, const void *buf, size_t size)
{
	std::string file_name;
	if (main)
		file_name = "6.txt";
	else
		file_name = "8.txt";
	std::cout << "write_to_storage:" << file_name << std::endl;

	FILE *fp = fopen(file_name.c_str(), "w");
	int ret = fwrite(buf, 32,1, fp);
	fflush(fp);
	fclose(fp);
	if (ret == 1)
		return 1;
	else
		return 0;
}

}

void print_value(bool value)
{
	std::cout << value << std::endl;
}

int main()
{
	for (int i = 0; i < 10; i++)
	{
		TmpParam tm;
		tm.a = i;
		tm.b = i;
		hl::shared_buffer pdata = config_store::sync_read();
		if (pdata.data() == NULL)
			std::cout << "pdata=NULL" << std::endl;
		else
		{
			TmpParam *tmp1 = (TmpParam *)pdata.data();
			std::cout << "tmp1->a=" << tmp1->a << std::endl;
			std::cout << "tmp1->b=" << tmp1->b << std::endl ;
		}

		config_store::async_write(&tm, sizeof(TmpParam), print_value);
		Sleep(1000);

	}
	getchar();
	return 1;
}

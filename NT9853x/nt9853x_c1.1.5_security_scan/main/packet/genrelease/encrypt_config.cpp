#include <openssl/rand.h>
#include <hl/crypto/aes_256_gcm.h>
#include <hl/crypto/pseudo_rand_bytes.h>
#include <hl/smart_buffer.h>
#include <fstream>
#include <sstream>
#include <iostream>
#define CONFIG_RAND_BYTES_LENGTH 62

std::string EncryptConfig(const std::string& config_str, const std::string& two_rand_bytes)
{
	if (config_str.empty() || two_rand_bytes.empty())
		return std::string();

	std::string rand_bytes;
	rand_bytes.resize(CONFIG_RAND_BYTES_LENGTH);
	RAND_bytes((unsigned char*)rand_bytes.data(), rand_bytes.size());
	rand_bytes += two_rand_bytes;

	std::string root_key;
	root_key.resize(hl::crypto::aes_256_gcm::e_key_len);
	hl::crypto::pseudo_rand_bytes(rand_bytes.c_str(), rand_bytes.size(), (unsigned char*)root_key.data(), 
		root_key.size());

	std::vector<hl::buffer_view> aad;
	aad.emplace_back(rand_bytes);

	int out_length = hl::crypto::aes_256_gcm::double_encrypt_out_len(config_str.size());

	std::string out = rand_bytes.substr(0, CONFIG_RAND_BYTES_LENGTH);
	out.resize(out_length + rand_bytes.size() - two_rand_bytes.size());

	if (out_length != hl::crypto::aes_256_gcm::double_encrypt(root_key.data(), root_key.size(),
		config_str.c_str(), config_str.size(), (unsigned char*)out.data() + rand_bytes.size() - two_rand_bytes.size(),
		out_length, aad))
	{
		return std::string();
	}

	return out;
}


std::string getRandBytes(const char *configFile)
{
	std::ifstream fs(configFile, std::ios::binary);
    if (!fs.is_open())
    {
        std::cerr << "Not found config file.\n" << std::endl;
        return std::string();
    }

	std::string str;
	while (std::getline(fs, str))
    {
        if (str.empty() || (str[0] == '#'))
        {
            continue;
        }

        std::size_t start_pos, end_pos = str.find_first_of(";");
        if (end_pos == std::string::npos)
        {
            continue;
        }
		if (std::string::npos != str.find("PROGRAM_SIGN="))
        {
            start_pos = strlen("PROGRAM_SIGN=");
            std::string sub_str = str.substr(start_pos, end_pos - start_pos);
            if (sub_str.empty())
            {
                continue;
            }
			sub_str = sub_str.substr(4, 2);
			return sub_str;
        }
    }
	fs.close();
	return std::string();
}

int main(int argc, char **argv)
{
	std::ifstream infile(argv[1], std::ios::binary);

	if (!infile.is_open())
	{
		std::cerr << "Failed to open file.\n" << std::endl;
		return -1;
	}

	std::stringstream buffer;
	buffer << infile.rdbuf();
	infile.close();

	std::string randBytesStr = getRandBytes(argv[2]);
	std::string encrypt_str = EncryptConfig(buffer.str(), randBytesStr);
	if (encrypt_str.empty())
	{
		std::cerr << "encrypt failed!\n" << std::endl;
		return -1;
	}
	
	std::ofstream outfile(argv[1]);
	if (!outfile.is_open())
	{
		std::cerr << "Failed to open file.\n" << std::endl;
		return -1;
	}

	outfile << encrypt_str;
	outfile.close();
	return 0;
}
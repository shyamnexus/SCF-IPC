#ifndef PACKBITS_H 
#define PACKBITS_H

namespace onvif
{
    namespace client
    {
        // unsigned int packbits(unsigned char *src, unsigned char *dst, unsigned int n);
        // unsigned int unpackbits(unsigned char *outp, unsigned char *inp, unsigned int outlen, unsigned int inlen);
        int unPack_count(char Pack[], int count);

        int tiff6_PackBits(const unsigned char array[], int count, unsigned char Pack[]);
        int tiff6_unPackBits(char Pack[], int count, unsigned char array[] /*= NULL*/, int arraySize);

        int base64_64_to_bits(char* out, const char* in);
        void base64_bits_to_64(char *out, const unsigned char *in, int inlen);
    }
}


#endif

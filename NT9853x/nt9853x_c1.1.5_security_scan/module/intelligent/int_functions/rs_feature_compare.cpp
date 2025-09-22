#include "rs_feature_compare.h"

#define setbit(x,y) x|=(1<<y)
#define clrbit(x,y) x&=~(1<<y)

union _UintFloat {
    uint32_t u;
    float f;
};

float f16_f32(uint16_t f16)
{
    _UintFloat uf;
    uf.u = (((f16 >> 15) & 0x1) << 31) | ((((f16 >> 10) & 0x1f) - 15 + 127) << 23) | ((f16 & 0x3ff) << 13);
    return uf.f;
}

uint16_t f32_f16(float f32)
{
    
    if(f32 < 0 && f32 > -0.0001)
    {
        f32 = -0.0001;
    }
    else if(f32 >= 0 && f32 < 0.0001)
    {
        f32 = 0.0001;
    }

    _UintFloat uf;
    uf.f = f32;
    const uint32_t &bits = uf.u;
    uint16_t f16 = (((bits >> 31) & 0x1) << 15) | ((((bits >> 23) & 0xff) - 127 + 15) << 10) | ((bits & 0x7fffff) >> 13);
    return f16;
}

static const int bit1Cnt[] = {
    0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,1,2,2,3,2,3,3,4,2,3,3,4,3,4,4,5,
    1,2,2,3,2,3,3,4,2,3,3,4,3,4,4,5,2,3,3,4,3,4,4,5,3,4,4,5,4,5,5,6,
    1,2,2,3,2,3,3,4,2,3,3,4,3,4,4,5,2,3,3,4,3,4,4,5,3,4,4,5,4,5,5,6,
    2,3,3,4,3,4,4,5,3,4,4,5,4,5,5,6,3,4,4,5,4,5,5,6,4,5,5,6,5,6,6,7,
    1,2,2,3,2,3,3,4,2,3,3,4,3,4,4,5,2,3,3,4,3,4,4,5,3,4,4,5,4,5,5,6,
    2,3,3,4,3,4,4,5,3,4,4,5,4,5,5,6,3,4,4,5,4,5,5,6,4,5,5,6,5,6,6,7,
    2,3,3,4,3,4,4,5,3,4,4,5,4,5,5,6,3,4,4,5,4,5,5,6,4,5,5,6,5,6,6,7,
    3,4,4,5,4,5,5,6,4,5,5,6,5,6,6,7,4,5,5,6,5,6,6,7,5,6,6,7,6,7,7,8
};


static inline int sum_one_bit(uint8_t n)
{
    return bit1Cnt[n];
}


bool calcShortFeature(char *lfeat, int llen, char *sfeat, int slen)
{
    if (!lfeat || !sfeat)
        return false;
    if (llen != 2048 || slen != 64)
        return false;
    float *feature = (float *)lfeat;
    for(int i=0; i<512; i++)
    {
        if(feature[i] > 0)
        {
            setbit(sfeat[i/8],i%8);
        }
        else
        {
            clrbit(sfeat[i/8],i%8);
        }
    }
    return true;
}



bool float32_float16_Feature(char *f32feat, int f32len, char *f16feat, int f16len)
{
    if (!f32feat || !f16feat)
        return false;
    if (f32len != 2048 || f16len != 1024)
        return false;
    float *f32feature = (float *)f32feat;
    uint16_t *f16feature = (uint16_t *)f16feat;
    for(int i=0; i<512; i++)
    {
        f16feature[i] = f32_f16(f32feature[i]);
    }
    return true;
}



bool float16_float32_Feature(char *f16feat, int f16len, char *f32feat, int f32len)
{
    if (!f16feat || !f32feat)
        return false;
    if (f32len != 2048 || f16len != 1024)
        return false;
    float *f32feature = (float *)f32feat;
    uint16_t *f16feature = (uint16_t *)f16feat;
    for(int i=0; i<512; i++)
    {
        f32feature[i] = f16_f32(f16feature[i]);
    }
    return true;
}



float compareLongFeaturef32(char *feat1, int len1, char *feat2, int len2)
{
    if (!feat1 || !feat2)
        return false;
    if (len1 != len2 || len1 != 2048)
        return 0;
    float *feature1 = (float *)feat1;
    float *feature2 = (float *)feat2;
    float fMatchRate=0;
    for(int i=0; i<512; i++)
    {
        fMatchRate += feature1[i] * feature2[i];
    }
    return fMatchRate;
}



float compareLongFeaturef16(char *feat1, int len1, char *feat2, int len2)
{
    if (!feat1 || !feat2)
        return false;
    if (len1 != len2 || len1 != 1024)
        return 0;
    float feature1[512],feature2[512];
    float16_float32_Feature(feat1, 1024, (char *)feature1, 2048);
    float16_float32_Feature(feat2, 1024, (char *)feature2, 2048);
    float fMatchRate=0;
    for(int i=0; i<512; i++)
    {
        fMatchRate += feature1[i] * feature2[i];
    }
    return fMatchRate;
}



unsigned int compareShortFeature(const char *feat1, int len1, const char *feat2, int len2)
{
    if (!feat1 || !feat2 || len1 != len2 || len1 != 68)
        return 0;

    if (*(uint32_t *)feat1 != *(uint32_t *)feat2)
        return 0;

    int fMatchDim=0;
    for (int i = 4; i < 68; i++)
        fMatchDim += sum_one_bit(feat1[i] ^ feat2[i]);

    fMatchDim = 512 - fMatchDim;
    return fMatchDim;
}

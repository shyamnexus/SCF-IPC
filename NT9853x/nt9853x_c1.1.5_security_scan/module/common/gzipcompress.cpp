#include <stdio.h>
#include <math.h>
#include <zlib.h>
#include "aitools.h"
#include "boostsharedvector.h"
#include "gzipcompress.h"


namespace std_gzipCompress
{
    std::shared_ptr< std::vector<char> > gzipCompress(const char *in, ulong inBytes)
    {
        if (!in || inBytes == 0) {
            DEBUG("in=%p, inBytes=%lu\n", in, inBytes);
            return SharedCArray().d();
        }
    
        double ratio = sqrt(inBytes) / 45.0;
        uLong zlibMaxOut = compressBound(inBytes) + 16;
        uLong outBytes = inBytes / ratio;
        if (outBytes > zlibMaxOut)
            outBytes = zlibMaxOut;
    
        if (outBytes < 32)
            outBytes = 32;
    
        //DEBUG("ratio:%lf, outBytes:%lu, zlibMaxOut:%lu\n", ratio, outBytes, zlibMaxOut);
    
        SharedCArray out(outBytes);
    
        z_stream zInfo {};
        zInfo.zalloc = NULL;
        zInfo.zfree = NULL;
        zInfo.opaque = NULL;
    
        zInfo.next_in  = (Bytef *)in;
        zInfo.avail_in  = inBytes;
        zInfo.next_out = (Bytef *)out.data();
        zInfo.avail_out  = out.size();
    
        if (deflateInit2(&zInfo, Z_DEFAULT_COMPRESSION, Z_DEFLATED, MAX_WBITS + 16,
                        8, Z_DEFAULT_STRATEGY) != Z_OK) {
            DEBUG("deflateinit2 failed!\n");
            return SharedCArray().d();
        }
    
        while (zInfo.avail_in != 0 && zInfo.total_out < out.size()) {
            if (deflate(&zInfo, Z_NO_FLUSH) != Z_OK) {
                DEBUG("deflate failed!\n");
                deflateEnd(&zInfo);
                return SharedCArray().d();
            }
    
            if (zInfo.avail_out == 0 && zInfo.avail_in != 0) {
                int wPos = zInfo.next_out - (Bytef *)out.data();
                outBytes = zlibMaxOut;
                out.resize(outBytes);
                zInfo.next_out = (Bytef *)(out.data() + wPos);
                zInfo.avail_out = out.size() - wPos;
            }
        }
    
        int rc = 0;
        while (1) {
            if ((rc = deflate(&zInfo, Z_FINISH)) == Z_STREAM_END)
                break;
    
            if (rc != Z_OK) {
                if (rc == Z_BUF_ERROR) {
                    if (zInfo.avail_out == 0) {
                        int wPos = zInfo.next_out - (Bytef *)out.data();
                        outBytes = zlibMaxOut;
                        out.resize(outBytes);
                        zInfo.next_out = (Bytef *)(out.data() + wPos);
                        zInfo.avail_out = out.size() - wPos;
                        continue;
                    }
    
                    if (zInfo.avail_in == 0)
                        break;
                }
    
                DEBUG("deflate finish failed, rc=%d!\n", rc);
                deflateEnd(&zInfo);
                return SharedCArray().d();
            }
        }
    
        if (deflateEnd(&zInfo) != Z_OK)
            DEBUG("deflate end failed!\n");
    
        //DEBUG("inBytes=%lu, zInfo.total_out=%lu, out.size():%u\n", inBytes, zInfo.total_out, out.size());
    
        if (out.size() > zInfo.total_out)
            out.resize(zInfo.total_out);
    
        return out.d();
    }
    
    std::shared_ptr< std::vector<char> > gzipDecompress(const char *in, ulong inBytes)
    {
        ulong maxMem = 100 * 1024 * 1024;
    
        if (inBytes == 0) {
            DEBUG("in=%p, inBytes=%lu\n", in, inBytes);
            return SharedCArray().d();
        }
    
        ulong outBytes = inBytes * 3;
        if (outBytes > maxMem)
            outBytes = maxMem;
    
        SharedCArray out(outBytes);
    
        z_stream zInfo {};
        zInfo.zalloc = NULL;
        zInfo.zfree = NULL;
        zInfo.opaque = NULL;
        zInfo.next_in = (Bytef *)in;
        zInfo.avail_in = inBytes;
        zInfo.next_out = (Bytef *)out.data();
        zInfo.avail_out = out.size();
    
        if (inflateInit2(&zInfo, MAX_WBITS + 16) != Z_OK) {
            DEBUG("inflateInit2 failed!\n");
            return SharedCArray().d();
        }
    
        int rc = 0;
        while (zInfo.total_out < out.size() && zInfo.total_in < inBytes) {
            if ((rc = inflate(&zInfo, Z_NO_FLUSH)) == Z_STREAM_END)
                break;
    
            if (rc == Z_OK) {
                int wPos = zInfo.next_out - (Bytef *)out.data();
                if (out.size() >= maxMem) {
                    DEBUG("inflate failed, mem not enough, maxMem=%lu\n", maxMem);
                    inflateEnd(&zInfo);
                    return SharedCArray().d();
                }
    
                outBytes = out.size() * 3;
                if (outBytes > maxMem)
                    outBytes = maxMem;
    
                out.resize(outBytes);
                zInfo.next_out = (Bytef *)(out.data() + wPos);
                zInfo.avail_out = out.size() - wPos;
            } else {
                DEBUG("inflate failed, rc=%d\n", rc);
                inflateEnd(&zInfo);
                return SharedCArray().d();
            }
        }
    
        if (inflateEnd(&zInfo) != Z_OK) {
            DEBUG("inflateEnd failed!\n");
            return SharedCArray().d();
        }
    
        //DEBUG("inBytes=%lu, zInfo.total_out=%lu, out.size():%u\n", inBytes, zInfo.total_out, out.size());
    
        if (out.size() > zInfo.total_out)
            out.resize(zInfo.total_out);
    
        return out.d();
    }

}

namespace boost_gzipCompress
{

    boost::shared_ptr< std::vector<char> > gzipCompress(const char *in, ulong inBytes)
    {
        if (!in || inBytes == 0) {
            DEBUG("in=%p, inBytes=%lu\n", in, inBytes);
            return BoostSharedCArray().d();
        }

        double ratio = sqrt(inBytes) / 45.0;
        uLong zlibMaxOut = compressBound(inBytes) + 16;
        uLong outBytes = inBytes / ratio;
        if (outBytes > zlibMaxOut)
            outBytes = zlibMaxOut;

        if (outBytes < 32)
            outBytes = 32;

        //DEBUG("ratio:%lf, outBytes:%lu, zlibMaxOut:%lu\n", ratio, outBytes, zlibMaxOut);

        BoostSharedCArray out(outBytes);

        z_stream zInfo {};
        zInfo.zalloc = NULL;
        zInfo.zfree = NULL;
        zInfo.opaque = NULL;

        zInfo.next_in  = (Bytef *)in;
        zInfo.avail_in  = inBytes;
        zInfo.next_out = (Bytef *)out.data();
        zInfo.avail_out  = out.size();

        if (deflateInit2(&zInfo, Z_DEFAULT_COMPRESSION, Z_DEFLATED, MAX_WBITS + 16,
                        8, Z_DEFAULT_STRATEGY) != Z_OK) {
            DEBUG("deflateinit2 failed!\n");
            return BoostSharedCArray().d();
        }

        while (zInfo.avail_in != 0 && zInfo.total_out < out.size()) {
            if (deflate(&zInfo, Z_NO_FLUSH) != Z_OK) {
                DEBUG("deflate failed!\n");
                deflateEnd(&zInfo);
                return BoostSharedCArray().d();
            }

            if (zInfo.avail_out == 0 && zInfo.avail_in != 0) {
                int wPos = zInfo.next_out - (Bytef *)out.data();
                outBytes = zlibMaxOut;
                out.resize(outBytes);
                zInfo.next_out = (Bytef *)(out.data() + wPos);
                zInfo.avail_out = out.size() - wPos;
            }
        }

        int rc = 0;
        while (1) {
            if ((rc = deflate(&zInfo, Z_FINISH)) == Z_STREAM_END)
                break;

            if (rc != Z_OK) {
                if (rc == Z_BUF_ERROR) {
                    if (zInfo.avail_out == 0) {
                        int wPos = zInfo.next_out - (Bytef *)out.data();
                        outBytes = zlibMaxOut;
                        out.resize(outBytes);
                        zInfo.next_out = (Bytef *)(out.data() + wPos);
                        zInfo.avail_out = out.size() - wPos;
                        continue;
                    }

                    if (zInfo.avail_in == 0)
                        break;
                }

                DEBUG("deflate finish failed, rc=%d!\n", rc);
                deflateEnd(&zInfo);
                return BoostSharedCArray().d();
            }
        }

        if (deflateEnd(&zInfo) != Z_OK)
            DEBUG("deflate end failed!\n");

        //DEBUG("inBytes=%lu, zInfo.total_out=%lu, out.size():%u\n", inBytes, zInfo.total_out, out.size());

        if (out.size() > zInfo.total_out)
            out.resize(zInfo.total_out);

        return out.d();
    }

    boost::shared_ptr< std::vector<char> > gzipDecompress(const char *in, ulong inBytes)
    {
        ulong maxMem = 100 * 1024 * 1024;

        if (inBytes == 0) {
            DEBUG("in=%p, inBytes=%lu\n", in, inBytes);
            return BoostSharedCArray().d();
        }

        ulong outBytes = inBytes * 3;
        if (outBytes > maxMem)
            outBytes = maxMem;

        BoostSharedCArray out(outBytes);

        z_stream zInfo {};
        zInfo.zalloc = NULL;
        zInfo.zfree = NULL;
        zInfo.opaque = NULL;
        zInfo.next_in = (Bytef *)in;
        zInfo.avail_in = inBytes;
        zInfo.next_out = (Bytef *)out.data();
        zInfo.avail_out = out.size();

        if (inflateInit2(&zInfo, MAX_WBITS + 16) != Z_OK) {
            DEBUG("inflateInit2 failed!\n");
            return BoostSharedCArray().d();
        }

        int rc = 0;
        while (zInfo.total_out < out.size() && zInfo.total_in < inBytes) {
            if ((rc = inflate(&zInfo, Z_NO_FLUSH)) == Z_STREAM_END)
                break;

            if (rc == Z_OK) {
                int wPos = zInfo.next_out - (Bytef *)out.data();
                if (out.size() >= maxMem) {
                    DEBUG("inflate failed, mem not enough, maxMem=%lu\n", maxMem);
                    inflateEnd(&zInfo);
                    return BoostSharedCArray().d();
                }

                outBytes = out.size() * 3;
                if (outBytes > maxMem)
                    outBytes = maxMem;

                out.resize(outBytes);
                zInfo.next_out = (Bytef *)(out.data() + wPos);
                zInfo.avail_out = out.size() - wPos;
            } else {
                DEBUG("inflate failed, rc=%d\n", rc);
                inflateEnd(&zInfo);
                return BoostSharedCArray().d();
            }
        }

        if (inflateEnd(&zInfo) != Z_OK) {
            DEBUG("inflateEnd failed!\n");
            return BoostSharedCArray().d();
        }

        //DEBUG("inBytes=%lu, zInfo.total_out=%lu, out.size():%u\n", inBytes, zInfo.total_out, out.size());

        if (out.size() > zInfo.total_out)
            out.resize(zInfo.total_out);

        return out.d();
    }

}



#ifndef GZIPCOMPRESS_H
#define GZIPCOMPRESS_H

#include <sys/types.h>
#include <vector>
#include <boost/shared_ptr.hpp>

namespace std_gzipCompress
{
    std::shared_ptr< std::vector<char> > gzipCompress(const char *in, ulong inBytes);
    std::shared_ptr< std::vector<char> > gzipDecompress(const char *in, ulong inBytes);
}

namespace boost_gzipCompress
{
    boost::shared_ptr< std::vector<char> > gzipCompress(const char *in, ulong inBytes);
    boost::shared_ptr< std::vector<char> > gzipDecompress(const char *in, ulong inBytes);
}



#endif // GZIPCOMPRESS_H

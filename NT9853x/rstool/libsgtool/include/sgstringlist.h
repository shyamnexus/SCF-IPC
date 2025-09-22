#ifndef SGSTRINGLIST_H
#define SGSTRINGLIST_H

#include <sglist.h>
#include <sgstring.h>

class SGStringList : public SGList<SGString>
{
public:
    inline SGStringList() { }
    inline explicit SGStringList(const SGString &i) { append(i); }
    inline SGStringList(const SGStringList &l) : SGList<SGString>(l) { }
    inline SGStringList(const SGList<SGString> &l) : SGList<SGString>(l) { }
    SGString join(const SGString &sep) const;
    void sort();
    bool contains(const SGString &str, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    SGStringList &replaceInStrings(const SGString &before, const SGString &after,
                                     SG::CaseSensitivity cs = SG::CaseSensitive);

    inline SGStringList operator+(const SGStringList &other) const
    { SGStringList n = *this; n += other; return n; }

    inline SGStringList &operator<<(const SGString &str)
    { append(str); return *this; }

    inline SGStringList &operator<<(const SGStringList &l)
    { *this += l; return *this; }
};

#endif // SGSTRINGLIST_H

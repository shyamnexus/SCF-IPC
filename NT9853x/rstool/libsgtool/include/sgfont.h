#ifndef SGFONT_H_
#define SGFONT_H_

#include <sgatomic.h>
#include <sgfontproperty.h>


class   SGFont
{
public:
    SGFont();
    SGFont(const SGFont &font);
    SGFont(const SGFontAttr &fontdata);
    SGFont(uchar size, bool italic = false, bool bold = false,
           bool outline = false, bool underline = false);

    void setFont(const SGFontAttr& data);
    void setFontSize(uchar size);
    void setItalic(bool yes);
    void setBoldFace(bool yes);
    void setOutline(bool yes);
    void setUnderLine(bool yes);

    inline SGFontAttr font() const { return mFnt;}
    inline uchar size() const { return mFnt.fontsize; }
    inline bool isItalic() const { return mFnt.italic; }
    inline bool isBoldFace() const { return mFnt.boldFace; }
    inline bool withOutline() const {return mFnt.outline; }
    inline bool isUnderLine() const {return mFnt.underline; }
    const SGFontAttr &fontAttr() const { return mFnt; }

    bool operator==(const SGFont &o) const;

private:
    SGFontAttr mFnt;
};

#endif //SGFONT_H_

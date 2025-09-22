#ifndef CSVFILEWRITER_H
#define CSVFILEWRITER_H

#include <sgstring.h>
#include <sgstringlist.h>
#include <sgvector.h>

class CsvWriter
{
public:
    class Row {
    public:
        bool isEmpty() const
        { return _cells.isEmpty(); }

        int size() const
        { return _cells.size(); }

        const SGString &operator[](int i) const
        { return _cells.at(i); }

        SGString &operator[](int i)
        { return _cells[i]; }

        void append(const SGString &s)
        { _cells.append(s); }

        CsvWriter::Row &operator<<(const SGString &s)
        {
            _cells.append(s);
            return *this;
        }

    private:
        SGStringList _cells;
    };

    CsvWriter(const SGString &filePath = SGString());
    ~CsvWriter();

    bool open(const SGString &filePath);
    void flush();
    void close();
    inline bool isValid() const;

    CsvWriter::Row &addRow();

private:
    SGByteArray format(const SGString &s, bool bLastCol = false) const;

    SGVector<Row> mCaches;
    std::ofstream *m_pSf;
};

bool CsvWriter::isValid() const
{ return m_pSf; }

#endif // CSVFILEWRITER_H

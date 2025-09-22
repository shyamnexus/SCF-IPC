#include "csvwriter.h"

#include <fstream>
using std::ofstream;

CsvWriter::CsvWriter(const SGString &filePath)
    : m_pSf(NULL)
{
    open(filePath);
}

CsvWriter::~CsvWriter()
{
    close();
}

bool CsvWriter::open(const SGString &filePath)
{
    if (m_pSf)
        return true;

    if (filePath.isEmpty())
        return false;

    ofstream *os = new ofstream(filePath.toUtf8().constData());
    if (!os->is_open()) {
        delete os;
        return false;
    }

    char utfBomHeader[4];
    utfBomHeader[0] = 0xEF;
    utfBomHeader[1] = 0xBB;
    utfBomHeader[2] = 0xBF;
    utfBomHeader[3] = '\0';
    *os << utfBomHeader;

    m_pSf = os;
    return true;
}

CsvWriter::Row &CsvWriter::addRow()
{
    if (mCaches.size() > 500)
        flush();

    mCaches.append(Row());
    return mCaches.last();
}

void CsvWriter::flush()
{
    if (isValid()) {
        for (int r = 0; r < mCaches.size(); r++) {
            const Row &row = mCaches[r];
            if (row.isEmpty()) {
                *m_pSf << "";
            } else {
                int lastCol = row.size() - 1;
                for (int c = 0; c <= lastCol; c++)
                    *m_pSf << format(row[c], c == lastCol).constData();
            }

            *m_pSf << "\r\n";
        }

        m_pSf->flush();
    }

    mCaches.clear();
}

void CsvWriter::close()
{
    if (m_pSf) {
        flush();
        m_pSf->close();
        delete m_pSf;
        m_pSf = NULL;
    }
}

SGByteArray CsvWriter::format(const SGString &s, bool bLastCol) const
{
    SGString newS(s);
    newS.replace('\"', 0x1);
    newS.replace(0x1, "\"\"");

    return (bLastCol ? SGString("\"%1\"") : SGString("\"%1\",")).arg(newS).toUtf8();
}

#ifdef _SUPPORT_ZBAR_QRCODE_

#include "qrcode_detect.h"
#include <sys/prctl.h>
#include "opencv2/imgcodecs.hpp"
#include "zbar.h"
#include "snapmanager.h"
#include "commondebug.h"

void QrcodeDetect::Init()
{
    if (m_bThreadRun || (true == m_ThreadObj.joinable()))
    {
        return;
    }

    m_bThreadRun = true;
    m_ThreadObj = std::thread(std::bind(&QrcodeDetect::Thread, this));
    m_ThreadObj.detach();

    DEBUG("OK");
}

void QrcodeDetect::DeInit()
{
    m_bThreadRun = false;
    DEBUG("OK");
}
void QrcodeDetect::Thread()
{
    prctl(PR_SET_NAME, (unsigned long)"IdentifyQRCodeThread", 0, 0, 0);

    while (m_bThreadRun)
    {
        size_t img_w = 640, img_h = 480;
        SnapManager::Image img;
        if (SnapManager::GetImage(img, 0, img_w, img_h))
        {
            std::string img_data;
            std::vector<char> vImgData(static_cast<const char*>(img.Data.data()), static_cast<const char*>(img.Data.data()) + img.Data.size());
            
            cv::Mat imgGray = cv::imdecode(vImgData, cv::IMREAD_GRAYSCALE);
            
            zbar::Image imgZbar = zbar::Image(imgGray.cols, imgGray.rows, "Y800", (char *)imgGray.data, imgGray.cols * imgGray.rows);

            zbar::ImageScanner imgScanner;
            
            imgScanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);

            
            imgScanner.scan(imgZbar);
            if(imgZbar.symbol_begin() != imgZbar.symbol_end())
            {
                int size = 0;
                for(zbar::Image::SymbolIterator iter = imgZbar.symbol_begin(); iter != imgZbar.symbol_end(); ++iter)
                {
                    img_data = iter->get_data();
                    break;
                }
            }
        }
        usleep(500 * 1000);
    }
}

#endif

#ifndef REPLACE_XML_H
#define REPLACE_XML_H

#include <stdint.h>
#include <vector>
#include <map>
#include <queue>
#include <iostream>

#include <boost/algorithm/string.hpp>

#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>

namespace onvif
{
    namespace xml_handle
    {
        std::string XmlSoapReplace(std::string xmlObject);
    }
}

#endif // REPLACE_XML_H
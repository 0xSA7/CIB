/*
 * JsonPacker.h
 *
 *  Created on: Jun 23, 2014
 *      Author: gssdev
 */

#ifndef JSONPACKER_H_
#define JSONPACKER_H_

#include <map>
#include <vector>
#include <list>
#include <string>

namespace utility
{

typedef std::map<std::string, std::string> StringsMap;

class IConvertableToMap
{
public:
    virtual StringsMap toMap() = 0;
    virtual ~IConvertableToMap() {}
};

class JsonPacker
{
public:
    JsonPacker();
    virtual ~JsonPacker();

    static std::string ConvertToJson(const std::vector<IConvertableToMap *> &items,bool numkeyOnlyFirst9=true);
    static std::string ConvertToJson(const std::list<IConvertableToMap *> &items);
};

}

#endif /* JSONPACKER_H_ */

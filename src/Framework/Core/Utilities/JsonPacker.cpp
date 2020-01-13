/*
 * JsonPacker.cpp
 *
 *  Created on: Jun 23, 2014
 *      Author: gssdev
 */

#include "JsonPacker.h"
#include <html/gui.h>
#include <html/jsobject.h>

namespace utility
{

JsonPacker::JsonPacker()
{
    // TODO Auto-generated constructor stub

}

JsonPacker::~JsonPacker()
{
    // TODO Auto-generated destructor stub
}

std::string JsonPacker::ConvertToJson(const std::vector<IConvertableToMap *> &items,bool numkeyOnlyFirst9)
{

        vfigui::JSObject finalJson;
        for (size_t i = 0; i < items.size(); i++)
        {
            vfigui::JSObject item_obj;

            item_obj("idx") = i;
            if(numkeyOnlyFirst9){
            if(i < 9) // assign a numeric hot-key to 1st 9 items
                item_obj("num_key") = i + 1;

            }
            else
            {
            	  item_obj("num_key") = i + 1;
            }

            StringsMap objMap = items[i]->toMap();
            StringsMap::iterator it = objMap.begin();
            while (it != objMap.end())
            {
                item_obj(it->first) = it->second;
                ++it;
            }

            //DBGF_TRACE("item_obj [%d] = %s", i, item_obj.dump().c_str());
            finalJson[i] = item_obj;

        }

        // serialize select_obj into JSON string
        return finalJson.dump().c_str();

}

std::string JsonPacker::ConvertToJson(const std::list<IConvertableToMap *> &items)
{
    std::vector<IConvertableToMap *> vec(items.size());
    std::copy(items.begin(), items.end(), vec.begin());

    return ConvertToJson(vec);
}

}

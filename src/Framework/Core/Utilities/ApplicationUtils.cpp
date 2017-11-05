/*
 * ApplicationUtils.h
 *
 *  Created on: 15-Oct-2014
 *      Author: t_manojg1
 */

#include "ApplicationUtils.h"

namespace utility
{
    ApplicationUtils* ApplicationUtils::obj = NULL;

    ApplicationUtils::ApplicationUtils()
    {
    	appVer = "";
    }

    ApplicationUtils::~ApplicationUtils()
    {
    }

    ApplicationUtils::ApplicationUtils(const ApplicationUtils& obj)
    {
    }

    ApplicationUtils* ApplicationUtils::GetInstance()
    {
        if (obj == NULL)
        {
            obj = new ApplicationUtils;
        }

        return obj;
    }

    void ApplicationUtils::operator=(const ApplicationUtils& obj)
    {

    }

    void ApplicationUtils::SetAppVer(std::string str)
    {
    	(void)GetInstance();
    	if (obj)
    		obj->appVer = str;
    }

    std::string ApplicationUtils::GetAppVer()
    {
    	(void)GetInstance();
    	return (obj ? obj->appVer : "");
    }

}


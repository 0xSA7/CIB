/*
 * ApplicationUtils.h
 *
 *  Created on: 15-Oct-2014
 *      Author: t_manojg1
 */

#ifndef _APPLICATIONUTILS_H_
#define _APPLICATIONUTILS_H_

#include "string"

namespace utility
{
    class ApplicationUtils
    {
    private:
        ApplicationUtils();
        ~ApplicationUtils();
        ApplicationUtils(const ApplicationUtils& obj);
        void operator=(const ApplicationUtils& obj);

        static ApplicationUtils* obj;
        std::string appVer;

    public:
        static ApplicationUtils* GetInstance();
        static void SetAppVer(std::string str);
        static std::string GetAppVer();

    };

}
#endif /* _APPLICATIONUTILS_H_ */

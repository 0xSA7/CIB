/**
 * @file
 * @brief Declaration of class Translation
 */

#ifndef TRANSLATION_H_
#define TRANSLATION_H_

#include <string>
#include <vector>

#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"

#define tr( str ) Translation::gettext( str )
#define tr2(l)  Translation::gettext_prn(#l)

#define trResponse(str) Translation::getResponseMessage(str)
#define trFlag(str) Translation::getFlag(str)

const int LOCALE_NOT_SET = -1;

// forward declaration to friend ApplicationContextOwner
namespace app_controller
{
	class ApplicationContextOwner ;
}

class Translation
{
	friend class app_controller::ApplicationContextOwner ;
public:

    struct Language
    {
        Language(const std::string& n, const std::string& l) :
            name(n), catalog_name(l)
        {
        }
        std::string name;
        std::string catalog_name;
    };

    typedef std::vector<Language> Languages;

    virtual ~Translation() {} ;

    static void initialize() ;

    static void setLocale(int localeId);

    int
    getLocale() const;

    const Languages&
    getSupportedLanguages() const;

    /**
     * @brief Gets translation of a piece of text.
     *
     * @param[in] stringKey key to query
     *
     * @return translated text or text itself if no key was found
     */
    static std::string gettext(const char *stringKey);
	static std::string gettext_prn(const char *stringKey);
	static std::string getResponseMessage(const char *respCode);
	static std::string getFlag(const std::string& curr);
protected:

    static int m_localeId;

    static Languages m_locales;

public:
    Translation() {} ;  // private constructor, instance can only be created by app_context::ApplicationContextOwner::initApplicationContext() ;

};

#endif /* TRANSLATION_H_ */

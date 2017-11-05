/**
 * @file
 * @brief Implementation of class Translation
 */
#include "Translation.h"

#include <cstring>
#include <html/gui.h>
#include <html/prt.h>

#include "direct.h"
// USE here the full Printer.h path otherwise for VOS2 it will take printer.h from SDK.
#include "Framework/Presentation/Printer/Printer.h"

int Translation::m_localeId = LOCALE_NOT_SET;

Translation::Languages Translation::m_locales;

void Translation::initialize()
{
    // Read locale list from configuration
    m_locales.push_back(Language("English", "en.ctlg"));
    m_locales.push_back(Language("German", "de.ctlg"));
}

void Translation::setLocale(int localeId)
{
    if ((unsigned int) localeId < m_locales.size())
    {
        ui::direct::set_res_catalog(m_locales[localeId].catalog_name);
        printer::set_catalog(m_locales[localeId].catalog_name);
        m_localeId = localeId;
    }
}

int Translation::getLocale() const
{
    return m_localeId;
}

const Translation::Languages&
Translation::getSupportedLanguages() const
{
    return m_locales;
}

std::string Translation::gettext(const char *stringKey)
{
    std::string res;
	if (m_locales.size() < 1)
	{
		initialize();
		setLocale(0);
	}


    //m_localeId < 0 practically should never happen
    //as all strings should be translated after they
    //have been statically allocated
    if(stringKey && (m_localeId >= 0))
    {
        res = stringKey;
        if(res.find("%s") != std::string::npos)
            return res;
        res = vfigui::uiGetText(res, res).c_str();
    }

    return res;
}

std::string Translation::gettext_prn(const char *stringKey)
{
    std::string res;

    if (m_locales.size() < 1)
    {
    	initialize();
    	setLocale(0);
    }

    //m_localeId < 0 practically should never happen
    //as all strings should be translated after they
    //have been statically allocated
    if(stringKey && (m_localeId >= 0))
    {
        res = stringKey;
        if(res.find("%s") != std::string::npos)
            return res;
        res = vfiprt::prtGetText(res, res).c_str();
    }

    return res;
}


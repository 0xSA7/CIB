//////////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <log/liblog.h>
#include <sstream>
#include <unistd.h>

#include "ConfigINI.h"
#include "Framework/Core/Shared/FileIO.h"
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--


ConfigINI::ConfigINI(const char *szFileName,bool SaveToStrMap)
{
	m_pGlobalSection = NULL;
	m_pCurrentSection = NULL;

	m_strFileName = prepareFileName(szFileName);
	this->SaveToStrMap=SaveToStrMap;
	Open();
}


ConfigINI::~ConfigINI()
{
	//Flush();
	Close();
}


bool ConfigINI::get(const std::string &key, std::string & value)
{
	if(!m_pCurrentSection)
		return false;

	INISection::Str2Str::iterator it = m_pCurrentSection->m_Strings.find(key);
	if(it == m_pCurrentSection->m_Strings.end())
	{
		DBGF_TRACE("ConfigINI::getSTR (%s) Not Found", key.c_str());
		return false;
	}

	value = it->second;
	DBGF_TRACE("ConfigINI::getSTR (%s) = [%s]", key.c_str(), value.c_str());


	return true;
}

bool ConfigINI::get(const std::string &key, bool & value)
{
	if(!m_pCurrentSection)
		return false;

	INISection::Str2Bool::iterator it = m_pCurrentSection->m_Booleans.find(key);
	if(it == m_pCurrentSection->m_Booleans.end())
	{
		DBGF_TRACE("ConfigINI::getBOOL (%s) Not Found", key.c_str());
		return false;
	}

	value = it->second;

	DBGF_TRACE("ConfigINI::getBOOL (%s) = %d", key.c_str(), value);

	return true;
}

bool ConfigINI::get(const std::string &key, int & value)
{
	if(!m_pCurrentSection)
		return false;

	INISection::Str2Int::iterator it = m_pCurrentSection->m_Ints.find(key);
	if(it == m_pCurrentSection->m_Ints.end())
	{
		DBGF_TRACE("ConfigINI::getINT (%s) Not Found", key.c_str());
		return false;
	}

	value = it->second;

	DBGF_TRACE("ConfigINI::getINT (%s) = %d", key.c_str(), value);

	return true;
}

bool ConfigINI::get(const std::string& SecName ,std::map<std::string,std::string>& Section)
{
	if(!m_pCurrentSection || (m_pCurrentSection->m_strName!=SecName))
		return false;

	Section = m_pCurrentSection->m_Strings;
	return true;
}


//////////////////////////////////////////////////////////////////////////

bool ConfigINI::set(const std::string &key, const std::string& value)
{
	if(!m_pCurrentSection)
		return false;

	INISection::Str2Str::iterator it = m_pCurrentSection->m_Strings.find(key);
	if(it == m_pCurrentSection->m_Strings.end())
	{
		m_pCurrentSection->m_Strings.insert(std::make_pair(key, value));
	}
	else
	{
		it->second = value;
	}

	Flush();
	return true;
}

bool ConfigINI::set(const std::string &key, int value)
{
	if(!m_pCurrentSection)
		return false;

	INISection::Str2Int::iterator it = m_pCurrentSection->m_Ints.find(key);
	if(it == m_pCurrentSection->m_Ints.end())
	{
		m_pCurrentSection->m_Ints.insert(std::make_pair(key, value));
	}
	else
	{
		it->second = value;
	}
	
	Flush();
	return true;
}

bool ConfigINI::set(const std::string &key, bool value)
{
	if(!m_pCurrentSection)
		return false;

	INISection::Str2Bool::iterator it = m_pCurrentSection->m_Booleans.find(key);
	if(it == m_pCurrentSection->m_Booleans.end())
	{
		m_pCurrentSection->m_Booleans.insert(std::make_pair(key, value));
	}
	else
	{
		it->second = value;
	}

	Flush();
	return true;
}

//////////////////////////////////////////////////////////////////////////

int ConfigINI::Open()
{
	if(m_strFileName.empty())
		return -1;

	m_pGlobalSection = new INISection;
	m_pCurrentSection = NULL;

	DBGF_TRACE("ConfigINI: Opening file %s", m_strFileName.c_str());

	std::ifstream infile(m_strFileName.c_str());
	if(!infile.is_open())
	{
		DBGF_ERROR("INI Failed to open %s... %d", m_strFileName.c_str(), errno);
		m_pCurrentSection = m_pGlobalSection;
		return -1;
	}

	std::string line;
	while(!safeGetline(infile, line).eof())
	{
		ParseLine(line.c_str());
	}
	infile.close();

	m_pCurrentSection = m_pGlobalSection;

	return 0;
}

void ConfigINI::ParseLine(const char *szLine)
{
	if(!szLine[0])
		return;

	if(szLine[0] == ';' || szLine[0] == '#') //comment
		return;

	int nLineLength = strlen(szLine);

	if(szLine[0] == '[')
	{
		if(szLine[nLineLength - 1] != ']' || nLineLength < 3) //invalid section
			return;

		m_pCurrentSection = new INISection;
		char szName[256];
		strncpy(szName, &szLine[1], nLineLength - 2);
		szName[nLineLength - 2] = 0;

		m_pCurrentSection->m_strName = szName;

		m_Sections.insert(m_pCurrentSection);

		return;
	}

	const char *szDelim = strchr(szLine, '=');
	if(!szDelim)
		return;

	if(!m_pCurrentSection)
	{
		m_pCurrentSection = m_pGlobalSection;
	}

	char szKey[256], szVal[256];

	int nKeyLength = szDelim - szLine;
	strncpy(szKey, szLine, nKeyLength);
	szKey[nKeyLength] = 0;

	int nValLength = nLineLength - nKeyLength - 1;
	if(nValLength == 0)
		szVal[0] = 0;
	else
	{
		strncpy(szVal, &szLine[nKeyLength + 1], nValLength);
		szVal[nValLength] = 0;

		int nVal = 0;
		bool bVal = false;

		if(this->SaveToStrMap == true)
		{
			m_pCurrentSection->m_Strings.insert(std::make_pair(std::string(szKey), std::string(szVal)) );
		}
		else
		{
			if(IsInt(szVal))
			{
				int nVal = ToInt(szVal);
				m_pCurrentSection->m_Ints.insert(std::make_pair(std::string(szKey), nVal) );
			}
			else if(IsBoolean(szVal, bVal))
			{
				m_pCurrentSection->m_Booleans.insert(std::make_pair(std::string(szKey), bVal) );
			}
			else
			{
				m_pCurrentSection->m_Strings.insert(std::make_pair(std::string(szKey), std::string(szVal)) );
			}
		}
	}

}

int ConfigINI::Close()
{
	Clear();
	m_strFileName.clear();

	return 0;
}

int ConfigINI::Flush()
{
	if(m_strFileName.empty())
		return -1;

	std::ofstream ofile(m_strFileName.c_str());
	if(!ofile.is_open())
		return -1;

	if(m_pGlobalSection)
		SaveSection(ofile, m_pGlobalSection);

	for(std::set<INISection *, INISection::SecComp>::const_iterator it = m_Sections.begin(); it != m_Sections.end(); it++)
	{
		SaveSection(ofile, *it);
	}

	ofile.close();
	return 0;
}

void ConfigINI::SaveSection(std::ofstream &fileStream, INISection *pSec)
{
	std::stringstream ss;

	if(!pSec->m_strName.empty())
	{
		ss << "[" << pSec->m_strName << "]";
		fileStream << ss.str() << std::endl;
		ss.str("");

	}

	for(INISection::Str2Int::const_iterator itVals = pSec->m_Ints.begin(); itVals != pSec->m_Ints.end(); itVals++)
	{
		ss << itVals->first << "=" << itVals->second;
		fileStream << ss.str() << std::endl;
		ss.str("");
	}

	for(INISection::Str2Bool::const_iterator itVals = pSec->m_Booleans.begin(); itVals != pSec->m_Booleans.end(); itVals++)
	{
		ss << itVals->first << "=" << (itVals->second ? "true" : "false");
		fileStream << ss.str() << std::endl;
		ss.str("");
	}

	for(INISection::Str2Str::const_iterator itVals = pSec->m_Strings.begin(); itVals != pSec->m_Strings.end(); itVals++)
	{
		ss << itVals->first << "=" << itVals->second;
		fileStream << ss.str() << std::endl;
		ss.str("");
	}
}

void ConfigINI::Clear()
{
	for(std::set<INISection *, INISection::SecComp>::const_iterator it = m_Sections.begin(); it != m_Sections.end(); it++)
	{
		INISection *pSec = (*it);
		if(pSec)
			delete pSec;
	}

	if(m_pGlobalSection)
	{
		delete m_pGlobalSection;
		m_pGlobalSection = NULL;
	}

	m_pCurrentSection = NULL;
}

bool ConfigINI::SelectSection(const std::string &sectionName, bool bCreate)
{
	if(sectionName.empty())
	{
		m_pCurrentSection = m_pGlobalSection;
		return true;
	}

	INISection sec;
	sec.m_strName = sectionName;
	std::set<INISection *, INISection::SecComp>::iterator it = m_Sections.find(&sec);
	if(it == m_Sections.end())
	{
		if(bCreate)
		{
			m_pCurrentSection = new INISection;
			m_pCurrentSection->m_strName = sectionName;
			m_Sections.insert(m_pCurrentSection);
		}
		else
		{
			return false;
		}
	}
	else
	{
		m_pCurrentSection = *it;
	}

	return true;
}



//////////////////////////////////////////////////////////////////////////
bool ConfigINI::IsInt(const char *szString)
{
	int length = strlen(szString);
	for(int i = 0; i < length; i++)
	{
		if(! (szString[i] >= '0' && szString[i] <= '9') )
		{
			if(!i)
			{
				if(szString[i] == '-')
					continue;
			}
			
			return false;
		}
	}

	return true;
}

int ConfigINI::ToInt(const char *str)
{
	if(!str || !str[0])
		return 0;

	const char *digit = str + strlen(str) - 1;

	int num = 0;
	int ones = 0;
	int tens = 0;

	while(*digit)
	{
		if(digit == str)
		{
			if(digit[0] == '-')
			{
				num = -num;
				break;
			}
		}

		ones = *digit - '0';

		num = num + ones*tens;

		if(!tens)
			num += ones;

		if(digit == str)
			break;

		digit--;

		if(!tens)
			tens = 1;

		tens = 10*tens;

	}

	return num;
}

bool ConfigINI::IsBoolean(const char *szVal, bool &bVal)
{
	if(std::string("TRUE")==std::string(szVal))//(!utility::strcasecmp(szVal, "TRUE")) ///HSHM what???? it considers TERMINAL as boolean
	{
		bVal = true;
		return true;
	}
	if(std::string("FALSE")==std::string(szVal))//(!utility::strcasecmp(szVal, "FALSE"))
	{
		bVal = false;
		return true;
	}

	return false;
}

std::istream& ConfigINI::safeGetline(std::istream& is, std::string& t)
{
    t.clear();

    // The characters in the stream are read one-by-one using a std::streambuf.
    // That is faster than reading them one-by-one using the std::istream.
    // Code that uses streambuf this way must be guarded by a sentry object.
    // The sentry object performs various tasks,
    // such as thread synchronization and updating the stream state.

    std::istream::sentry se(is, true);
    std::streambuf* sb = is.rdbuf();

    for(;;) {
        int c = sb->sbumpc();
        switch (c) {
        case '\n':
            return is;
        case '\r':
            if(sb->sgetc() == '\n')
                sb->sbumpc();
            return is;
        case EOF:
            // Also handle the case when the last line has no line ending
            if(t.empty())
                is.setstate(std::ios::eofbit);
            return is;
        default:
            t += (char)c;
        }
    }
}

bool ConfigINI::GetStringParams(std::map<std::string, std::string> &mapParams)
{
	if(!m_pCurrentSection)
		return false;

	mapParams = m_pCurrentSection->m_Strings;
	return true;
}

bool ConfigINI::GetIntParams(std::map<std::string, int> &mapParams)
{
	if(!m_pCurrentSection)
		return false;

	mapParams = m_pCurrentSection->m_Ints;
	return true;
}

bool ConfigINI::GetBoolParams(std::map<std::string, bool> &mapParams)
{
	if(!m_pCurrentSection)
		return false;

	mapParams = m_pCurrentSection->m_Booleans;
	return true;
}

//////////////////////////////////////////////////////////////////////////
std::string ConfigINI::prepareFileName(const char *szSourceFileName)
{
#ifdef _VRXEVO
	return std::string(szSourceFileName);
#else
	char* fileName = (char*)szSourceFileName;
	std::string strFlashFile="";
	if((strstr(fileName,"flash/")!=fileName)&&(strstr(fileName,"./flash/")!=fileName)){
	fileName =(char*)basename(szSourceFileName);

	strFlashFile = "flash/";
	}
	strFlashFile.append(fileName);


	if ( access(strFlashFile.c_str(), F_OK) != -1)
	{
		DBGF_TRACE("[%s] exists. no need to create ", strFlashFile.c_str());
		return strFlashFile;
	}
	else
	{
		DBGF_TRACE("Copying [%s] to flash", strFlashFile.c_str());

		FOLEIO::BinFile::Copy(szSourceFileName, strFlashFile.c_str());
		if ( access(strFlashFile.c_str(), F_OK) == -1)
		{
			DBGF_TRACE("Failed to copy source INI %d", errno);
		}

	}

	return strFlashFile;
#endif
}

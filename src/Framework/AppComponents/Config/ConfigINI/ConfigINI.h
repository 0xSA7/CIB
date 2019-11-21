#pragma once

#include "../IConfigProvider.h"

#include <set>
using std::map;

#include <fstream>

class INISection
{
public:

	struct SecComp
	{
		bool operator()( const INISection *left,  const INISection *right) const
		{
			return (left->m_strName < right->m_strName);
		}
	};

	INISection() {}
	~INISection() {}

	std::string m_strName;

	typedef std::map<std::string, int> Str2Int;
	typedef std::map<std::string, std::string> Str2Str;
	typedef std::map<std::string, bool> Str2Bool;

	Str2Int m_Ints;
	Str2Str m_Strings;
	Str2Bool m_Booleans;
};



class ConfigINI : public config::IConfigProvider
{
public:
	ConfigINI(const char *szFileName,bool SaveToStrMap = false);
	~ConfigINI();

public:
	//IConfigProvider interface
	bool get(const std::string &key, std::string & value);
    bool get(const std::string &key, bool & value);
    bool get(const std::string &key, int & value);
    bool get(const std::string &key, long & value) { return get(key, (int &)value); }
    //bool get(const std::string &key, std::map<std::string, std::string> & value)  { return false; }  //  not impl
    bool get(const std::string &key, std::string & value, int & len) { return false; } //not impl
    bool get(const std::string& SecName ,std::map<std::string,std::string>& Section);
    /**
     * @brief Set the value against the key at the config store
     * @param[in] key path to requested key
     * @param[in] value of key in ConfigStore
     * @return true, if the operation succeed. false, if the operation fail
     *
     */
    bool set(const std::string &key, const std::string& value);
	bool set(const std::string &key, const char *value) { std::string _v(value); return set(key, _v); }
    bool set(const std::string &key, int value);
    bool set(const std::string &key, long value) { return set(key, (int)value); } 
    bool set(const std::string &key, bool value);
    bool set(const std::string &key, std::string value, int len) { return false; } //not impl

	//////////////////////////////////////////////////////////////////////////
	bool GetStringParams(std::map<std::string, std::string> &mapParams);
	bool GetIntParams(std::map<std::string, int> &mapParams);
	bool GetBoolParams(std::map<std::string, bool> &mapParams);

	//////////////////////////////////////////////////////////////////////////
	bool reset() { return false; }

	//////////////////////////////////////////////////////////////////////////
	bool SelectSection(const std::string &sectionName, bool bCreate = false);

	//////////////////////////////////////////////////////////////////////////
protected:
	int Open();
	int Close();
	int Flush();

	void Clear();

	void ParseLine(const char *szLine);
	void SaveSection(std::ofstream &fileStream, INISection *pSec);

	bool IsInt(const char *szVal);
	int  ToInt(const char *szVal);
	bool IsBoolean(const char *szVal, bool &bVal);

	std::istream& safeGetline(std::istream& is, std::string& t);

	std::string prepareFileName(const char *szSourceFileName);

protected:

	std::set<INISection *, INISection::SecComp> m_Sections;
	INISection *m_pGlobalSection;
	INISection *m_pCurrentSection;

	std::string m_strFileName;
private:
	bool SaveToStrMap;
};


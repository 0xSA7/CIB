/*
 * DBParams.cpp
 *
 *  Created on: 16 Oct 2019
 *      Author: Eid
 */



#include <log/liblog.h>
#include <algorithm>
#include <string.h>

#include <sstream>
#include <unistd.h>
#include <pwd.h>
#include "DBParams.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "Framework/AppComponents/Config/ConfigINI/ConfigINI.h"
#include "Framework/Core/Utilities/string_utils.h"
#include "Framework\Core\Shared\FileIO.h"
#include "Framework\AppComponents\AppComponents.h"
#include <svc.h>
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--



using namespace std;

#define CHECK_ISNUMBER(STR)   { if((false) == is_number(STR)) {return -1;}}





DBParams::DBParams()
{
   mConfigProvider = AppComponents::getInstance()->getConfig();
}




void DBParams::tokenize(std::string const &str, const char delim,
			std::vector<std::string> &out)
{
	size_t start;
	size_t end = 0;

	while ((start = str.find_first_not_of(delim, end)) != std::string::npos)
	{
		end = str.find(delim, start);
		out.push_back(str.substr(start, end - start));
	}
}


bool DBParams::ParseParmeter(std::string& param,std::string& DBparam,bool& isCommParam,int& rowid)
{
	if(ValidateParam(param) == false)
		return false;

	std::vector<std::string> ParamFmt;
	ParamFmt.clear();

	isCommParam = false;
	std::string configParam = "";
	tokenize(param,'.',ParamFmt);
	char* tablerow = 0;
	int Tableindex = 0;
	if(ParamFmt.size() > 0)
	{
		for(int i=0;i<ParamFmt.size();i++)
		{
			switch(i)
			{
				case 0:
					{
						CHECK_ISNUMBER(ParamFmt[i]);
						if(i < ParamFmt.size() && (stoi(ParamFmt[i])-1  < 2))
						{
							configParam.append(ConfigTypes[stoi(ParamFmt[i])-1]);
							if(ParamFmt[i] == "2")
								isCommParam = true;
						}
						else
						{
							return false;
						}

					}
					break;
				case 1:
					{
						Tableindex = isCommParam ? CommTableNames.at(ParamFmt[i])  :  ConfigTableNames.at(ParamFmt[i]);
						if(Tableindex > 0)
							isCommParam ? configParam.append(CommTables[Tableindex-1]):configParam.append(ConfigTables[Tableindex-1]);
						else
							return false;
					}
					break;
				case 2:
					{
						CHECK_ISNUMBER(ParamFmt[i]);

						int colindex = stoi(ParamFmt[i])-1;
						if(colindex < 0)
							return false;

						switch(Tableindex)
						{

							case 1:
								tablerow = isCommParam?(char*)CommTable1Columns[colindex]:(char*)ConfigTable1Columns[colindex];
								break;
							case 2:
								tablerow = isCommParam?(char*)CommTable2Columns[colindex]:(char*)ConfigTable2Columns[colindex];
								break;
							case 3:
								tablerow = isCommParam?(char*)CommTable3Columns[colindex]:(char*)ConfigTable3Columns[colindex];
								break;
							case 4:
								tablerow = (char*)ConfigTable4Columns[colindex];
								break;
							case 5:
								tablerow = (char*)ConfigTable5Columns[colindex];
								break;
							case 6:
								tablerow = (char*)ConfigTable6Columns[colindex];
								break;
							case 7:
								tablerow = (char*)ConfigTable7Columns[colindex];
								break;
						}
						if(tablerow)
						{
							configParam.append(tablerow);
							tablerow = 0;
						}

					}
					break;
				case 3:
					{
						CHECK_ISNUMBER(ParamFmt[i]);

						int row = stoi(ParamFmt[i])-1;
						if(row < 0)
							return false;

						if(isCommParam)
						{
							switch(Tableindex)
							{
								case 1:
									tablerow = (char*)CommTable1RowIDs[row];
									break;
								case 2:
									tablerow = (char*)CommTable2RowIDs[row];
									break;
								case 3:
									tablerow = (char*)CommTable3RowIDs[row];
									break;
							}
							if(tablerow)
							{
								configParam.append(tablerow);
								tablerow = 0;
							}
						}
						else
						{
							 rowid = row;
						}
					}
					break;
			}

		}

		if(configParam.length() > 0)
		{
			DBparam = configParam;

			return true;
		}

	}

	return false;
}

/*bool DBParams::SetDBParameter(std::string& param,std::string& value,bool isCommParam,int rowid)
{
	if(!mConfigProvider)
		return false;


	bool ret = false;
	if(isCommParam)
	{
		std::string::size_type pos = value.find_first_of(',');
		std::string key = value.substr(0, pos);
		std::string val = value.substr(pos+1);
		LOGF_INFO("Comm Param=[%s]  Value=[%s]", key.c_str(),val.c_str());

		std::string CommParam = param.append(key);

		ret = mConfigProvider->set(CommParam,val);
		//PrintParamValue(CommParam);
	}
	else
	{
		if(rowid !=0)
		{
			ret = LoadConfig(param,rowid);
			if(ret == true)
				ret = mConfigProvider->set(param,value);
		}

		//PrintParamValue(param);
	}

	return ret;
}*/

bool DBParams::SetDBParameter(std::string& param,std::string& value,bool isCommParam,std::string rowid)
{
	LOGF_INFO("SetDBParameter Param=[%s]  Value=[%s]", param.c_str(),value.c_str());
	if(!mConfigProvider)
		return false;


	bool ret = false;
	if(isCommParam)
	{
		//std::string::size_type pos = value.find_first_of(',');
		//std::string key = value.substr(0, pos);
		//std::string val = value.substr(pos+1);
		LOGF_INFO("Comm Param=[%s]  Value=[%s]", param.c_str(),value.c_str());

		//std::string CommParam = param.append(key);

		ret = mConfigProvider->set(param,value);
		//PrintParamValue(CommParam);
	}
	else
	{
		if(rowid !="")
		{
			ret = LoadConfig(param,rowid);
			if(ret == true){
				ret = AppComponents::getInstance()->getConfig()->set(param,value);
				if(ret)
					LOGF_INFO("SetDBParameter Success to set parm");
				else{
					LOGF_INFO("SetDBParameter Failed to  set parm, try to get value");
					std::string temp="";
					ret = AppComponents::getInstance()->getConfig()->get(param,temp);
					if(!ret){
						LOGF_INFO("SetDBParameter get also failed, add new config");
						ret = AddNewConfig(param);
						if(ret){
							ret = mConfigProvider->set(param,value);
							if(ret)
								LOGF_INFO("SetDBParameter Success to set parm");
							else
								LOGF_INFO("SetDBParameter Failed to set parm");
						}
					}else{
						LOGF_INFO("SetDBParameter set failed but get success, can't add new column");
					}
					//ret=configManager->get(aDBParamName, sVal);

				}

			}else{
				LOGF_INFO("SetDBParameter Failed to LoadConfig");
			}
		}else{
			LOGF_INFO("SetDBParameter rowid is Empty");
		}

		//PrintParamValue(param);
	}

	return ret;
}
void DBParams::PrintParamValue(std::string& param)
{
	if(!mConfigProvider)
		return;

	std::string value;
	AppComponents::getInstance()->getConfig()->get(param,value);
	LOGF_INFO("DB Parameter [%s]=[%s]", param.c_str(),value.c_str());
}
int DBParams::ProcessConfigParams(std::string aBaseDir)
{
	//Reading parameters
	std::string configFile = getUserConfigFile();
	if(configFile == "")
		return -1;

	//char* pfil = "./flash/pfile.ini";
	std::string pfil =  aBaseDir+ "params.ini";
	//char* pfil = aBaseDir+ "params.ini";
//	removeFile(pfil);
//	FOLEIO::BinFile::Copy(configFile.c_str(),pfil);


	ConfigINI config(pfil.c_str(),true);
	config.SelectSection("reg",false);

	std::map<std::string, std::string> RegSection;
	bool ret = config.get("reg",RegSection);

	std::string dbparam;
	std::string configparam;
	std::string paramValue;
	bool isCommParam = false;
	bool isSuccess = false;
	bool somethingFailed = false;
	std::string rowid;
	if(ret)
	{
		auto it = RegSection.begin();
		for(it;it!=RegSection.end();++it)
		{
			configparam = it->first;
			paramValue  = it->second;

			//paramValue.erase(std::remove( paramValue.begin(), paramValue.end(), '\"' ),paramValue.end());
			//paramValue.erase(std::remove( paramValue.begin(), paramValue.end(), ' ' ),paramValue.end());
			rowid = "";
			if(TranslateParmeterName(configparam,dbparam,isCommParam,rowid) >=0)
			{
				isSuccess = SetDBParameter(dbparam,paramValue,isCommParam,rowid);
				LOGF_INFO("Config=[%s]  DBparam=[%s]  Value=[%s]", it->first.c_str(),dbparam.c_str(),it->second.c_str());
				if(!isSuccess){
					//removeFile(pfil);
					somethingFailed = true;
					//return -1;
				}

			}
		}

	}

	removeFile(pfil.c_str(),aBaseDir);

	if(somethingFailed)
		return  -1;
	return 0;
}

bool DBParams::AddNewConfig(std::string config)
{
	config::ConfigManager * m_ConfigManager = reinterpret_cast<config::ConfigManager*> (mConfigProvider);
	if(0 == m_ConfigManager)
		return -1;

	std::vector<std::string> ParamFmt;

	tokenize(config,'.',ParamFmt);
	LOGF_INFO("AddNewConfig Table=[%s.%s] , Column=[%s]",ParamFmt[1].c_str(),ParamFmt[2].c_str());

	bool ret = false;
	ret = m_ConfigManager->AddNewConfig(ParamFmt[1],ParamFmt[2]);

	LOGF_INFO("AddNewConfig ret=[%d]",ret);
	return ret;
}

std::string DBParams::getUserConfigFile()
{
	std::string configFile = "/mnt/flash/config/config.";
	struct passwd *p;
	uid_t uid;

	if ((p = getpwuid(uid = getuid())) == NULL)
	{
		LOGF_INFO("getpwuid() error - TERMINATING PROGRAM");
		return "";
	}
	else
	{
		LOGF_INFO("getpwuid returned the following name and directory for your user ID %d", (int) uid);
		LOGF_INFO("pw_name : %s", p->pw_name);
		LOGF_INFO("pw_dir  : %s", p->pw_dir);

		configFile.append(p->pw_name);

		return configFile;
	}
}

int DBParams::RemoveUserConfig()
{
	struct passwd *p;
	uid_t uid;

	if ((p = getpwuid(uid = getuid())) == NULL)
	{
		LOGF_INFO("getpwuid() error - TERMINATING PROGRAM");
		return -1;
	}
	else
	{
		LOGF_INFO("getpwuid returned the following name and directory for your user ID %d", (int) uid);
		LOGF_INFO("pw_name : %s", p->pw_name);
		LOGF_INFO("pw_dir  : %s", p->pw_dir);

		int retVal = delEnvFile(p->pw_name,0);

		return retVal;
	}
}
int DBParams::removeFile(const char* FileName,std::string aBaseFile)
{
	char* fileName = (char*)basename(FileName);
	std::string strFlashFile = aBaseFile ;//"flash/";
	strFlashFile.append(fileName);


	LOGF_INFO("Remove File %s:",strFlashFile.c_str());
	return remove(strFlashFile.c_str());
}


std::string DBParams::getConfig(std::string param)
{
	std::size_t pos = param.find_last_of(".");
	if(pos != std::string::npos)
		return param.substr(0,pos);

	return "";
}


/*bool DBParams::LoadConfig(std::string DBparam,unsigned int rowid)
{
	if(!mConfigProvider)
		return false;

	bool ret = false;
	config::ConfigManager * m_ConfigManager = reinterpret_cast<config::ConfigManager*> (mConfigProvider);
	std::string config = getConfig(DBparam);
	if(config != ""  && (rowid > 1))
	{
		if(rowid <=1 )
		{
			return  m_ConfigManager->loadConfig(config, 0);
		}
		else
		{
			std::map<std::string, std::string> searchContext;
			std::string configId = config;
			configId.append(".ID");

			searchContext.clear();
			searchContext[configId] = utility::inttostr(rowid);
			ret = m_ConfigManager->loadConfig(config, searchContext);
			if(ret == false)
			{
				//create a new record
				std::string tableNameValue;
				if(!m_ConfigManager->getTableNameValue(config,tableNameValue))
				{
					return false;
				}
				ret = m_ConfigManager->AddConfig(tableNameValue,"ID",utility::inttostr(rowid));
				ret = m_ConfigManager->loadConfig(config, searchContext);

			  return ret;
			}
		}
	}
}*/

bool DBParams::LoadConfig(std::string DBparam,std::string rowid)
{
	LOGF_INFO("LoadConfig a=[%s]  ID=[%s]", DBparam.c_str(),rowid.c_str());
	if(!mConfigProvider)
		return false;

	bool ret = false;
	config::ConfigManager * m_ConfigManager = reinterpret_cast<config::ConfigManager*> (mConfigProvider);
	std::string config = getConfig(DBparam);
	LOGF_INFO("config name a=[%s]  I", config.c_str());
	if(config.length() >0 )
	{

		std::map<std::string, std::string> searchContext;
		std::string configId = config;
		configId.append(".ID");

		searchContext.clear();
		searchContext[configId] =rowid;
		ret = m_ConfigManager->loadConfig(config, searchContext);
		if(ret == false)
		{
			LOGF_INFO("LoadConfig= Record Not Found");
			//create a new record
			std::string tableNameValue;
			if(!m_ConfigManager->getTableNameValue(config,tableNameValue))
			{
				LOGF_INFO("LoadConfig= Failed to Create New Record");
				return false;
			}
			ret = m_ConfigManager->AddConfig(tableNameValue,"ID",rowid);
			ret = m_ConfigManager->loadConfig(config, searchContext);
			LOGF_INFO("LoadConfig= Success to Create New Record");
		  return ret;
		}
	}
	if(ret)
		LOGF_INFO("LoadConfig a is true");
	else
		LOGF_INFO("LoadConfig a is false");
	return ret;
}

bool DBParams::ValidateParam(std::string param)
{
	if(param.length() < MIN_PARAM_LEN  || (std::count(param.begin(), param.end(), '.') < 2))
		return false;

	return true;
}

bool DBParams::is_number(const std::string &s)
{
  return !s.empty() && std::all_of(s.begin(), s.end(), ::isdigit);
}


int DBParams::TranslateParmeterName(std::string& param,std::string& paramTranslated,bool& isCommParam,std::string& rowid)
{
//	if(ValidateParam(param) == false)
//		return -1;

	std::vector<std::string> ParamFmt;
	ParamFmt.clear();

	std::map<std::string, std::string> mapData;
	ConfigINI iniFile("./flash/cnf_dictionary.ini");
	//isCommParam = false;
	std::string lSectionName;
	std::string configParam = "";
	tokenize(param,'.',ParamFmt);
	char* tablerow = 0;
	int Tableindex = 0;
	std::string lConfType;
	std::string lTableName;
	if(ParamFmt.size() > 0)
	{
		int lMaxParamLen;
		lMaxParamLen=ParamFmt.size();
		if(ParamFmt[0]=="1")
		{
			if(lMaxParamLen!=4){
				return -1;
			}

			lMaxParamLen=3;
			rowid=ParamFmt[3];
			isCommParam=false;

		}
		if(ParamFmt[0]=="2")
		{
			isCommParam=true;
		}
		for(int i=0;i<lMaxParamLen;i++)
		{
			if(iniFile.SelectSection(lSectionName))
		    {
				mapData.clear();
				iniFile.GetStringParams(mapData);
				std::map<std::string, std::string>::iterator  it=mapData.find(ParamFmt[i]);
				if(it==mapData.end())
				{
					return -1;
				}
				else{
					configParam.append(it->second);
				}
				lSectionName+=(i>0?".":"")+ParamFmt[i];
		    }
			else if(i>1)
			{
				int pos= lSectionName.find_last_of(".");
				if((pos!=std::string::npos)&&(pos<(lSectionName.length()-1)))
				{
					if(lSectionName[pos+1]=='*'){

						return -1;
					}
					lSectionName=lSectionName.substr(0,pos+1)+"*";
					i--;
				}
				else{

					return -1;
				}
			}
	    }
		if(configParam.length() > 0)
		{
			if((configParam[configParam.length()-1]=='.')||(configParam[configParam.length()-1]=='/'))
			{
				return -2;
			}
			paramTranslated = configParam;
		}

	}

	return configParam.length();
}

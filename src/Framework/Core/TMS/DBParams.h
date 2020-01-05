/*
 * DBParams.h
 *
 *  Created on: 16 Oct 2019
 *      Author: Eid
 */

#ifndef SRC_FRAMEWORK_CORE_TMS_DBPARAMS_H_
#define SRC_FRAMEWORK_CORE_TMS_DBPARAMS_H_

#include<string>
#include"Framework/AppComponents/Config/IConfigProvider.h"
#include "Framework/Core/TMS/ConfigDB.h"


enum ConfigNames
{
	ACQUIRER,MERCHANT,TERMINAL,CARD,ISSUER,HOSTMERCHANTCONFIG,INSTALLMENT
};

class DBParams
{
public :
	DBParams();
	int ProcessConfigParams(std::string aBaseDir);
	bool AddNewConfig(std::string config);
	int RemoveUserConfig();
	std::string getUserConfigFile();
	bool ParseParmeter(std::string& param,std::string& DBparam,bool& isCommParam,int& rowid);
	//bool SetDBParameter(std::string& param,std::string& value,bool isCommParam=false,int rowid=0);
	bool SetDBParameter(std::string& param,std::string& value,bool isCommParam=false,std::string rowid="");
	int TranslateParmeterName(std::string& param,std::string& paramTranslated,bool& isCommParam,std::string& rowid);
	void tokenize(std::string const &str, const char delim,std::vector<std::string> &out);
private:

	void PrintParamValue(std::string& param);

	//bool LoadConfig(std::string DBparam,unsigned int rowid = 0);
	bool LoadConfig(std::string DBparam,std::string rowid = "");
	std::string getConfig(std::string param);
	int removeFile(const char* FileName,std::string aBaseFile);
	bool ValidateParam(std::string param);
	bool is_number(const std::string &s) ;

	config::IConfigProvider* mConfigProvider = 0;
};


#endif /* SRC_FRAMEWORK_CORE_TMS_DBPARAMS_H_ */

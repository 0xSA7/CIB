/*
 * IConfigProvider.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef ICONFIGPROVIDER_H_
#define ICONFIGPROVIDER_H_

#include <string>
#include <map>

#ifdef _VRXEVO
static const std::string&  DB_BASE_DIR = "";
#else
static const std::string& DB_BASE_DIR = "flash/";
#endif

/// Database name of ConfigStore
const std::string DB_NAME_CONFIG = DB_BASE_DIR + "main";
const std::string DB_FILE_NAME_CONFIG = /*DB_BASE_DIR +*/ "App_Config.db";
const std::string DB_FILE_NAME_CONFIG_BKUP = /*DB_BASE_DIR +*/ "App_Config_BkUp.db";
const std::string DB_FILE_NAME_COMMS = /*DB_BASE_DIR +*/ "comms_Config.db";
const std::string DB_FILE_NAME_COMMS_BKUP = /*DB_BASE_DIR +*/ "comms_Config_BkUp.db";
const std::string DB_FILE_NAME_ONSITE_CONFIG = /*DB_BASE_DIR +*/ "Onsite_Config.db";

namespace config
{

/*
 *
 */
class IConfigProvider
{
public:

   /**
     * @brief Retrieve the key's value from the config store
     * @param[in] key path to requested key
     * @param[out] value of key in ConfigStore
     * @return true, if value found for the key. false, if value is not found for the key
     *
     */
    virtual bool get(const std::string &key, std::string & value) = 0;
    virtual bool get(const std::string &key, bool & value) = 0;
    virtual bool get(const std::string &key, int & value) = 0;
    virtual bool get(const std::string &key, long & value) = 0;
    virtual bool get(const std::string &key, std::map<std::string, std::string> & value) = 0;  //  used for tagged array
    virtual bool get(const std::string &key, std::string & value, int & len) = 0;
    /**
     * @brief Set the value against the key at the config store
     * @param[in] key path to requested key
     * @param[in] value of key in ConfigStore
     * @return true, if the operation succeed. false, if the operation fail
     *
     */
    virtual bool set(const std::string &key, const char *value) = 0;
    virtual bool set(const std::string &key, const std::string& value) = 0;
    virtual bool set(const std::string &key, int value) = 0;
    virtual bool set(const std::string &key, long value) = 0;
    virtual bool set(const std::string &key, bool value) = 0;
    virtual bool set(const std::string &key, std::string value, int len) = 0;

	virtual bool reset() = 0;

	std::string getDB_File_Name_Config(){
		return mDB_FILE_NAME_CONFIG;
	}
	std::string getDB_File_Name_Comm(){
		return mDB_FILE_NAME_COMMS;
	}
protected:
    std::string mBaseDir;
	std::string mDB_FILE_NAME_CONFIG;
	std::string mDB_FILE_NAME_CONFIG_BKUP;
	std::string mDB_FILE_NAME_COMMS;
	std::string mDB_FILE_NAME_COMMS_BKUP;
	std::string mDB_FILE_NAME_ONSITE_CONFIG;
};

} /* namespace config */
#endif /* ICONFIGPROVIDER_H_ */

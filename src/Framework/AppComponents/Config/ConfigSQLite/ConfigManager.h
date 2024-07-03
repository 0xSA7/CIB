/**
 * @brief Wrapper above the AdkComponent-Infoservice to ease the operations against the config store
 *
 * @note config store will maintain the tables like card, terminal, merchant and etc.
 */

#ifndef CONFIGMANAGER_H_
#define CONFIGMANAGER_H_

#include <pthread.h>
#include <string>
#include <vector>
#include <inf/infodb.h>
#include <sqlite/sqlite3.h>
#include "ConfigModel.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"

#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif

namespace app_controller
{
	class ApplicationContextOwner ;
}
// \TODO LBR: temp fix until all VC are refactored using BViewController
class BaseViewController ;

namespace configsetupcontroller // \TODO LBR: temp fix until ConfigSetupController is refactored using BViewController
{
    class ConfigSetupController ;
}
namespace config
{
#define TABLE_COLUMN_SEPARATOR "."

/**
 * @brief function to compare the values
 *
 */
typedef bool (*compare)(const std::string & p1, const std::string & p2);

/**
 * @brief Listing the position of record in the database
 *
 */


enum Position
{
    Begin = 1, current, Next, End
};

typedef enum
{
    // supported data types
    NUMERIC =1, BOOL, ALPHA, ALPHANUMERIC, AMOUNT, PERCENTAGE
} DataType;


/**
 *
 */
class FieldDetails {
private:
    std::string m_fieldName;
    std::string m_promptName;
    DataType m_type; // INTEGER, REAL, TEXT
    std::string m_value;
    bool m_viewOption;
    bool m_editOption;
    bool m_title;
public:
    std::string getFieldName() const;
    std::string getPromptName() const;
    bool isEditOption() const;
    bool isViewOption() const;
    void setEditOption(bool editOption);
    void setFieldName(std::string fieldName);
    void setPromptName(std::string promptName);
    void setViewOption(bool viewOption);
    std::string getValue() const;
    bool isTitle() const;
    void setTitle(bool m_title);
    void setValue(std::string value);
    DataType getType() const;
    void setType(DataType m_type);

};


template <class _Type>
class ConfigMutex
{
public:
	_Type &configMutex;
	ConfigMutex(_Type &mutex):configMutex(mutex)
	{
		 pthread_mutex_lock(&configMutex);
	}
	~ConfigMutex()
	{
		pthread_mutex_unlock(&configMutex);
	}
private:
	ConfigMutex(const ConfigMutex &);
};

class ConfigInfoDb
{
public:
	InfoDBHandle *handle;
	ConfigInfoDb(std::string fileName);
	~ConfigInfoDb();
private:
	ConfigInfoDb(const ConfigInfoDb &);
};

//ConfigManager object is a singleton.
class ConfigManager : public IConfigProvider
{
    class OnsiteConfigRec
    {
    public:
        std::string id;
        std::string name;
        std::string value;
        std::string dataType;
        std::string source;
        std::string destination;
    };

	friend class app_controller::ApplicationContextOwner ;
	friend class ::BaseViewController ;  // \TODO LBR: temp fix until all VC are refactored using BViewController
	friend class configsetupcontroller::ConfigSetupController ; // \TODO LBR: temp fix until ConfigSetupController is refactored using BViewController

public:
	static ConfigManager * getInstance(std::string aBaseDir="");
	static int DestroyConfigInstance();
    virtual ~ConfigManager();
    /*
     * @brief get the record number and record name from the specified table
     * @parm[in] tableName name of the table
     * @parm[out] recordCount record count for specified table
     * @parm[out] recordNames record names for specified table
     * return true if valid record found; false, if not.
     */
    bool getConfigRecordCount(std::string tableName, int & recordCount,
            std::vector<std::string> & recordNames);

    bool getConfigRecordName(std::string tableNameValue, int recordId,
            std::string& recordName);
    /*
    * @brief get the record data or details for specified table and record index
    * @parm[in] tableName name of the table
    * @parm[in] recordNumber record index for specified table
    * @parm[out] recordData record details for specified table
    * return true if valid record found; false, if not.
    */
    bool getConfigRecordData(std::string tableName, int recordNumber,
            std::vector<FieldDetails> & recordData);

    /**
     * @brief Retrieve the key's value from the config store
     * @param[in] key path to requested key
     * @param[out] value of key in ConfigStore
     * @return true, if value found for the key. false, if value is not found for the key
     *
     */
    bool get(const std::string &key, std::string & value);
    bool get(const std::string &key, bool & value);
    bool get(const std::string &key, int & value);
    bool get(const std::string &key, long & value);
    bool get(const std::string &key, std::map<std::string, std::string> & value);  //  used for tagged array
    bool get(const std::string &key, std::string & value, int & len);
    bool getByIndex(const std::string &key, std::string & value,int index);
    bool getByID(const std::string &key, std::string & value,int index);
    /**
     * @brief Set the value against the key at the config store
     * @param[in] key path to requested key
     * @param[in] value of key in ConfigStore
     * @return true, if the operation succeed. false, if the operation fail
     *
     */
    bool setByIndex(const std::string &key, const std::string& value,int index);

    bool set(const std::string &key, const std::string& value);
	bool set(const std::string &key, const char *value) { std::string _v(value); return set(key, _v); }
    bool set(const std::string &key, int value);
    bool set(const std::string &key, long value);
    bool set(const std::string &key, bool value);
    bool set(const std::string &key, std::string value, int len);

	bool reset();

    /**
     * @brief Try to load a record by the search context and application's customized compare function
     * @param[in] tableName Table name to be searched; One table is supported as of now
     * @param[in] searchContext It is a map contains column name and column reference value; key value pair is mapped as name and value
     * @param[in] predMap application's customized compare function is listed against column name; key value pair is mapped as name and compare function
     * @return true, if it succeeds the query with no. of record is greater than 0. false, if it fails or result set is empty
     *
     */
    bool loadConfig(std::string tableName,
            std::map<std::string, std::string> searchContext = std::map<std::string, std::string>(),
            std::map<std::string, compare> predMap = std::map<std::string, compare>());

    bool loadConfig(std::string tableName, int index);
    bool deleteConfig(std::string tableName);

    /**
     * @brief Appending a new record in the table
     * @param[in] values collection of name and value to form a record
     * @param[in] tableName name of the table
     * @param[in] pos Position, where the record will be inserted
     *
     */
    bool appendConfigRecord(std::map<std::string, std::string> record,
    std::string tableName, Position pos = End);
    bool readConfigRecord(std::string tableName, std::map<std::string, std::string> & record, Position pos = Begin);
    bool deleteConfigRecord(std::string tableName,
            std::map<std::string, std::string> searchContext = std::map<std::string, std::string>(),
            std::map<std::string, compare> predMap = std::map<std::string, compare>());

    /**
     * @brief Initialize the configStore with MetaFile and DataFile
     * @return true, if the operation succeed; false, if the operation fail
     */
    bool initialize();

    /**
     * @brief Restore the config store
     */
    bool restore();

    bool exportDB(std::string fileName);

    bool importPartialDB(); //MKK -- 020724 -- for creating new tables

    /**
     * @brief This function will be deleted; For debug purpose alone, this fn is added
     * @param[in] tableName table records to be dumped, based on previous query
     * @return true, if the operation succeed; false, if the operation fail
     */
    bool dumpRecord(std::string tableName);

    /**
     * @brief This function will insert/append a new record in the config store
     * @param[in] configId table name
     * @param[in] keyId column name or "ALL"
     * @return true, if it add record; false, if the operation fails
     */
    bool AddConfig(const std::string &configId, const std::string &keyId, const std::string &values);
    bool AddNewConfig(const std::string TableName, const std::string ColumnName);
    /**
     * @brief This function will insert or replace a new record in the config store. If a record with same primary key
     * exist, it will delete the the record and create a record with @param[in] values
     * @param[in] configId table name
     * @param[in] keyId column name or "ALL"
     * @return true, if it add record; false, if the operation fails
     */
    bool UpdateConfig(const std::string &configId, const std::string &keyId, const std::string &values);

    bool ResetConfig(const std::string &configId);
    bool DeleteConfig(const std::string key,const std::string value);
    bool reset(std::string key,std::string value);
    bool IsConfigManagerInitialized();
    int disConnectToDatabase();
    int ReInitialize();
    bool getTableNameValue(std::string tableName, std::string &tableNameValue,std::string separator = TABLE_COLUMN_SEPARATOR);

    bool getFieldAndTableNameFromKey(std::string key, std::string & tableName, std::string & fieldName,
               std::string separator = TABLE_COLUMN_SEPARATOR);

    bool getFielTabledAndDatabaseNameFromKey(std::string key, std::string & fieldName, std::string & tableName,
            std::string & databaseName, std::string separator = TABLE_COLUMN_SEPARATOR);

private:
    // Disabling default constructor
    ConfigManager(std::string aBaseDir="");


    bool save();
    bool load();
    bool getFieldNameFromKey(std::string key, std::string & fieldName, std::string separator = TABLE_COLUMN_SEPARATOR);
    bool getTableNameFromKey(std::string key, std::string & tableName, std::string separator = TABLE_COLUMN_SEPARATOR);
    bool getDatabaseNameFromKey(std::string key, std::string & databaseName, std::string separator = TABLE_COLUMN_SEPARATOR);


    std::map<std::string, int> getColumnListByStatement(sqlite3_stmt * stmt);
    std::string formSelectSqlQuery(std::string tableName, std::map<std::string, std::string> searchContext,
    std::map<std::string, compare> predMap);
    std::string formUpdateSqlQuery(std::string tableName, ConfigTable * configTable,
            std::map<std::string, std::string> updateFieldList);
    int connectToDatabase();

    bool getContext(std::string key, sqlite3_stmt ** stmt);
    bool getContextByIndex(std::string key, sqlite3_stmt ** stmt,int index);

    bool getContextByID(std::string key, sqlite3_stmt ** stmt,int index);
    /**
     * @brief Checks the table context is loaded into the config manager and load the table context if it is not loaded; Ensure the field belongs to the table
     * @param[in] tableName name of the table
     * @param[in] fieldName name of the field
     * return true, if the field is available in the table's context; false , if is not.
     */
    bool updateContextAndValidate(std::string tableName, std::string fieldName);
    void clearConfigManager();

    bool dropDatabase();
    bool getTableNameList(std::vector<std::string> & tableNames);
    bool dropTable(std::string tableName);
    bool InitializeOnsiteConfigDatabase();
    bool InitializeConfigDatabase();
    bool InitializeCommsDatabase();
    int BackupOnsiteConfiguration(bool & result);
    int RestoreOnsiteConfiguration(bool & result);
    int AttachDB(sqlite3 * dbPtr, std::string dbFileName, std::string dbAliasName);
    int DetachDB(sqlite3 * dbPtr, std::string dbAliasName);
    int GetOnsiteDbRecords(sqlite3 * sqliteOnsiteDb, bool isActive, std::vector<OnsiteConfigRec> & onsiteCfgDetail);
    int UpdateOnsiteDB(sqlite3 * sqliteOnsiteDb, std::vector<OnsiteConfigRec> & onsiteCfgDetail);
    int UpdateConfigDB(sqlite3 * sqliteOnsiteDb, std::vector<OnsiteConfigRec> & onsiteCfgDetail);

    bool ConfigMgrInitialized;
    static ConfigManager * configManager;
    std::map<std::string, config::ConfigTable *> configSearchContexts;
    sqlite3 *sqliteDb;
    std::vector<std::string> sqliteCommands;
    std::vector<std::string> sqliteFieldCommands;
    std::map<std::string, std::vector<FieldDetails> > tableDetails;
    static pthread_mutex_t configMutex;
public:

	void traceCommDB();
};

} /* namespace config */

#endif /* CONFIGMANAGER_H_ */


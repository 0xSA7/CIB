#if 0
#ifndef SPS_CONFIGPROCESSOR_H
#define SPS_CONFIGPROCESSOR_H
#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include <string>
#include <vector>
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "SPSAcquirerError.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\AppComponents\Config\IConfigProcessor.h"
#include "Framework\AppComponents\Config\ApplicationConfiguration.h"

using namespace std;
#define TAG_BYTES     2
#define LENGTH_BYTES  2

#define FORMAT_NUMERIC 		 "n"
#define FORMAT_ALPHABETIC 	 "a"
#define FORMAT_ASCII 		 "ans"
#define FORMAT_TIME_HHMMSS 	 "hhmmss"
#define FORMAT_NO_VALIDATION "NA"
#define FORMAT_BINARY        "b"

#define DATA_NO_VALIDATION 			 "NA"
#define CONFIG_APCA_CARD_TABLE 		 "APCA_CARD"
#define CONFIG_EMV_CAPK_KEYS_TABLE	 "EMV_CAPK_KEYS"
#define CONFIG_EMVCT_SCHEME_TABLE 	 "EMVCT_SCHEME_CONFIG"
#define CONFIG_EMVCTLS_SCHEME_TABLE  "EMVCTLS_SCHEME_CONFIG"
#define CONFIG_EMV_AID_TABLE 		 "EMV_AID_CONFIG"
#define CONFIG_EMV_TERM_TABLE        "EMV_TERM_CONFIG"
#define CONFIG_NAME_CARD         	 "CARD"
#define CONFIG_NAME_ISSUER           "ISSUER"

#define CTG_COL_SINGLE_REC 		  "COL_SINGLE_REC"
#define CTG_COL_MULTIPLE_REC 	  "COL_MULTIPLE_REC"
#define CTG_ALL_COLUMN_MULTI_REC  "ALL_COLUMN_MULTI_REC"
#define CTG_CUSTOM			      "CUSTOM"

#define CONFIG_NAME_ID 		   "ID"
#define CONFIG_NAME_ALL 	   "ALL"
#define SPS_STATUS_IMPLEMENTED "I"
#define SPS_STATUS_APPLIED     "A"

#define STR_COMMA ","
#define STR_DBQUERY_SEPARATOR "','"
#define IP_PROFILE_NUMBER_DIFFERENCE 1
#define NO_OF_CONNECTION_PROFILES 6
#define PRIMARY_PROFILE_NUMBER 0
#define SECONDARY_PROFILE_NUMBER 1
#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif

struct ConfigParameters {
	std::string _tag;
	std::string _value;
	std::string _configId;
	std::string _keyId;
	std::string _category;
	int _length;
};

struct CommsParams {
	std::string key;
	std::string media;
	std::string value;
	int profilenumber;
};
enum ValidationType {
	NONE = 0, FIXED, RANGE, CUSTOM
};

class SPSConfigProcessor: public IConfigProcessor,
		protected config::ApplicationConfiguration {
public:
	static SPSConfigProcessor *cProcessor;
	std::vector<struct CommsParams> CommsVector;
	//static SPSConfigProcessor* getInstance(config::IConfigProvider* configProvider);

	/**
	 * @brief Parse  the data into tag, length and value, validate and stores status as 'A'-Applied in SPS_PARAMEERS table
	 * @param[in] buffer and size of buffer
	 * @param[out] offset position in buffer in case of bad tag
	 */
	int CacheConfiguration(const std::string /*[in]*/&inDataBuffer,
			int /*[in]*/bufferSize, int /*[out]*/&offset);

	/**
	 * @brief Read all rows with status 'A' and applies to corresponding tables
	 * @ returns trOk if success else corresponding Error code
	 */
	int ImplementConfiguration();
private:
	//config::IConfigProvider* configProvider;

	/**
	 * @brief Constructor
	 */
	//SPSConfigProcessor(config::IConfigProvider* configProvider);
	/**
	 * @brief Copy Constructor
	 */
	SPSConfigProcessor(const SPSConfigProcessor& Object) {
	}

	~SPSConfigProcessor() {
	}

	/**
	 * @brief Apply values to corresponding tables
	 * @param[in] struct confParams which has all necessary values
	 */
	int ApplyTags(ConfigParameters &confParams);
	int UpdateAcquirerTable();
	int UpdateMerchantBatchNumbers(std::string value);
	int InitializeMerchantBatchNumbers();
	int ApplyCustomTags(ConfigParameters &confParams);
	int ValidateTags(const std::string& /*[in]*/buffer,
			const std::string /*[in]*/&validationData,
			const std::string /*[in]*/&tag, int validationType);
	bool ValidateRange(const std::string& /*[in]*/rangeBuffer,
			const std::string& /*[in]*/rangeData);
	bool ValidateCustom(const std::string& /*[in]*/customBuffer,
			const std::string& /*[in]*/rangeData,
			const std::string /*[in]*/&tag);
	bool ValidateFixed(const std::string& /*[in]*/fixedBuffer,
			const std::string& /*[in]*/tokenData);
	int ValidateFormat(const std::string &value, const string& format);
	bool IgnoreTag(const std::string &tag);
	int ApplyIssuerTags(ConfigParameters &confParams);
	int ApplyVendorSpecificTags(ConfigParameters &confParams);
	int ApplyHostIp(ConfigParameters &confParams);
	int ApplyHostPort(ConfigParameters &confParams);
	int ApplyApn(ConfigParameters &confParams);
	int ApplyGprsUserName(ConfigParameters &confParams);
	int ApplyGprsUserPassword(ConfigParameters &confParams);
	int ApplyTerminalIP(ConfigParameters &confParams);
	int ApplyTerminalGateway(ConfigParameters &confParams);
	int ApplySubnetMask(ConfigParameters &confParams);
	int ApplyPrimaryDNS(ConfigParameters &confParams);
	int ApplySecondaryDNS(ConfigParameters &confParams);
	int GetRowNumberfromTag(std::string &tag,std::string &rowNumber);
	int ApplyPabxPrefix(std::string &pabxPrefix);
	int ApplyPhoneNumber(std::string &phoneNumber,int profileNumber);
	std::string getIpMedia();
};

#endif
#endif

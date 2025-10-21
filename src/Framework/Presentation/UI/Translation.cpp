/**
 * @file
 * @brief Implementation of class Translation
 */
#include "Translation.h"

#include <cstring>
#include <html/gui.h>
#include <html/prt.h>
#include <map>
#include "direct.h"
// USE here the full Printer.h path otherwise for VOS2 it will take printer.h from SDK.
#include "Framework/Presentation/Printer/Printer.h"

int Translation::m_localeId = LOCALE_NOT_SET;

Translation::Languages Translation::m_locales;

void Translation::initialize()
{
    // Read locale list from configuration
    m_locales.push_back(Language("English", "en.ctlg"));
    m_locales.push_back(Language("Arabic", "ar.ctlg"));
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

std::string Translation::getResponseMessage(const char *respCode){
	std::string responseMessage ="";
	static std::map<std::string,std::string> responseTable{
			{"00","APPROVED"},
			{"01","Refer To Card Issuer"},///not ofund in the excel sheet------------->1
			{"02","REFER CARD ISSUER"},//"DECLINED-2 REFER TO ISSUER"
			{"03","INVALID MERCHANT"},//"DECLINED-3 CALL BANK",
			{"04","DO NOT HONOR"},//"DECLINED-4 DO NOT HONOR",
			{"05","UNABLE TO PROCESS"},//"DECLINED-5 CALL BANK",
			{"06","INVALID TRANSACTION \nTERM"},//"DECLINED-6 CALL BANK",
			{"07","Pick up Card SC"},///not ofund in the excel sheet------------->2
			{"08","ISSUER TIME OUT"},//new "DECLINED-8 ISSUER TIME OUT"
			{"09","Please Insert Correct Data"},//new "enter invalid RRN"
			{"11","V.I.P Approval"},///not ofund in the excel sheet--------------->3
			{"12","INVALID TRANSACTION"},//"DECLINED-12 INVALID TRANSACTION",
			{"13","INVALID AMOUNT"},//"DECLINED-13 INVALID AMOUNT",
			{"14","INVALID CARD"},//"DECLINED-14 INVALID CARD",
			{"15","No Such Issuer"},///not ofund in the excel sheet---------->4
			{"17","INVALID CAPTURE DATE"},//"DECLINED-16 INVALID DATE"},//new
			{"18", "System update is running - Please try again in a few Minutes"},
			{"19","SYSTEM ERROR REENTER"},//"DECLINED-19 CALL BANK",
			{"20","NO FROM ACCOUNT"},///"DECLINED-20 INVALID ACCOUNT"},//new
			{"21","NO TO ACCOUNT"},//"DECLINED-21 INVALID ACCOUNT",
			{"22","NO CHECKING ACCOUNT"},//"DECLINED-22 NO CHECKING ACCOUNT"},//new
			{"23","NO SAVING ACCOUNT"},//"DECLINED-23 NO SAVING ACCOUNT"},//new
			{"24","NO CREDIT ACCOUNT"},//"DECLINED-24 NO CREDIT ACCOUNT"},//new
			{"25","Unable To Locate Record in File"},///not ofund in the excel sheet------------>5
			{"28","File is Temproraily \nunavailable"},///not ofund in the excel sheet-------------->6
			{"30","MESSAGE FORMAT ERROR"},//"DECLINED-30 CALL BANK"},//WME(190804)-->
			{"31","PREAUTH NO REQUEST"},//"DECLINED-31 PREAUTH NO REQUEST",
			{"32","PREAUTH DUPLICATE COMP"},//"DECLINED-32 PREAUTH DUPLICATE COMP"},//new
			{"33","PREAUTH EXPIRED"},//"DECLINED-33 PREAUTH EXPIRED"},//new
			{"34","PREAUTH AMT EXCEEDED"},//"DECLINED-34 PREAUTH AMT EXCEEDED"},//new
			{"35","PREAUTH AMT ADJUST"},//"DECLINED-35 PREAUTH AMT ADJUST"},//new
			{"39","TRANSACTION NOT \nALLOWED"},//"DECLINED-39 TXN NOT ALLOWED",
			{"41","HOT CARD"},//"DECLINED-41 KEEP CARD",
			{"42","SPECIAL PICK UP"},//"DECLINED-42 KEEP CARD"},//new
			{"43","HOT CARD PICK UP"},//"DECLINED-43 KEEP CARD",
			{"44","PICK UP CARD"},//"DECLINED-44 KEEP CARD"},//new
			{"46","CHIP OFF DECLINED"},//"DECLINED-46 CHIP OFF DECLINED"},//new
			{"47","CHIP UNABLE ONLINE"},//"DECLINED-47 CHIP UNABLE ONLINE"},//new
			{"48","CHIP ARQC FAIL"},//"DECLINED-48 CALL ISSUER BANK"},//new
			{"51","NO FUNDS"},//"DECLINED-51 INSUFFICIENT FUNDS",
			{"52","No Checking Account"},///not ofund in the excel sheet------------->7
			{"53","No Saving Account"},///not ofund in the excel sheet--------------->8
			{"54","EXPIRED CARD"},//"DECLINED-54 EXPIRED CARDS",
			{"55","INCORRECT PIN"},//"DECLINED-55 INCORRECT PIN",
			{"56","NO CARD RECORD"},//"DECLINED-56 NO CARD RECORD"},//new
			{"57","TXN NOT PERMITTED \nON CARD"},//"DECLINED-57 TXN NOT PERMITTED",
			{"58","TXN NOT PERMITTED \nON TERM"},//"DECLINED-58 TXN NOT PERMITTED",
			{"59","SUSPECTED FRAUD"},//"DECLINED-59 SUSPECTED FRAUD"},//new
			{"61","EXCEEDS LIMIT"},//"DECLINED-61 EXCEEDS AMOUNT LIMIT",
			{"62","RESTRICTED CARD"},//"DECLINED-62 RESTRICTED CARD",
			{"63","M A C KEY ERROR"},//"DECLINED-63 CALL BANK",
			{"64","EXCEEDS CASHBACK LIMIT"},//"DECLINED-64 EXCEED CASH LIMIT"},//new
			{"65","EXCEEDS FREQ LIMIT"},//"DECLINED-65 EXCEED FREQ LIMIT",
			{"66","EXCEEDS ACQUIRER LIMIT"},//"DECLINED-66 EXCEED ACQ LIMIT"},//new
			{"67","RETAIN CARD"},//"DECLINED-67 KEEP CARD"},//new
			{"70","PIN KEY ERROR"},//"DECLINED-70 CALL BANK"},//new
			{"75","EXCEEDS PIN RETRY"},//"DECLINED-75 EXCEEDS PIN RETRY"
			{"76","INVALID ACCOUNT"},//"DECLINED-76 INVALID ACCOUNT",
			{"77","Data InCnsistent \nwith Original Message"},//not found in the excel sheet //--HSHM--160314--
			{"78","FUNCTION NOT AVAILABLE"},//"DECLINED-78 CALL BANK"},//new
			{"79","KEY VALIDATION ERROR"},//"DECLINED-79 CALL BANK"},//new
			{"80","PIN LENGTH ERROR"},//"DECLINED-80 CALL BANK",
	//		"81","INVALID PIN BLOCK"},//"DECLINED-81 CALL BANK"},//--170512--HSHM--//210212 hemdan add change the text of response code 81
			{"81","POS key Error \nPlease try again"},//"DECLINED-81 CALL BANK"},//--170512--HSHM--//210212 hemdan add change the text of response code 81
			//"81","PIN Validation Error Please Do Key Exchange"},//290412 aeid
			{"82","INVALID CVV"},//"DECLINED-82 INVALID CVV/CVV2",
			{"83","COUNTER SYNC ERROR"},//"DECLINED-83 CALL BANK",
			{"84","INVALID LIFE CYCLE"},//"DECLINED-84 CALL BANK"},//new
			{"85","NO KEYS TO USE"},//"DECLINED-85 CALL BANK",
			{"86","K M E SYNC ERROR"},//"DECLINED-86 CALL BANK"},//new
			{"87","PIN KEY ERROR"},//"DECLINED-87 CALL BANK"},//new
			{"88","MAC SYNC ERROR"},//"DECLINED-88 CALL BANK"},//new
			{"89","SECURITY VIOLATION"},//"DECLINED-89 CALL BANK"},//new
			{"91","SWITCH NOT AVAILABLE"},//"DECLINED-91 ISSUER DOWN",
			{"92","INVALID ISSUER"},//"DECLINED-92 INVALID ISSUER",
			{"93","INVALID ACQUIRER"},//"DECLINED-93 CALL BANK",
			{"94","INVALID ORIGINATOR"},//"DECLINED-94 INVALID ORIGINATOR"},//new
			{"95","RESPONSE FOR 500 \nSETTLEMENT MESSAGE"},//"DECLINED-95"},//new //--HSHM--160314--
			{"96","SYSTEM ERROR"},//"DECLINED-96 CALL BANK (RC:96)",
			{"99","DUPLICATION TRANSACTION"},//"DECLINED-99 DUPLICATE TRANSACTION"},//new
			{"N0","Force STIP"},
			{"N3","Cash Service Not \nAvailabe"},
			{"N4","Cash Request Exceeds \nIssuer Limits"},
			{"N7","Decline for CVV2 \nfailure"},
			{"P0","Approved; PVID Code \nError"},
			{"P1","Declined; PVID Code \nError"},
			{"P2","Invalid Biller \nInformation"},
			{"Q1","Card Authentication \nFailed"},
			{"XA","Forword to Issuer"},
			{"XD","Forword to Issuer"},
			{"**","Call Help Desk"},
			{"C1","برنامج التقسيط غير متاح"},
			{"C2","المبلغ خارج الحد المسموح - لا يمكن التقسيط"},
			{"C3","لا يمكن تقسيط هذه العملية"}
		};
	//if(responseTable.find(respCode))
		responseMessage = responseTable[std::string(respCode)];
	return responseMessage;
}

std::string Translation::getFlag(const std::string& curr){
	std::string flag ="";
	static std::map<std::string,std::string> flagTable{
		 {"ALL", "al"},
		    {"ARS", "ar"},
		    {"AUD", "au"},
		    {"BSD", "bs"},
		    {"BHD", "bh"},
		    {"BDT", "bd"},
		    {"BBD", "bb"},
		    {"BMD", "bm"},
		    {"BOB", "bo"},
		    {"BWP", "bw"},
		    {"BZD", "bz"},
		    {"BND", "bn"},
		    {"CAD", "ca"},
		    {"LKR", "lk"},
		    {"CLP", "cl"},
		    {"CNY", "cn"},
		    {"COP", "co"},
		    {"CRC", "cr"},
		    {"HRK", "hr"},
		    {"CZK", "cz"},
		    {"DKK", "dk"},
		    {"DOP", "du"},
		    {"GTQ", "gt"},
		    {"HNL", "hn"},
		    {"HKD", "hk"},
		    {"HUF", "hu"},
		    {"ISK", "is"},
		    {"INR", "in"},
		    {"ILS", "il"},
		    {"JMD", "jm"},
		    {"JPY", "jp"},
		    {"KZT", "kz"},
		    {"JOD", "jo"},
		    {"KES", "ke"},
		    {"KRW", "kr"},
		    {"KWD", "kw"},
		    {"LBP", "lb"},
		    {"LVL", "lv"},
		    {"LRD", "lr"},
		    {"LTL", "lt"},
		    {"MOP", "mo"},
		    {"MYR", "my"},
		    {"MUR", "mu"},
		    {"MXN", "mx"},
		    {"MAD", "ma"},
		    {"OMR", "om"},
		    {"NZT", "nz"},
		    {"NGN", "ng"},
		    {"NOK", "no"},
		    {"PKR", "pk"},
		    {"PAB", "pa"},
		    {"PEN", "pe"},
		    {"PHP", "ph"},
		    {"QAR", "qa"},
		    {"RUB", "ru"},
		    {"SAR", "sa"},
		    {"SGD", "sg"},
		    {"ZAR", "za"},
		    {"SEK", "se"},
		    {"CHF", "ch"},
		    {"SYP", "sy"},
		    {"THB", "th"},
		    {"TTD", "tt"},
		    {"AED", "ae"},
		    {"TND", "tn"},
		    {"EGP", "eg"},
		    {"LE", "eg"},
		    {"GBP", "gb"},
		    {"USD", "us"},
		    {"YER", "ye"},
		    {"TWD", "tw"},
		    {"VEF", "ve"},
		    {"AZN", "az"},
		    {"RON", "ro"},
		    {"TRY", "tr"},
		    {"XCD", "ag"},
		    {"XOF", "bj"},
		    {"BGN", "bg"},
		    {"EUR", "eu"},
		    {"UAH", "ua"},
		    {"PLN", "pl"},
		    {"BRL", "br"},
		    {"AMD", "am"},
		    {"BAM", "ba"},
		    {"BYN", "by"},
		    {"BYR", "by"},
		    {"CDF", "cd"},
		    {"DJF", "dj"},
		    {"DZD", "dz"},
		    {"GEL", "ge"},
			{"GIP", "gi"},
			{"IDR", "id"},
			{"KGS", "kg"},
			{"LYD", "ly"},
			{"MDL", "md"},
			{"NAD", "na"},
			{"NPR", "np"},
			{"PYG", "py"},
			{"RWF", "rw"},
			{"TZS", "tz"},
			{"UGX", "ug"},
			{"UYU", "uy"},
			{"XAF", "cm"}
		};
	//if(responseTable.find(respCode))
	flag = flagTable[curr];
	return flag;
}

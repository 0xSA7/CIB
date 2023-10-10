#include "Command.h"
#include "Framework/Core/Utilities/util.h"
#include <log/liblog.h>
#include <fstream>
#include "Framework/AppComponents/AppComponents.h"
#include "Framework/AppComponents/Config/keys.h"

#define AMOUNT_DOL_FILE "./flash/AMOUNT_DOL.txt"
#define ONLINE_DOL_FILE "./flash/ONLINE_DOL.txt"
#define RESPONSE_DOL_FILE "./flash/RESPONSE_DOL.txt"


Command::Command():_cla(""),_ins(""),_p1(""),_p2(""),_len(0),_data(""),_le(""), _commandType(common::CommandType::SETUP_LINK)
{
	
}

void Command::setCLA(std::string cla)
{
	_cla = cla;
}

std::string Command::getCLA()
{
	return _cla;
}

void Command::setINS(std::string ins)
{
	_ins = ins;
}

std::string Command::getINS()
{
	return _ins;
}

void Command::setP1(std::string p1)
{
	_p1 = p1;
}

std::string Command::getP1()
{
	return _p1;
}

void Command::setP2(std::string p2)
{
	_p2 = p2;
}

std::string Command::getP2()
{
	return _p2;
}

void Command::setLen(int len)
{
	_len = len;
}

int Command::getLen()
{
	return _len;
}

void Command::setData(std::string data)
{
	_data = data;
}

std::string Command::getData()
{
	return _data;
}

void Command::setLE(std::string le)
{
	_le = le;
}

std::string Command::getLE()
{
	return _le;
}

void Command::setCommandType(common::CommandType commandType)
{
	_commandType = commandType;
}

common::CommandType Command::getCommandType()
{
	return _commandType;
}
void Command::setCommandType()
{
	if (getP1() == "01" && getP2() == "00")
		_commandType = common::CommandType::CLEAR_AID_LIST;
	else if (getP1() == "02" && getP2() == "00")
		_commandType = common::CommandType::SUBMIT_PUBLIC_KEYS;
	else if (getP1() == "00" && getP2() == "00")
		_commandType = common::CommandType::SUBMIT_AID;
	else if (getP1() == "03" && getP2() == "00")
		_commandType = common::CommandType::REVOKE_PUBLIC_KEYS;
	else if (getP1() == "04" && getP2() == "00")
			_commandType = common::CommandType::CLEAR_PUBLIC_KEYS;
	else if (getP1() == "06" && getP2() == "00")
		_commandType = common::CommandType::CONFIGURING_DISPLAY;
	else if (getP1() == "07" && getP2() == "00")
		_commandType = common::CommandType::SETTING_AMOUNT_DOL;
	else if (getP1() == "07" && getP2() == "01")
		_commandType = common::CommandType::SETTING_ONLINE_DOL;
	else if (getP1() == "07" && getP2() == "02")
		_commandType = common::CommandType::SETTING_RESPONSE_DOL;
	else if (getP1() == "17" && getP2() == "00")
		_commandType = common::CommandType::EXCHANGE_KEY;
	else if (getP1() == "11" && getP2() == "00")
		_commandType = common::CommandType::SELECT_CURRENCY;
	else if (getP1() == "10" && getP2() == "00")
		_commandType = common::CommandType::START_EMV_TRX;
	else if (getP1() == "13" && getP2() == "00")
		_commandType = common::CommandType::GET_EMV_TRX_DATA;
	else if (getP1() == "14" && getP2() == "00")
		_commandType = common::CommandType::EMV_PIN_BYPASS;
	else if (getP1() == "15" && getP2() == "00")
		_commandType = common::CommandType::COMPLETE_EMV_TRX;
	else if (getP1() == "16" && getP2() == "00")
		_commandType = common::CommandType::STOP_EMV_TRX;
}




void Command::disassembleCommand(std::string data)
{
	DBGF_TRACE("CarrefourLog disassembleCommand Data:\t %s",data.c_str());
	int index = 0;
	setCLA(data.substr(index, 2));
	index += 2; // CLA len

	setINS(data.substr(index, 2));
	index += 2; // INS len

	setP1(data.substr(index, 2));
	index += 2; // P1 len

	setP2(data.substr(index, 2));
	index += 2; // P2 len

	setLen(utility::util::getHexLength(data.substr(index, 4)));
	index += 4; // len

	if (getLen() > 0) {
		setData(data.substr(index, (_len * 2)));

		index = index + (getLen() * 2);
	}

	setLE(data.substr(index, 2));
	setCommandType();
}


void Command::display() {
	DBGF_TRACE("CarrefourLog Data:\t");

	DBGF_TRACE("CarrefourLog \tCLA:\t%s", getCLA().c_str());
	DBGF_TRACE("CarrefourLog \tINS:\t%s", getINS().c_str());
	DBGF_TRACE("CarrefourLog \tP1:\t%s", getP1().c_str());
	DBGF_TRACE("CarrefourLog \tP2:\t%s", getP2().c_str());
	DBGF_TRACE("CarrefourLog \tLen:\t%d", getLen());

	if (getLen() > 0) {
		DBGF_TRACE("CarrefourLog \tData:\t%s", getData().c_str());
//		if(getP1()=="13" && getP2()=="00"){
//			setLen(49);
//			setData("DF070400000000DF080100DF0901005F2A0209789F0206000000009153DF1D113030303030313232333030373133313936");
//			DBGF_TRACE("CarrefourLog \tLen:\t%d", getLen());
//			DBGF_TRACE("CarrefourLog \tData:\t%s", getData().c_str());
//		}
		disAssembleCommandData();
	}
	DBGF_TRACE("CarrefourLog \tLE:\t%s", getLE().c_str());
}

void Command::disAssembleCommandData() {

	switch (getCommandType()) {
	case common::CommandType::SUBMIT_AID:
		disAssembleSubmitAIDCommand();
		break;

	case common::CommandType::CONFIGURING_DISPLAY:
		disAssembleConfigureDisplayCommand();
		break;

	case common::CommandType::SETTING_AMOUNT_DOL:
	case common::CommandType::SETTING_ONLINE_DOL:
	case common::CommandType::SETTING_RESPONSE_DOL:
		disAssembleDOLCommand();
		break;


	case common::CommandType::EXCHANGE_KEY:
		disAssembleExchangeKeyCommand();
		break;

	case common::CommandType::START_EMV_TRX:
	case common::CommandType::GET_EMV_TRX_DATA:
	case common::CommandType::COMPLETE_EMV_TRX:
		disAssembleTLVCommand();
		break;
	}
}

void Command::disAssembleSubmitAIDCommand()
{
	int index = 0;
	int count = utility::util::getHexLength(getData().substr(index, 2));
	DBGF_TRACE("\t\tCount:\t\t%d", count);
	index += 2;// count len
	
	DBGF_TRACE("\t\t=================================");
	for (int i = 0; i < count; i++) {
		int AIDLen = utility::util::getHexLength(getData().substr(index, 2));
		DBGF_TRACE("\t\tAIDLen:\t\t%d", AIDLen);
		index += 2;// AIDLen len

		std::string AID = getData().substr(index, (AIDLen * 2));

		DBGF_TRACE("\t\tAID:\t\t%s", AID.c_str());
		index = index + (AIDLen * 2);// AID len

		std::string verNum = getData().substr(index, 4);
		DBGF_TRACE("\t\tVerNum:\t\t%s", verNum.c_str());
		index += 4;// verNum len

		std::string LowestAppVer = getData().substr(index, 4);
		DBGF_TRACE("\t\tLowestAppVer:\t\t%s", LowestAppVer.c_str());
		index += 4;// LowestAppVer len

		std::string Priority = getData().substr(index, 2);
		DBGF_TRACE("\t\tPriority:\t\t%s", Priority.c_str());
		index += 2;// Priority len

		std::string ASI = getData().substr(index, 2);
		DBGF_TRACE("\t\tASI:\t\t%s", ASI.c_str());
		index += 2;// ASI len
		DBGF_TRACE("\t\t=================================");
	}
}
void Command::disAssembleConfigureDisplayCommand()
{
	int index = 0;
	int timeout = utility::util::getHexLength(getData().substr(index, 4));
	DBGF_TRACE("\t\tTimeout:\t\t%d", timeout);
	index += 4;// timeout len

	std::string language = getData().substr(index, 4);
	DBGF_TRACE("\t\tLanguage:\t\t%s", language.c_str());
	index += 4;// language len
}
void Command::disAssembleDOLCommand()
{
	std::string dolName ="";
	std::string content ="";

	switch (getCommandType()) {

	case common::CommandType::SETTING_AMOUNT_DOL:
		dolName= AMOUNT_DOL_FILE;
		break;
	case common::CommandType::SETTING_ONLINE_DOL:
		dolName= ONLINE_DOL_FILE;
		break;
	case common::CommandType::SETTING_RESPONSE_DOL:
		dolName= RESPONSE_DOL_FILE;
		break;
	}


	int index = 0;
	std::string tag, len;
	DBGF_TRACE( "\t\tTag:\t\tLength");

	while (index < (getLen() *2)) {
		tag = getData().substr(index, 2);
		if (tag == "5F" || tag == "9F" || tag == "DF") {
			index += 2;
			tag += getData().substr(index, 2);
		}
		index += 2;
		len = getData().substr(index, 2);
		index += 2;
		DBGF_TRACE("\t\t%s\t\t%s", tag.c_str(),len.c_str());

		content.append(tag).append(":").append(len).append("\n");
	}

	std::ofstream dolFile(dolName);
	if(dolFile.is_open()){
		dolFile << content;
		dolFile.close();
	}

}
void Command::disAssembleExchangeKeyCommand()
{
	DBGF_TRACE("\t\tWorking Key:\t%s", getData().c_str());
	AppComponents::getInstance()->getConfig()->set(config::CONFIG_ACQUIRER_WORKING_KEY,getData());
}
void Command::disAssembleTLVCommand()
{
	tlvList.clear();
	int index = 0;
	std::string tag, len,value;
	int iLen = 0;
	DBGF_TRACE( "\t\tTag:\t\tLength\t\tValue" );
	while (index < (getLen() * 2)) {
		tag = getData().substr(index, 2);
		if (tag == "5F" || tag == "9F" || tag == "DF") {
			index += 2;
			tag += getData().substr(index, 2);
		}
		index += 2;
		len = getData().substr(index, 2);
		index += 2;
		iLen = utility::util::getHexLength(len);
//		if(tag =="8A"){
//			iLen=3;
//		}
		value = getData().substr(index, iLen*2);
		index +=( iLen*2);
		DBGF_TRACE("\t\t%s\t\t%s\t\t%s", tag.c_str(),len.c_str(),value.c_str());
		common::TLV tlv;
		tlv.tag = tag;
		tlv.len = iLen;
		tlv.value = value;
		tlvList.push_back(tlv);
	}
}

common::TLV Command::getTLV(std::string tag){

	if(tlvList.size()>0){
	for(common::TLV _tlv: tlvList){
		if(_tlv.tag == tag)
			return _tlv;
	}
	}
	return common::TLV();
}

std::vector<std::string> Command::getDOL() {

	DBGF_TRACE("CarrefourLog getDOL");
	std::string dolName ="";

	switch (getCommandType()) {

	case common::CommandType::START_EMV_TRX:
		DBGF_TRACE("CarrefourLog AMOUNT_DOL_FILE");
		dolName= AMOUNT_DOL_FILE;
		break;
	case common::CommandType::GET_EMV_TRX_DATA:
		DBGF_TRACE("CarrefourLog ONLINE_DOL_FILE");
		dolName= ONLINE_DOL_FILE;
		break;
	case common::CommandType::COMPLETE_EMV_TRX:
		DBGF_TRACE("CarrefourLog RESPONSE_DOL_FILE");
		dolName= RESPONSE_DOL_FILE;
		break;
	default:
		DBGF_TRACE("CarrefourLog default");
		dolName= AMOUNT_DOL_FILE;
		break;
	}

    std::ifstream dolFile(dolName);
    std::string line = "";
    std::vector<std::string> tags;
    if (dolFile.is_open()) {
        while (std::getline(dolFile, line)) {

        	DBGF_TRACE("CarrefourLog %s",line.c_str());
            tags.push_back(line);
        }
        dolFile.close();
    }
    return tags;
}

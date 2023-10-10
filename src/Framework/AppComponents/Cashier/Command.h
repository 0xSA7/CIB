#pragma once
#include <string>
#include "Framework/Core/Shared/Common.h"
#include <vector>
class Command
{
	std::string _cla;
	std::string _ins;
	std::string _p1;
	std::string _p2;
	int _len;
	std::string _data;
	std::string _le;
	common::CommandType _commandType;

	std::vector<common::TLV> tlvList;

public:
	Command();

	void setCLA(std::string cla);
	std::string getCLA();

	void setINS(std::string ins);
	std::string getINS();

	void setP1(std::string p1);
	std::string getP1();

	void setP2(std::string p2);
	std::string getP2();

	void setLen(int len);
	int getLen();

	void setData(std::string data);
	std::string getData();

	void setLE(std::string le);
	std::string getLE();


	void setCommandType(common::CommandType commandType);
	void setCommandType();
	common::CommandType getCommandType();

	void disassembleCommand(std::string data);
	void disAssembleCommandData();
	void disAssembleSubmitAIDCommand();
	void disAssembleConfigureDisplayCommand();
	void disAssembleDOLCommand();
	void disAssembleExchangeKeyCommand();
	void disAssembleTLVCommand();
	void display();
	common::TLV getTLV(std::string tag);
	std::vector<std::string> getDOL();
};


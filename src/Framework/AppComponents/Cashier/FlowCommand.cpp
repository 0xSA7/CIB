#include "Framework/Core/Utilities/util.h"
#include <log/liblog.h>
#include <iomanip>
#include <sstream>
#include "FlowCommand.h"
#include "Framework/AppComponents/Network/SerialComm.h"
using namespace netutils;
void FlowCommand::DisassembleFlow(std::string flow) {
	
	DBGF_TRACE("CarrefourLog FlowCommand::DisassembleFlow: %s",flow.c_str());
	int index = 0;

	DBGF_TRACE("CarrefourLog ACK");
	if(flow.substr(index, 2) == "06" || flow.substr(index, 2) =="05"){
		std::string message = flow.substr(index, 2);
		SerialComm* lSerCom = SerialComm::GetInstance();
		lSerCom->setACK(message);

		setACK(message);
		index += 2; // ACK len
	}
	DBGF_TRACE("CarrefourLog STX");
	if(flow.size()>index+2){
		setSTX(flow.substr(index, 2));
		index += 2; // STX len
	}
	DBGF_TRACE("CarrefourLog len");
	if(flow.size()>index+4){
		setLen(utility::util::getHexLength(flow.substr(index, 4)));
		index += 4; // len
	}
	DBGF_TRACE("CarrefourLog Control");
	if(flow.size()>index+2){
		setController(flow.substr(index, 2));
		index += 2; // Control
	}
	DBGF_TRACE("CarrefourLog    data");
	if (getLen() > 2) {
		if(flow.size()>index+(getLen() *2)- 4){
			std::string data = flow.substr(index, (getLen() *2)- 4);
			index = index + (_len * 2) - 4;
			_command.disassembleCommand(data);
		}
	}else{
		DBGF_TRACE("CarrefourLog Len <= 2");
		_command.setCommandType(common::CommandType::SETUP_LINK);
	}
	DBGF_TRACE("CarrefourLog LRC");
	if(flow.size()>index+2){
		setLRC(flow.substr(index, 2));
		index += 2;// LRC len
	}
	DBGF_TRACE("CarrefourLog ETX");
	if(flow.size()>index+2){
		setETX(flow.substr(index, 2));
	}
	/*if (getController() == "FE" && getLen() == 2)
		_command.setCommandType(CommandType::SETUP_LINK);*/
	

}

void FlowCommand::display() {

	DBGF_TRACE("CarrefourLog STX:\t%s", getSTX().c_str());
	DBGF_TRACE("CarrefourLog LEN:\t%d", getLen());
	DBGF_TRACE("CarrefourLog Control:\t%s", getController().c_str());
	DBGF_TRACE("CarrefourLog Command:\t%s", utility::util::getCommandName(_command.getCommandType()).c_str());


	if (getLen() > 2) {
		_command.display();
	}
	DBGF_TRACE("CarrefourLog LRC:\t%s", getLRC().c_str());
	DBGF_TRACE("CarrefourLog ETX:\t%s", getETX().c_str());
}



void FlowCommand::setSTX(std::string stx)
{
	_stx = stx;
}

std::string FlowCommand::getSTX()
{
	return _stx;
}

void FlowCommand::setLen(int len)
{
	_len = len;
}

int FlowCommand::getLen()
{
	return _len;
}

void FlowCommand::setController(std::string control)
{
	_controller = control;
}

std::string FlowCommand::getController()
{
	return _controller;
}

void FlowCommand::setLRC(std::string lrc)
{
	_lrc = lrc;
}

std::string FlowCommand::getLRC()
{
	return _lrc;
}

void FlowCommand::setETX(std::string etx)
{
	_etx = etx;
}

std::string FlowCommand::getETX()
{
	return _etx;
}
void FlowCommand::setCommnad(Command command){
	_command = command;
}
Command FlowCommand::getCommnad(){
	return _command;
}

void FlowCommand::setData(std::string data)
{
	_data = data;
}

std::string FlowCommand::getData()
{
	return _data;
}

void FlowCommand::setACK(std::string ack)
{
	_ack = ack;
}

std::string FlowCommand::getACK()
{
	return _ack;
}

std::string FlowCommand::assembleFlow()
{
	std::string response = getSTX();

	std::stringstream ss;
	ss << std::hex << std::setw(4) << std::setfill('0') << getLen();
	response.append(ss.str());
	response.append(getController());
	if (getLen() > 0)
		response.append(_data);


	response.append(utility::util::calculateLRC(response)).append(getETX());

	DBGF_TRACE("CarrefourLog assembleFlow:\t%s", response.c_str());

	return response;
}

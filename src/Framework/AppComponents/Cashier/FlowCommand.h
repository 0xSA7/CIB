#pragma once
#include <string>
#include "Command.h"
class FlowCommand
{
	std::string _ack;
	std::string _stx;
	int _len;
	std::string _controller;
	Command _command;
	std::string _lrc;
	std::string _etx;
	std::string _data;

	
public:
	FlowCommand() :_stx("02"), _len(0), _controller(""), _lrc(""), _etx("03"), _data(""),_ack(""){

	}
	void setSTX(std::string stx);
	std::string getSTX();

	void setLen(int len);
	int getLen();

	void setController(std::string control);
	std::string getController();

	void setLRC(std::string lrc);
	std::string getLRC();

	void setETX(std::string etx);
	std::string getETX();

	void setCommnad(Command command);
	Command getCommnad();

	void setData(std::string data);
	std::string getData();

	void setACK(std::string ack);
	std::string getACK();

	void DisassembleFlow(std::string request);
	void display();

	std::string assembleFlow();
};


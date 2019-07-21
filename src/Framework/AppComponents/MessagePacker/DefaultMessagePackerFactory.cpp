/*
 * MessagePackerFactory.cpp
 *
 *  Created on: 23/06/2014
 *      Author: LionelB1
 */

#include "DefaultMessagePackerFactory.h"
#include "AS2805MessagePacker.h"
#include "ISO8583MessagePacker.h"

DefaultMessagePackerFactory::DefaultMessagePackerFactory() {
	// TODO Auto-generated constructor stub

}

DefaultMessagePackerFactory::~DefaultMessagePackerFactory() {
	// TODO Auto-generated destructor stub
}

IMessagePacker* DefaultMessagePackerFactory::createMessagePacker(std::string /*[in]*/MessageID)
{
	if (MessageID == "AS2805")
		return new _MessagePacker::AS2805MessagePacker();

	if (MessageID == "ISO8583")
		return new _MessagePacker::ISO8583MessagePacker();

	return NULL;
}

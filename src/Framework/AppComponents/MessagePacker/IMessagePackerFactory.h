/*
 * IMessagePackerFactory.h
 *
 *  Created on: 23/06/2014
 *      Author: LionelB1
 */

#ifndef IMESSAGEPACKERFACTORY_H_
#define IMESSAGEPACKERFACTORY_H_

#include "IMessagePacker.h"

class IMessagePackerFactory
{
	public:

		virtual IMessagePacker *createMessagePacker(const std::string MessageID) = 0 ;
		 virtual ~IMessagePackerFactory(){};
};


#endif /* IMESSAGEPACKERFACTORY_H_ */

/*
 * MessagePackerFactory.h
 *
 *  Created on: 23/06/2014
 *      Author: LionelB1
 */

#ifndef MESSAGEPACKERFACTORY_H_
#define MESSAGEPACKERFACTORY_H_

#include "IMessagePackerFactory.h"

class DefaultMessagePackerFactory : public IMessagePackerFactory {
public:
	DefaultMessagePackerFactory();
	virtual ~DefaultMessagePackerFactory();

	virtual IMessagePacker *createMessagePacker(const std::string MessageID) ;
};

#endif /* MESSAGEPACKERFACTORY_H_ */

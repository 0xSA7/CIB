/*
 * CardFactory.h
 *
 *  Created on: May 17, 2014
 *      Author: KasiN1
 */

#ifndef CARDFACTORY_H_
#define CARDFACTORY_H_

#include "Card.h"
namespace card
{

class CardFactory
{
public:
    static ICard * GetCard(int id);
};

} /* namespace Card */

#endif /* CARDFACTORY_H_ */

/*
 * IJournalFactory.h
 *
 *  Created on: 17-Jul-2014
 *      Author: vinnoth_k1
 */

#ifndef IJOURNALFACTORY_H_
#define IJOURNALFACTORY_H_

#include <string.h>
#include "IJournal.h"

namespace journal
{
    class IJournalFactory
    {
        public:

            virtual IJournal *createJournal(const std::string ID) = 0;
    };
}

#endif /* IJOURNALFACTORY_H_ */

/*
 * VFITestTotals.h
 *
 *  Created on: 04-Aug-2014
 *      Author: vinnoth_k1
 */

#ifndef VFITESTTOTALS_H_
#define VFITESTTOTALS_H_

#include "VFIJournal.h"

namespace journal
{

class VFITestTotals
{
    public:
        VFITestTotals();
        ~VFITestTotals();

        void TestIssuerTotals();
        void TestHostTotals();
        void TestBatchTotals();
        void TestServerTotals();
        void TestUserTotals();

    private:
        VFIJournal *m_journal;
};

}

#endif /* VFITESTTOTALS_H_ */

/*
 * AppComponents.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef APPCOMPONENTS_H_
#define APPCOMPONENTS_H_

#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include "Framework\AppComponents\Journal\IJournal.h"
#include "Framework\AppComponents\Config\NetworkProfile.h"

/*
 *
 */
class AppComponents
{
public:
    virtual ~AppComponents();
    static AppComponents* getInstance();
    static void destroyInstance();

    config::IConfigProvider* getConfig();
    void resetConfig();
    void registerConfigProvider(config::IConfigProvider *customConfigProvider);

    IAcquirer* getAcquirer();
    void resetAcquirer();
	void registerAcquirer(IAcquirer* acquirer);


    IAcquirer* getCIBAcquirer();
    void resetCIBAcquirer();
	void registerCIBAcquirer(IAcquirer* acquirer);

	journal::IJournal* getJournal();
	void resetJournal();
	void registerJournal(journal::IJournal* journal);

	journal::IJournal* getUPGJournal();
	void resetUPGJournal();
	void registerUPGJournal(journal::IJournal* journal);

	NetworkProfile *getNetworkProfile() { return &mNetworkProfile; }

    journal::IJournal* getIPNJournal();
	void resetIPNJournal();
	void registerIPNJournal(journal::IJournal* journal);

private:
    AppComponents();
    void cleanup();

    static AppComponents* m_pInstance;

private:
    config::IConfigProvider* mConfigProvider;
    IAcquirer* mAcquirer;
    IAcquirer* mCIBAcquirer;
    journal::IJournal* mJournal;
    journal::IJournal* mUPGJournal;
    journal::IJournal* mIPNJournal;
	NetworkProfile mNetworkProfile;
};

#endif /* APPCOMPONENTS_H_ */

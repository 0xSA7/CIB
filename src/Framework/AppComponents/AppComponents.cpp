/*
 * AppComponents.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "AppComponents.h"
#include <stdlib.h>
#include <log/liblog.h>

AppComponents *AppComponents::m_pInstance = NULL;

AppComponents::AppComponents()
{
    mConfigProvider = NULL;
    mAcquirer = NULL;
    mJournal = NULL;
    mCIBAcquirer= NULL;
};

AppComponents::~AppComponents()
{
	cleanup();
}

void AppComponents::cleanup()
{
	if (mAcquirer)
		delete mAcquirer;
	mAcquirer = NULL;


	if (mConfigProvider)
		delete mConfigProvider;
	mConfigProvider = NULL;

	if (mJournal)
		delete mJournal;
	mJournal = NULL;
}

AppComponents* AppComponents::getInstance()
{
    if (m_pInstance == NULL)
    {
        m_pInstance = new AppComponents();
    }
    return m_pInstance;
}


config::IConfigProvider* AppComponents::getConfig()
{
    return mConfigProvider;
}

void AppComponents::registerConfigProvider(config::IConfigProvider *customConfigProvider)
{
	DBGF_TRACE("Registered a config provider %x", customConfigProvider);
	if (mConfigProvider)
		delete mConfigProvider;
    mConfigProvider = customConfigProvider;
}


IAcquirer* AppComponents::getAcquirer()
{
	return mAcquirer;
}

void AppComponents::registerAcquirer(IAcquirer* acquirer)
{
	DBGF_TRACE("Registered an acquirer %x", acquirer);
	if (mAcquirer)
		delete mAcquirer;
	mAcquirer = acquirer;
}


IAcquirer* AppComponents::getCIBAcquirer()
{
	return mCIBAcquirer;
}

void AppComponents::registerCIBAcquirer(IAcquirer* acquirer)
{
	DBGF_TRACE("Registered an acquirer %x", acquirer);
	if (mCIBAcquirer)
		delete mCIBAcquirer;
	mCIBAcquirer = acquirer;
}
journal::IJournal* AppComponents::getJournal()
{
	return mJournal;
}

void AppComponents::registerJournal(journal::IJournal* journal)
{
	DBGF_TRACE("Registered an journal %x", journal);
	if (mJournal)
		delete mJournal;
	mJournal = journal;
}

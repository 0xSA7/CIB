/*
 * PresentCard.h
 *
 *  Created on: July 9, 2014
 *  Author: John Gummadi
 */

#ifndef PRESENTCARDMONITOR_H_
#define PRESENTCARDMONITOR_H_
namespace card
{
class PresentCardMonitor {
public:
	PresentCardMonitor();
	virtual ~PresentCardMonitor();
	int Start(int monitorTechnologies, int timeout);
	static int GetSelectedTechnology(int & tech);
    int Stop();
    int RemoveCard();

private:
	int TranslateTecSelNames(int techs);
	static int TranslateCTSToCardEntryMode(int tech);

public:
	static void CtsCallbackImpl(void *data);
	static void CtsCardRemovalCallbackImpl(void *data);

};
} /* namespace Card */
#endif /* PRESENTCARDMONITOR_H_ */

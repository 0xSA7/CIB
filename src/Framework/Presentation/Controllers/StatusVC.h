/*
 * StatusVC.h
 *
 *  Created on: Jun 20, 2014
 *      Author: gssdev
 */

#ifndef STATUSVC_H_
#define STATUSVC_H_

#include <string>
#include "BViewController.h"
#include "Framework\Presentation\Views\StatusView.h"
#include "Framework\Presentation\Views\Common4Views.h"
#include <memory>
namespace generic
{

class StatusVC: public BViewController
{
public:
    StatusVC();
    virtual ~StatusVC();

    void executeAsMessage();

    virtual int handleUIEvent(int retcode);
    virtual int handleTimerEvent(long timerId);

    // View settings
    void setStyle(StatusViewStyle style);
    void setFacing(FacingType facing);

    void setTitle(std::string title);
    void setHeader(std::string header);
    void setMessage(std::string message);

    void setIconType(IconType iconType);
    void setProgress(int progress);

    void setSwipeVisibility(bool showSwipe);
    void setTapVisibility(bool showTap);
    void setInsertVisibility(bool showInsert);

    static void displayWaitingStatus(const std::string &title, const std::string &header, const std::string &message);
    static void displayAlertStatus(const std::string &header, const std::string &message, IconType icon,StatusViewStyle aStyle=ALERT_STYLE);
    static void displaySplashScreen(const std::string &header,int progress);

    static void displayWaitingCardRemoval(const std::string &title,
                                            const std::string &header,
                                            const std::string &message);


protected:
    virtual void init();
    StatusView *view;

};

}

#endif /* STATUSVC_H_ */

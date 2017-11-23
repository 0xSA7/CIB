/*
 * signView.h
 *
 */

#ifndef signVIEW_H_
#define signVIEW_H_

#include <string>
#include "BaseView.h"

namespace vfiapp {

class signView: public BaseView {
public:
	enum signViewRetCodes {
		// These codes come form main.html
		RetCodeCancel = -27,
		RetCodeStart = -13
	};

public:
	signView(
		const std::string &id, 
		const std::string& title, 
		const std::string& header, 
		const std::string& bodyText, 
		const std::string& infoText, 
		const std::string& buttonCaption, 
		int timeout = -1
		);
	virtual ~signView();

	void SetTitle(const std::string& title);
	void SetHeader(const std::string& header);
	void SetBodyText(const std::string& bodyText);
	void SetInfoText(const std::string& infoText);
	void SetStartButtonCaption(const std::string& buttonCaption);
	void SaveSign();
	void setSign();
	
protected:
	/**
	 * The Init() function will be called from BaseView's show(), before showing the page.
	 */
	virtual void Init();
	
private:
	std::string id_;
	std::string title_;
	std::string header_;
	std::string bodyText_;
	std::string infoText_;
	std::string buttonCaption_;
	std::string signature;
	int timeout_;
};

} // namespace vfiapp

#endif /* signVIEW_H_ */

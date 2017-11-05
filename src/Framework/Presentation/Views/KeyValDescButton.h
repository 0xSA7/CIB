

#ifndef KEYVALDESCBUTTON_H_
#define KEYVALDESCBUTTON_H_

#include <string>

#include "Button.h"

namespace vdefc
{
	using namespace generic;

/**
* This class defines KeyValDescButton functionality, which will be used by the VCs to
* display relevant HTML page.
*/
class KeyValDescButton : public Button
{
public:


	/**
	 * class constructor
	 */
	KeyValDescButton();

	/**
	 * class destructor
	 */
	virtual ~KeyValDescButton();

	KeyValDescButton(const std::string &searchText,
		std::string leftLine1,
		std::string leftLine2,
		std::string rightLine1,
		std::string rightLine2,
		int retcode);

	std::string searchText;
	std::string leftLine1;
	std::string leftLine2;
	std::string rightLine1;
	std::string rightLine2;

	unsigned short num_key;
	bool itemEnabled;

protected:
	virtual utility::StringsMap toMap();
	};

	}

	#endif /* KEYVALDESCBUTTON_H_ */

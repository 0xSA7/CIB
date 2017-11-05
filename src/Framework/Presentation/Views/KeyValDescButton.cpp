
#include "KeyValDescButton.h"
#include "Framework\Core\Utilities\JsonPacker.h"
#include "Framework\Core\Utilities\string_utils.h"

namespace vdefc
{
#define SEARCH_VAR_NAME "search_text"
#define LEFT1_VAR_NAME "left_text_1"
#define LEFT2_VAR_NAME "left_text_2"
#define RIGHT1_VAR_NAME "right_text_1"
#define RIGHT2_VAR_NAME "right_text_2"
#define RETCODE_VAR_NAME "retcode"

KeyValDescButton::KeyValDescButton()
{
    itemEnabled = true;
    num_key = 0;
}

KeyValDescButton::KeyValDescButton(const std::string &searchText, 
	std::string leftLine1,
	std::string leftLine2,
	std::string rightLine1,
	std::string rightLine2,
	int retcode)
: Button("", retcode)
{
    this->searchText = searchText;
    this->leftLine1 = leftLine1;
	this->leftLine2 = leftLine2;
	this->rightLine1 = rightLine1;
	this->rightLine2 = rightLine2;

    itemEnabled = true;
    num_key = 0;
}

utility::StringsMap KeyValDescButton::toMap()
{
    utility::StringsMap map;
    map[SEARCH_VAR_NAME] = searchText;
    map[LEFT1_VAR_NAME] = leftLine1;
	map[LEFT2_VAR_NAME] = leftLine2;
    map[RIGHT1_VAR_NAME] = rightLine1;
	map[RIGHT2_VAR_NAME] = rightLine2;

    return map;
}

KeyValDescButton::~KeyValDescButton()
{
    // TODO Auto-generated destructor stub
}

}

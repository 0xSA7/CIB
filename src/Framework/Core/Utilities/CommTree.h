/*
 * CommTree.h
 *
 *  Created on: May 26, 2019
 *      Author: ahmed
 */

#ifndef SRC_FRAMEWORK_CORE_UTILITIES_COMMTREE_H_
#define SRC_FRAMEWORK_CORE_UTILITIES_COMMTREE_H_
#include <vector>
#include <string>

namespace Utilities {

/*
 *
 */

struct Node {
	std::string value;
	std::vector<Node*> childs;
};
class CommTree {
public:
	CommTree();
	~CommTree();

	void destroy_tree();
	void insert(std::string path);
	Node* search(std::string path);
	std::vector<std::string> getSubItems(std::string path);

private:
	Node * root;
	void destroy_tree(Node *node);
	Node* insert(std::string path, Node* node);
	Node* search(std::string path, Node* node);
	std::vector<std::string> split(std::string path);
};

} /* namespace Utilities */

#endif /* SRC_FRAMEWORK_CORE_UTILITIES_COMMTREE_H_ */

/*
 * CommTree.cpp
 *
 *  Created on: May 26, 2019
 *      Author: ahmed
 */

#include "CommTree.h"

namespace Utilities {

CommTree::CommTree() {
	// TODO Auto-generated constructor stub
	root = NULL;
}

CommTree::~CommTree() {
	// TODO Auto-generated destructor stub
	destroy_tree();
}

std::vector<std::string> CommTree::split(std::string s) {
	s += "/";
	std::vector<std::string> path;
	std::string delimiter = "/";

	size_t pos = 0;
	std::string token;
	while ((pos = s.find(delimiter)) != std::string::npos) {
		token = s.substr(0, pos);
		//std::cout << token << std::endl;
		path.push_back(token);
		s.erase(0, pos + delimiter.length());
	}
	return path;
}

void CommTree::destroy_tree() {
	destroy_tree(root);
}

void CommTree::destroy_tree(Node* node) {
	if (node != NULL) {
		for (int i = 0; i < node->childs.size(); i++)
		{
			destroy_tree(node->childs[i]);
		}
		delete node;
	}
}

Node* CommTree::search(std::string path) {
	if(root == NULL)
		return NULL;

	return search(path, root);
}


Node* CommTree::search(std::string path,Node* node) {
	if (node != NULL)
	{
		if (path == node->value)
			return node;
		for (int i = 0; i < node->childs.size(); i++)
		{
			if (path == node->childs[i]->value)
				return node->childs[i];
			//return search(path, node->childs[i]);
		}
	}
	return NULL;
}

void CommTree::insert(std::string value) {
	std::vector<std::string>path = split(value);
	Node* temp = NULL;
	if (root != NULL) {
		temp = insert(path[0], root);
	}
	else
	{
		root = new Node;
		root->value = path[0];
		temp = root;
	}
	for (int i = 1; i < path.size(); i++)
	{
		temp = insert(path[i], temp);
	}
}

Node* CommTree::insert(std::string value, Node *leaf) {
	if (leaf->value == value)
		return leaf;

	Node* temp = NULL;
	temp = search(value, leaf);
	if (temp == NULL) {
		temp = new Node;
		temp->value = value;
		leaf->childs.push_back(temp);
	}
	return temp;
}

std::vector<std::string>CommTree::getSubItems(std::string path) {
	std::vector<std::string>values = split(path);
	std::vector<std::string> menu;
	Node* temp = NULL;
	temp = search(values[0]);
	for (int i = 1; i < values.size(); i++)
	{
		temp = search(values[i], temp);
	}
	if (temp != NULL)
	{
		//cout << temp->value << "=> ";
		for (int i = 0; i < temp->childs.size(); i++)
		{
			menu.push_back(temp->childs[i]->value);
			//cout << temp->childs[i]->value << " ";
		}
		//cout << endl;
	}
	//else
		//cout << "Not Found" << endl;
	return menu;
}
} /* namespace Utilities */

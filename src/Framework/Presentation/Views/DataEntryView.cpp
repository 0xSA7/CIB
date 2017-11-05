/*
 * DataEntryView.cpp
 *
 *  Created on: Apr 8, 2014
 *      Author: Alex Paniutin
 */

#include "DataEntryView.h"

DataEntryView::DataEntryView() {
    values["simple_input_type"] = "text";
    values["simple_input_name"] = "ltext";
    values["simple_input_maxlength"] = "100";
    values["simple_input_retcode"] = "0";
}

DataEntryView::DataEntryView(std::string id, std::string title,
        std::string message, std::string htmlSourceFileName) :
    BaseView(id, htmlSourceFileName) {
    values["simple_input_type"] = "text";
    values["simple_input_name"] = "ltext";
    values["simple_input_maxlength"] = "100";
    values["simple_input_retcode"] = "0";

    setTitle(title);
    setMessage(message);
}

DataEntryView::~DataEntryView() {

}

std::string DataEntryView::getData() {
	return recievedValues["ltext"];
}

void DataEntryView::setData(std::string data) {
	values["ltext"] = data;
}

void DataEntryView::setTitle(const std::string &title) {
    setHtmlVariables("title_body", title);
}

void DataEntryView::setMessage(const std::string &message) {
    setHtmlVariables("message_body", message);
}

void DataEntryView::setDataType(std::string dataType) {
	values["simple_input_type"] = dataType;
}

void DataEntryView::setMaxLength(std::string maxLength) {
	values["simple_input_maxlength"] = maxLength;
}

void DataEntryView::setPrecision(std::string precision) {
	values["simple_precision"] = precision;
}

void DataEntryView::setReturnAction(std::string value) {
    values["simple_input_retcode"] = value;
}


void DataEntryView::setAllowedChars(std::string charList) {
    values["simple_input_allowed_chars"] = charList;
}


void DataEntryView::clearData() {
    values["ltext"] = "";
}

void DataEntryView::refresh() {
    clearData();
    showPage();
}



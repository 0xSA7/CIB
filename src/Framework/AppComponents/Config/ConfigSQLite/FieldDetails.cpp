/*
 * FieldDetails.cpp
 *
 *  Created on: May 20, 2014
 *      Author: Vinaya
 */

#include <string>
#include <vector>
#include "ConfigManager.h"

namespace config {

std::string FieldDetails::getFieldName(void) const{
    return m_fieldName;
}

std::string FieldDetails::getPromptName(void) const{
    return m_promptName;
}
bool FieldDetails::isEditOption(void) const{
    return m_editOption;
}
bool FieldDetails::isViewOption(void) const{
    return m_viewOption;
}
void FieldDetails::setEditOption(bool editOption) {
    m_editOption = editOption;
}
void FieldDetails::setFieldName(std::string fieldName) {
    m_fieldName = fieldName;
}
void FieldDetails::setPromptName(std::string promptName) {
    m_promptName = promptName;
}
void FieldDetails::setViewOption(bool viewOption) {
    m_viewOption = viewOption;
}
std::string FieldDetails::getValue() const {
    return m_value;
}

bool FieldDetails::isTitle() const {
    return m_title;
}

void FieldDetails::setTitle(bool m_title) {
    this->m_title = m_title;
}

DataType FieldDetails::getType() const {
    return m_type;
}

void FieldDetails::setType(DataType m_type) {
    this->m_type = m_type;
}

void FieldDetails::setValue(std::string m_value) {
    this->m_value = m_value;
}

} /* namespace config */

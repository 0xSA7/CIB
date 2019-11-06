/*
 * CardUtility.h
 *
 *  Created on: Jul 16, 2014
 *      Author: Alex Paniutin
 */

#ifndef CARDVALIDATOR_H_
#define CARDVALIDATOR_H_

#include "ICardValidator.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"

namespace card
{

class CardValidator : public ICardValidator
{
public:
    CardValidator();
    virtual ~CardValidator();

    virtual CardValidationResult Validate(card::ICard *card);

    static bool ComparePattern(const std::string & reference, const std::string & dbValue);


    static bool ComparePanLow(const std::string & reference, const std::string & dbValue);
    static bool ComparePanHigh(const std::string & reference, const std::string & dbValue);
    static bool CompareAidPartial(const std::string & reference, const std::string & dbValue);

    int GetCentury(int year);
protected:

    CardValidationResult CheckPan(transaction::GenericDataContainer *cardContainer, config::IConfigProvider *config);
//    CardValidationResult ComparePanLow(const std::string & reference, const std::string & dbValue);
//    CardValidationResult ComparePanHigh(const std::string & reference, const std::string & dbValue);
    CardValidationResult ValidateExpiryDate(const std::string & cardExpiryDate);

    CardValidationResult ValidateCard(transaction::GenericDataContainer * cardDataContainer, unsigned int & validationOption);
    bool ValidateLuhn(const std::string & acctNumber);
//    int ValidateExpiryDate(const std::string & cardExpiryDate);
    CardValidationResult ValidateCardNumber(const std::string & pan, transaction::GenericDataContainer * cardDataContainer);
    int ValidateEmvData(transaction::GenericDataContainer * cardDataContainer);
    void UpdateMaskPANDigit(transaction::GenericDataContainer &cardDataContainer);
    void SetCardType(transaction::GenericDataContainer *cardDataContainer);
private:
    config::ConfigManager * m_ConfigManager;//--HSHM--050917-- added to use configuration from DB
};

} /* namespace Card */
#endif /* CARDVALIDATOR_H_ */

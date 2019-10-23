/*
 * ICardValidator.h
 *
 *  Created on: Feb 26, 2015
 *      Author: Alex Paniutin
 */

#ifndef ICARDVALIDATOR_H_
#define ICARDVALIDATOR_H_

#include "Card.h"
/*
 *
 */

namespace card
{

enum CardValidationResult
{
    CARD_VALIDATION_OK = 0,
    CARD_VALIDATION_INSUFFICIENT_INPUTS,
    CARD_VALIDATION_PAN_OUT_OF_RANGE,
    CARD_VALIDATION_EXPDATE_INVALID,
    CARD_VALIDATION_EXPDATE_EXPIRED,
	CARD_VALIDATION_LUHN_FAILED,//--HSHM--060917-- card validation result should reflect the validation options
	CARD_VALIDATION_SERVICE_CODE_FAILED,
	CARD_VALIDATION_CARD_NOT_SUPPORTED,
	CARD_VALIDATION_CARD_BAD_TRACK1,
	CARD_VALIDATION_CARD_BAD_TRACK2,
	CARD_VALIDATION_PROCESS_AS_CHIP,
	CARD_VALIDATION_BAD_PAN_LENGTH,
	CARD_VALIDATION_TRANSACTION_NOT_SUPPORTED
};

class ICardValidator
{
public:
    virtual CardValidationResult Validate(card::ICard *card) = 0;
};

} // namespace card

#endif /* ICARDVALIDATOR_H_ */

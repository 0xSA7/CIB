/*
 * ResponseCode.h
 *
 *  Created on: 01-Oct-2014
 *      Author: vinnoth_k1
 */

#ifndef RESPONSECODE_H_
#define RESPONSECODE_H_

class ResponseCode
{
public:
    ResponseCode()
    {
        responseCode = IsoRespCode = ResponseDisplayText = ResponseReceiptText = "";
    }

    void SetResponseCode(std::string responseCode, std::string isoResponseCode, std::string responseDisplayText, std::string responseReceiptText)
    {
        this->responseCode = responseCode;
        this->IsoRespCode = isoResponseCode;
        this->ResponseDisplayText = responseDisplayText;
        this->ResponseReceiptText = responseReceiptText;
    }

    std::string GetResponseCode()
    {
        return responseCode;
    }

    std::string GetISOResponseCode()
    {
        return IsoRespCode;
    }

    std::string GetResponseDisplayText()
    {
        return ResponseDisplayText;
    }

    std::string GetResponseReceiptText()
    {
        return ResponseReceiptText;
    }

private:
    std::string responseCode;
    std::string IsoRespCode;
    std::string ResponseDisplayText;
    std::string ResponseReceiptText;
};

#endif /* RESPONSECODE_H_ */

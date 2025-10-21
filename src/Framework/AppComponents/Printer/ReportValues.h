//////////////////////////////////////////////////////////////////////////




class ReportHTMLVars
{
public:

	enum ID
	{
		rvLogoHeight,
		rvLogoOverflow,
		rvMerchantNameHeight,
		rvMerchantNameOverflow,
		rvAddrLine1Height, 
		rvAddrLine1Overflow,
		rvAddrLine2Height, 
		rvAddrLine2Overflow,
		rvAddrLine3Height, 
		rvAddrLine3Overflow

	};

	typedef std::map<ID, std::string> MapID2Val;


	const char *GetVarName(ID idVar)
	{
		MapID2Val::const_iterator i = _mapValID2Name.find(idVar);
		if(i == _mapValID2Name.end())
			return NULL;

		return (i->second.c_str());
	}


	static ReportHTMLVars *GetInstance()
	{
		static ReportHTMLVars *p = NULL;
		if(!p)
		{
			p = new ReportHTMLVars;
		}

		return p;
	}

private:
	ReportHTMLVars() { FillMap();}
	
	MapID2Val _mapValID2Name;

	void FillMap()
	{
		_mapValID2Name.insert(MapID2Val::value_type(rvLogoHeight, "height_logo"));
		_mapValID2Name.insert(MapID2Val::value_type(rvLogoOverflow, "overflow_logo"));




	}

};



#define		HEIGHT_AUTO		"auto"
#define		HEIGHT_ZERO		"0px"
//#define		OVFL_VISIBLE	"visible"
//#define		OVFL_HIDDEN		"hidden"
#define		OVFL_VISIBLE	""
#define		OVFL_HIDDEN		"height: 0px; overflow: hidden"
//////////////////////////////////////////////////////////////////////////
#define		INV_STYLE_CLASS		"h3_white" 
#define		DEF_RESULT_CLASS	"h7_black" 

#define RFC_LOGO_HEIGHT						"logo_height"
#define RFC_LOGO_OVERFLOW					"logo_overflow"
#define RFC_MRCH_NAME_HEIGHT				"mrch_name_height"
#define RFC_MRCH_NAME_OVERFLOW				"mrch_name_overflow"
#define RFC_MRCH_NAME						"mrch_name"

#define RFC_MRCH_NAME_ONLY						"mrch_name_only" //adding this variable to use it in QR as needed Merch name only without Address //EMAD--171220--

#define RFC_MRCH_CUST_COPY					"mrch_cust_copy"
#define RFC_MRCH_CUST_COPY_HEIGHT			"mrch_cust_copy_height"
#define RFC_MRCH_CUST_COPY_OVERFLOW			"mrch_cust_copy_overflow"

#define RFC_DUP_COPY_HEIGHT					"dup_copy_height"
#define RFC_DUP_COPY_OVERFLOW				"dup_copy_overflow"

#define RFC_DELETED_OVERFLOW				"deleted_overflow"
#define RFC_NOT_PROCESSED_OVERFLOW			"np_overflow"

#define RFC_DEMO_COPY_HEIGHT				"demo_height"
#define RFC_DEMO_COPY_OVERFLOW				"demo_overflow"

//#define RFC_MERCH_DETAILS_HEIGHT			"merch_details_height"
//#define RFC_MERCH_DETAILS_OVERFLOW			"merch_details_overflow"
#define RFC_MERCH_ID_VAL					"merch_id_val"
#define RFC_TERM_ID_VAL						"term_id_val"
#define RFC_USER_ID_VAL						"user_id_val"
#define RFC_USER_ID_OVERFLOW				"userid_overflow"

#define RFC_BATCH_NUM_VAL_OVERFLOW			"batch_num_val_overflow"
#define RFC_BATCH_NUM_VAL					"batch_num_val"
#define RFC_STAN_INV_OVERFLOW				"staninv_overflow"
#define RFC_STAN_INV_VAL					"stan_inv_val"
#define RFC_STAN_INV_SW_VER_OVERFLOW		"staninv_swver_overflow"
#define RFC_STAN_INV_NAMEVAL				"stan_inv_name_and_val"
#define RFC_SW_VER_NAMEVAL					"sw_ver_name_and_val"

#define RFC_SRV_ID_OVERFLOW					"serverid_overflow"
#define RFC_SRV_ID_VAL						"server_id_val"


#define RFC_DATETIME_VAL_OVERFLOW			"datetime_overflow"
#define RFC_DATETIME_VAL					"datetime"
#define RFC_DATE_VAL						"date_val"
#define RFC_TIME_VAL						"time_val"


#define RFC_SOFTWARE_VERSION				"soft_ver"
#define RFC_CURRENCY_SYMBOL					"curr_sym"


#define RFC_BATCH_GP_NUMBER					"batch_GP_ACCEPTED"

#define RFC_CARDNUM_VAL						"card_num"//--HSHM--
#define RFC_CARDNAME_VAL					"card_name"//--HSHM--
#define RFC_CARDEXP_VAL 					"card_exp"
#define RFC_ENTRY_MODE_VAL                  "entry_mode_val"
#define RFC_AUTHCODE_VAL 					"auth_code_val"
#define RFC_AUTHCODE_LBL 					"auth_code_lbl"
#define RFC_CARDHOLDER_VAL 					"cardholder_val"
#define RFC_CAMP_VAL 					"camp_val"
#define RFC_INST_VAL 					"inst_val"
#define RFC_CANCEL_VAL 					"cancel_val"
#define RFC_CUSTOMER_DISCLAIMER1			"cust_disclaimer1"
#define RFC_CUSTOMER_DISCLAIMER2			"cust_disclaimer2"

//#define RFC_TRANS_TYPE_HEIGHT				"trans_type_height"
//#define RFC_TRANS_TYPE_OVERFLOW			"trans_type_overflow"
#define RFC_TRANS_TYPE						"trans_type"
#define RFC_BATCH_OPEN_TIME					"batch_open_time"
#define RFC_BATCH_LAST_TIME					"batch_last_time"

#define RFC_OFFLINE_HEIGHT					"offline_height"
#define RFC_OFFLINE_OVERFLOW				"offline_overflow"

#define RFC_ALL_TRANS_DETAILS_HEIGHT			"all_trans_details_height"
#define RFC_ALL_TRANS_DETAILS_OVERFLOW			"all_trans_details_overflow"
#define RFC_ALL_TRANS_DETAILS_OBJ				"all_trans_details_obj"
#define RFC_ALL_TRANS_ITEM_NAME					"all_ti_name"
#define RFC_ALL_TRANS_ITEM_VALUE				"all_ti_value"

#define RFC_TRANS_DETAILS_HEIGHT			"trans_details_height"
#define RFC_TRANS_DETAILS_OVERFLOW			"trans_details_overflow"
#define RFC_TRANS_DETAILS_OBJ				"trans_details_obj"
#define RFC_TRANS_ITEM_NAME					"ti_name"
#define RFC_TRANS_ITEM_VAL					"ti_val"


#define RFC_ISSUERTOTALS_DETAILS_HEIGHT			"issuerstotals__details_height"
#define RFC_ISSUERTOTALS_DETAILS_OVERFLOW     "issuerstotals_details_overflow"
#define RFC_ISSUERTOTALS_DETAILS_OBJ		"issuerstotals_details_obj"
#define RFC_ISSUERTOTALS_ISSUER_ITEM_NAME	"ti_issuer_name"
#define RFC_ISSUERTOTALS_TRANS_ITEM_NAME	"ti_trans_name"
#define RFC_ISSUERTOTALS_TRANS_ITEM_COUNT		"ti_count_val"
#define RFC_ISSUERTOTALS_TRANS_ITEM_AMOUNT		"ti_amount_val"


#define RFC_EMV_DATA_OVERFLOW				"emv_data_overflow"
#define RFC_EMV_DATA_OBJ					"emv_data_obj"
#define RFC_DATA_ITEM_NAME					"di_name"
#define RFC_DATA_ITEM_VAL					"di_val"


#define RFC_TRANS_DCC1_HEIGHT				"trans_dcc_height"
#define RFC_TRANS_DCC1_OVERFLOW				"trans_dcc_overflow"

#define RFC_TRANS_EXCHANGE					"trans_exchange"
#define RFC_TRANS_EXCHANGE_VAL				"trans_exchange_val"
#define RFC_TRANS_CURR_CONV					"trans_curr_conv"
#define RFC_TRANS_CURR_CONV_VAL				"trans_curr_conv_val"
#define RFC_TRANS_CURR						"trans_curr"
#define RFC_TRANS_CURR_VAL					"trans_curr_val"


#define RFC_TRANS_DCC2_HEIGHT				"trans_dcc2_height"
#define RFC_TRANS_DCC2_OVERFLOW				"trans_dcc2_overflow"
#define RFC_TRANS_DCC_FOOTER1				"trans_dcc_footer1_val"
#define RFC_TRANS_DCC_FOOTER1_COMMON		"trans_dcc_footer1_common_val"
#define RFC_TRANS_DCC_FOOTER2				"trans_dcc_footer2_val"



#define RFC_TRANS_TOTAL1_HEIGHT				"trans_total1_height"
#define RFC_TRANS_TOTAL1_OVERFLOW			"trans_total1_overflow"
#define RFC_TRANS_TOTAL1					"trans_total1"
#define RFC_TRANS_TOTAL1_VAL				"trans_total1_val"

#define RFC_TRANS_TOTAL2_HEIGHT				"trans_total2_height"
#define RFC_TRANS_TOTAL2_OVERFLOW			"trans_total2_overflow"
#define RFC_TRANS_TOTAL2					"trans_total2"
#define RFC_TRANS_TOTAL2_VAL				"trans_total2_val"

#define RFC_TRANS_TOTAL3_HEIGHT				"trans_total3_height"
#define RFC_TRANS_TOTAL3_OVERFLOW			"trans_total3_overflow"
#define RFC_TRANS_TOTAL3					"trans_total3"
#define RFC_TRANS_TOTAL3_VAL				"trans_total3_val"


#define RFC_TIPLINE_OVERFLOW				"tip_overflow"
#define RFC_TOTAL_TIPLINE_OVERFLOW			"totalwithtip_overflow"
#define RFC_SIGNLINE_OVERFLOW				"sign_line_overflow"
#define RFC_SIGNCAPLINE_OVERFLOW  			"signcap_line_overflow"
#define RFC_CARD_NUM_OVERFLOW				"card_num_overflow"			//--HSHM--
#define RFC_CARD_NAME_EXP_OVERFLOW			"card_name_exp_overflow"	//--HSHM--
#define RFC_AUTHCODE_OVERFLOW				"auth_code_overflow"		//--HSHM--
#define RFC_ENTRYMODE_OVERFLOW				"entry_mode_overflow"		//--HSHM--
#define RFC_CARDHOLDER_OVERFLOW             "cardholder_overflow" 		//--HSHM--
#define RFC_INSTALLMENT_OVERFLOW             "installment_overflow" 		//--HSHM--
#define RFC_INSTALLMENT_CANCEL_OVERFLOW		"installment_cancel_overflow"
#define RFC_CUSTOMER_DISCLAIMER_OVERFLOW1   "cust_disclaimer_overflow1" //--HSHM--
#define RFC_CUSTOMER_DISCLAIMER_OVERFLOW2   "cust_disclaimer_overflow2" //--HSHM--


#define RFC_TRANS_RES1_HEIGHT				"trans_res1_height"
#define RFC_TRANS_RES1_OVERFLOW				"trans_res1_overflow"
#define RFC_TRANS_RES1						"trans_res1"


#define RFC_TRANS_RES2_HEIGHT				"trans_res2_height"
#define RFC_TRANS_RES2_OVERFLOW				"trans_res2_overflow"
#define RFC_TRANS_RES2						"trans_res2"

#define RFC_TRANS_RES3_OVERFLOW				"trans_res3_overflow"
#define RFC_TRANS_RES3						"trans_res3"
#define RFC_TRANS_RES3_CLASS				"trans_res3_class"

#define RFC_FOOTER_OVERFLOW     			"footerline1_overflow"
#define RFC_FOOTER     						"footerline1"

#define RFC_FOOTER_LOGO_OVERFLOW			"footer_logo_overflow"

#define RFC_DCC_LOGO_OVERFLOW			"dcc_logo_overflow"
#define RFC_DCC_LOGO			"dcc_logo"



#define RFC_IS_DUPLICATE					"is_duplicate"
#define RFC_QR_MERCH_DETAILS_OVERFLOW 		"qr_merch_details_overflow"
#define RFC_QR_MERCH_ID_VAL					"qr_merch_id_val"
#define RFC_QR_TERM_ID_VAL						"qr_term_id_val"


//UPG

#define RFC_SYSTEM_REF_OVERFLOW				"system_refrence_overflow"
#define RFC_SYSTEM_REF_VAL 					"system_refrence_val"
#define RFC_PAYER_NUM_OVERFLOW              "payer_num_overflow"
#define RFC_PAYER_NUM_VAL					"payer_num_val"
#define RFC_PAIDTRHOUGH_OVERFLOW			"paid_through_overflow"
#define RFC_PAID_THROUGH_VAL				"paid_through_val"
#define RFC_REF_OVERFLOW					"refrence_overflow"
#define RFC_REF_VAL							"refnum_val"
#define RFC_PAYER_NAME_OVERFLOW             "payername_overflow"
#define RFC_PAYER_NAME_VAL					"payername_val"

#define RFC_MEEZA_TRX_ID_OVERFLOW           "meeza_trxid_overflow"
#define RFC_MEEZA_TRX_ID_VAL                "meeza_trxid_val"

#define RFC_BATCH_NAME_VAL                   "batch_name"

#define RFC_TOREFUND_OVERFLOW	    		"torefund_overflow"
#define RFC_TOREFUND						"torefund_val"

#define RFC_ORGINAL_REF_ID_OVERFLOW	   		"orginal_ref_id_overflow"
#define RFC_ORGINAL_REF_ID					"orginal_ref_id_val"

#define RFC_REFUND_REF_ID_OVERFLOW	   		"refund_ref_id_overflow"
#define RFC_REFUND_REF_ID					"refund_ref_id_val"

// MPGS

#define RFC_MPGS_ORD_ID_OVERFLOW			"mpgs_ord_id_overflow"
#define RFC_MPGS_ORD_ID_VAL 				"mpgs_ord_id_val"
#define RFC_MPGS_ORD_ID_LBL 				"mpgs_ord_id_lbl"

#define RFC_MPGS_TRX_ID_OVERFLOW			"mpgs_trx_id_overflow"
#define RFC_MPGS_TRX_ID_VAL 				"mpgs_trx_id_val"
#define RFC_MPGS_TRX_ID_LBL 				"mpgs_trx_id_lbl"

//--EMAD--290822--
#define RFC_MPGS_RCPT_NO_OVERFLOW			"mpgs_rcpt_no_overflow"
#define RFC_MPGS_RCPT_NO_VAL 				"mpgs_rcpt_no_val"
#define RFC_MPGS_RCPT_NO_LBL 				"mpgs_rcpt_no_lbl"

#define RFC_MPGS_BATCH_NO_OVERFLOW			"mpgs_batch_no_overflow"
#define RFC_MPGS_BATCH_NO_VAL 				"mpgs_batch_no_val"
#define RFC_MPGS_BATCH_NO_LBL 				"mpgs_batch_no_lbl"
///UPG end

//IPN
#define RFC_MERCH_REF_NO					"merchant_ref_num"
#define RFC_CUSTOMER_REF_NO					"customer_refrence_num"
#define RFC_MERCH_REF_NO_OVERFLOW			"merchant_ref_num_overflow"
#define RFC_CUSTOMER_REF_NO_OVERFLOW		"customer_refrence_num_overflow"

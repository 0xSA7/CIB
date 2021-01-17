//#include <typeinfo>
#include "LogoView.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\AppComponents\AppComponents.h"
#include <log/liblog.h>
#include <html/gui.h>
#include <com/libcom.h>
#include "sysinfo/sysbar.h"
#include "sysinfo/syspm.h"
#include "sysinfo/vfisyspm.h"

namespace presentation
{

namespace LogoViewNS
{
    const std::string HTML = "LogoView.html";                      // 4
}
using namespace LogoViewNS;

    const std::string LogoView::VAR_POSITIVE_BUTTON_NAME = "bttn_positive";
    const std::string LogoView::VAR_POSITIVE_BUTTON_RETCODE = "bttn_positive_retcode";
    const std::string LogoView::VAR_MENU_BUTTON_NAME = "bttn_menu";
    const std::string LogoView::VAR_MENU_BUTTON_RETCODE = "bttn_menu_retcode";
    const std::string LogoView::VAR_CONFIGURATION_BUTTON_RETCODE = "bttn_config_retcode";
    const std::string LogoView::VAR_QR_BUTTON_RETCODE = "bttn_qr_retcode";
    const std::string LogoView::VAR_CURRENT_IP_BUTTON_RETCODE = "bttn_current_ips_retcode"; //EMAD--131220--
    const std::string LogoView::VAR_QR_Menu_BUTTON_RETCODE = "bttn_qr_menu_retcode"; //EMAD--131220--
    const std::string LogoView::VAR_QR_Menu_DISPNAME_RETCODE = "qr_menu_dis_name"; //EMAD--131220--
    const std::string LogoView::VAR_SELECTAPP_BUTTON_RETCODE = "bttn_select_retcode";
    const std::string LogoView::VAR_WORKING_BUTTON_RETCODE = "bttn_working_retcode";
    const std::string LogoView::VAR_NEGATIVE_BUTTON_NAME = "bttn_negative";
    const std::string LogoView::VAR_NEGATIVE_BUTTON_RETCODE = "bttn_negative_retcode";
    const std::string LogoView::VAR_BACK_BUTTON_RETCODE = "bttn_back_retcode";
    const std::string LogoView::VAR_CLEAR_BUTTON_RETCODE = "bttn_clear_retcode";
    const std::string LogoView::VAR_CANCEL_BUTTON_RETCODE = "bttn_cancel_retcode";
    const std::string LogoView::VAR_INPUT_NAME = "input_name";
    const std::string LogoView::VAR_INPUT_TYPE = "input_type";
    const std::string LogoView::VAR_INPUT_SIZE = "input_size";
    const std::string LogoView::VAR_INPUT_PRECISION = "input_precision";
    const std::string LogoView::VAR_INPUT_PREFIX = "input_prefix";
    const std::string LogoView::VAR_DISPNAME="dispname_var";
    const std::string LogoView::VAR_INPUT_ALLOWED_CHARS = "input_allowed_chars";
    const std::string LogoView::VAR_INPUT_MAX_LENGTH = "input_maxlength";
    const std::string LogoView::VAR_INPUT_MIN_LENGTH = "input_minlength";
    const std::string LogoView::VAR_INPUT_RETCODE = "input_retcode";
    const std::string LogoView::INPUT_VALUE_NAME = "input";
    const std::string LogoView::VAR_INPUT_KV_ITEMS = "key_value_items";
    const std::string LogoView::VAR_INPUT_PLACEHOLDER = "input_placeholder";
    const std::string LogoView::VAR_INPUT_MASK = "input_mask";
    const std::string LogoView::VAR_OPERATOR_NAME = "op_name";
    const std::string LogoView::VAR_CURRENT_DATE = "current_date";
    const std::string LogoView::VAR_SIM_SIGNAL = "sim_signal";
    const std::string LogoView::VAR_DISPNAME_OVERFLOW = "dispname_overflow";

    LogoView::LogoView()
    {
        viewInit();
    }

    LogoView::LogoView(const std::string &id)
    :BaseView(id, "")
    {

    	std::map<std::string,std::string> values;
    	values[VAR_DISPNAME_OVERFLOW]="height: 0px; overflow: hidden";
        viewInit();


        static int signal_level=0;
           static int battery_level=11;
           static bool fDocked=false;
           char buf[16];
           sprintf(buf,"%d",signal_level);
           values["sys_mob_netw_signal_level"]=std::string(buf);
           values["sys_mob_netw_type"]="GPRS";
           signal_level=((signal_level+1)%6); // 0..5, update level value for next refresh

           memset(buf,0,sizeof(buf));
           sprintf(buf,"%d",battery_level);
           values["sys_battery_level"]=buf;
           values["sys_battery_percentage_2"]="100%";


    	vfisysinfo::sysStartStatusbarURL(1,"StatusBarView.html",values,statusbar_callback,this);
        vfisysinfo::sysSetRefreshTime(1,60000);// aelshal to reduce drain battery life
    }

    LogoView::~LogoView()
    {
//        while(!kvVector.empty())
//        {
//            utility::IConvertableToMap* obj = kvVector.back();
//            kvVector.pop_back();
//            delete obj;
//        }
    }

    void LogoView::setIdleData(){


		vfigui::uiLayout("layout");
    	setSIMData(AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM());
    	setSIMSignal(AppComponents::getInstance()->getNetworkProfile()->GetSIMSignal());
    	setCurrentDate(utility::util::getCurrentDate());
	}
    void LogoView::setSIMData(std::string s){
    	setHtmlVariables(VAR_OPERATOR_NAME, s);


    }
    void LogoView::setCurrentDate(std::string s){
		setHtmlVariables(VAR_CURRENT_DATE, s);
	}
    void LogoView::setSIMSignal(std::string s){
		setHtmlVariables(VAR_SIM_SIGNAL, s);
	}
    void LogoView::viewInit()
    {
    	pickHtml();
        setHtmlVariables(VAR_INPUT_TYPE, "text");
        setHtmlVariables(VAR_INPUT_NAME, INPUT_VALUE_NAME);

        setIdleData();
//        kvVector.clear();
    }

    void LogoView::pickHtml() {
    	BaseView::htmlSourceFileName = LogoViewNS::HTML;
    }

    void LogoView::show()
    {
//        stringifyKeyValItems();
        BaseView::show();
    }

    void LogoView::refresh()
    {
//        stringifyKeyValItems();
        BaseView::refresh();
    }

    void LogoView::setPlaceholder(const std::string &placeholder)
    {
        setHtmlVariables(VAR_INPUT_PLACEHOLDER, placeholder);
    }

    void LogoView::setMask(const std::string &mask)
    {
        setHtmlVariables(VAR_INPUT_MASK, mask);
    }

    void LogoView::setCancelButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CANCEL_BUTTON_RETCODE, retcode);
    }

    void LogoView::setBackButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_BACK_BUTTON_RETCODE, retcode);
    }

    void LogoView::setClearButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CLEAR_BUTTON_RETCODE, retcode);
    }

    void LogoView::setPositiveButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_NAME, caption);
    }

    void LogoView::setPositiveButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_RETCODE, retcode);
        setHtmlVariables(VAR_INPUT_RETCODE, retcode);
    }

    void LogoView::setMenuButtonRetcode(int retcode)
      {
          setHtmlVariables(VAR_MENU_BUTTON_RETCODE, retcode);
          setHtmlVariables(VAR_INPUT_RETCODE, retcode);
      }

    void LogoView::setConfigurationButtonRetcode(int retcode)
	  {
		  setHtmlVariables(VAR_CONFIGURATION_BUTTON_RETCODE, retcode);
		  //setHtmlVariables(VAR_INPUT_RETCODE, retcode);
	  }

    void LogoView::setQRButtonRetcode(int retcode)
    	  {
    		  setHtmlVariables(VAR_QR_BUTTON_RETCODE, retcode);
    		  //setHtmlVariables(VAR_INPUT_RETCODE, retcode);
    	  }

    void LogoView::setSelectAPPButtonRetcode(int retcode)
   	  {
   		  setHtmlVariables(VAR_SELECTAPP_BUTTON_RETCODE, retcode);
   		  //setHtmlVariables(VAR_INPUT_RETCODE, retcode);
   	  }
    void LogoView::setWorkingButtonRetcode(int retcode)
	  {
		  setHtmlVariables(VAR_WORKING_BUTTON_RETCODE, retcode);
		  //setHtmlVariables(VAR_INPUT_RETCODE, retcode);
	  }

    void LogoView::setMenuButtonCaption(const std::string &caption)
       {
           setHtmlVariables(VAR_MENU_BUTTON_NAME, caption);
       }
    void LogoView::setCurrentIPButtonRetcode(int retcode)  //--EMAD--131220--
         {
             setHtmlVariables(VAR_CURRENT_IP_BUTTON_RETCODE, retcode);
         }
    void LogoView::setQrMenuButtonRetcode(int retcode)  //--EMAD--131220--
       {
           setHtmlVariables(VAR_QR_Menu_BUTTON_RETCODE, retcode);
       }
    void LogoView::setQrMenuButtonName(std::string caption)//--EMAD--131220--
         {
             setHtmlVariables(VAR_QR_Menu_DISPNAME_RETCODE, caption);
         }
     void LogoView::setNegativeButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_NAME, caption);
    }

    void LogoView::setNegativeButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_RETCODE, retcode);
    }

    void LogoView::setExtraButtonCaption(const std::string &caption)
    {

    }

    void LogoView::setExtraButtonRetcode(int retcode)
    {

    }
//
    std::string LogoView::getDataStr()
    {
        return recievedValues[INPUT_VALUE_NAME];
    }

    void LogoView::clearData()
    {
        setHtmlVariables(INPUT_VALUE_NAME, "");
    }

    void LogoView::setDataStr(const std::string &str)
    {
        setHtmlVariables(INPUT_VALUE_NAME, str);
    }

    void LogoView::setInputDataType(IDLE_ALLOWED_DATA_TYPES type)
    {
        if (type == IDLE_NUMBERS)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "text"; // number can't be empty so no placeholder will be shown but '0'
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        if (type == IDLE_PURE_NUMBERS)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "number"; // number can't be empty so no placeholder will be shown but '0'
            values[VAR_INPUT_PRECISION] = "0";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == IDLE_PASSWORD_NUMBERS)
        {
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "password";
        }
        else if (type == IDLE_PIN)
        {
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";

            // TODO
            // This has to be changed to pin as pin type is not
            // working so putting password
            values[VAR_INPUT_TYPE] = "pin";
        }
        else if (type == IDLE_STRING)
        {
            values[VAR_INPUT_TYPE] = "text";
        }
        else if (type == IDLE_IP)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE] = "text";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789.";
            values[VAR_INPUT_PRECISION] = "0";
            setMaxSize(15);
        }
        else if (type == IDLE_PHONE_NO)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE] = "text";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789*#";
            values[VAR_INPUT_PRECISION] = "0";
        }
        else if (type == IDLE_AMOUNT)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, ".");
            setInputPrecision(2);
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "number";
        }
        else if (type == IDLE_ALPHA_NUM) // Allow only alpha numbers, no special characters.
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz";
            values[VAR_INPUT_TYPE] = "text";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == IDLE_MASK)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_TYPE] = "mask";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
        }
    }

    void LogoView::setInputSize(int size)
    {
        setHtmlVariables(VAR_INPUT_SIZE, size);
    }

    void LogoView::setMinSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MIN_LENGTH, inpSize);
    }

    void LogoView::setMaxSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH, inpSize);
    }

    void LogoView::setInputPrecision(int precision)
    {
        setHtmlVariables(VAR_INPUT_PRECISION, precision);
    }

    void LogoView::setAppName(std::string aAppName)
      {
    	setHtmlVariables(VAR_DISPNAME_OVERFLOW, "");
          setHtmlVariables(VAR_DISPNAME, aAppName);
      }

    void LogoView::handleSingleCharClear(BaseView *view)
    {
    	presentation::LogoView *pView = (dynamic_cast<presentation::LogoView*> (view));
        if (pView != NULL)
        {
            std::string str = pView->getDataStr();
            str = utility::stripLastChar(str);
            pView->setDataStr(str);
        }
    }

    void LogoView::setInputPrefix(const std::string &prefix)
    {
        setHtmlVariables(VAR_INPUT_PREFIX, prefix);
    }
     void LogoView::statusbar_callback(void *data, int region_id, std::map<std::string,std::string> &values)
    {
      // region ID is useful, if application uses one callback for multiple statusbars
      if(region_id==1) {
    //    static int signal_level=0;
    //    static int battery_level=11;
    //    static bool fDocked=false;
    //    char buf[16];
    //    sprintf(buf,"%d",signal_level);
    //    values["sys_mob_netw_signal_level"]=string(buf);
    //    values["sys_mob_netw_type"]="GPRS";
    //    signal_level=((signal_level+1)%6); // 0..5, update level value for next refresh
    //
    //    memset(buf,0,sizeof(buf));
    //    sprintf(buf,"%d",battery_level);
    //    values["sys_battery_level"]=buf;
//    	    static int signal_level=0;
//    	    static int battery_level=11;
//    	    static bool fDocked=false;
//    	    char buf[16];
//    	    sprintf(buf,"%d",signal_level);
//    	    values["my_sys_mob_netw_signal_level"]=string(buf);
//    	    values["my_sys_mob_netw_type"]="GPRS";
//    	    signal_level=((signal_level+1)%6); // 0..5, update level value for next refresh
//
//    		sprintf(buf,"%d",battery_level);
//    	        values["sys_battery_level"]=string(buf);
//    	        switch (battery_level)
//    	        {
//    	        	case 0:
//    	        	case 100:
//    	        		values["sys_battery_percentage"]=1;
//    	        		values["sys_battery_percentage_2"]="1%";
//    	        		break;
//    	        	case 1:
//    	        	case 101:
//    	        		values["sys_battery_percentage"]=5;
//    	        		values["sys_battery_percentage_2"]="5%";
//    	        		break;
//    	        	case 2:
//    	        	case 102:
//    	        		values["sys_battery_percentage"]=10;
//    	        		values["sys_battery_percentage_2"]="10%";
//    	        		break;
//    	        	case 3:
//    	        	case 103:
//    	        		values["sys_battery_percentage"]=20;
//    	        		values["sys_battery_percentage_2"]="20%";
//    	        		break;
//    	        	case 4:
//    	        	case 104:
//    	        		values["sys_battery_percentage"]=30;
//    	        		values["sys_battery_percentage_2"]="30%";
//    	        		break;
//    	        	case 5:
//    	        	case 105:
//    	        		values["sys_battery_percentage"]=40;
//    	        		values["sys_battery_percentage_2"]="40%";
//    	        		break;
//    	        	case 6:
//    	        	case 106:
//    	        		values["sys_battery_percentage"]=50;
//    	        		values["sys_battery_percentage_2"]="50%";
//    	        		break;
//    	        	case 7:
//    	        	case 107:
//    	        		values["sys_battery_percentage"]=60;
//    	        		values["sys_battery_percentage_2"]="60%";
//    	        		break;
//    	        	case 8:
//    	        	case 108:
//    	        		values["sys_battery_percentage"]=70;
//    	        		values["sys_battery_percentage_2"]="70%";
//    	        		break;
//    	        	case 9:
//    	        	case 109:
//    	        		values["sys_battery_percentage"]=80;
//    	        		values["sys_battery_percentage_2"]="80%";
//    	        		break;
//    	        	case 10:
//    	        	case 110:
//    	        		values["sys_battery_percentage"]=90;
//    	        		values["sys_battery_percentage_2"]="90%";
//    	        		break;
//    	        	default: // 11 / 111 or 100%
//    	        		values["sys_battery_percentage"]=100;
//    	        		values["sys_battery_percentage_2"]="100%";
//    	        		break;
//    	        }
//    	        if(battery_level==0 && !fDocked)
//			   {
//				fDocked = true;
//				battery_level=100;
//			   }
//			   if(battery_level>=111 && fDocked)
//			   {
//				fDocked = false;
//				battery_level=11;
//			   }
//			   if(fDocked)
//				battery_level=((battery_level+1)%112); // 0..111, update level value for next refresh
//			   else
//				battery_level=((battery_level-1)%12); // 11..0, update level value for next refresh

    	  ((LogoView*) data)->setIdleData();

    	    int tech = -1;
			std::string netTech ="";
			int retVal = -1;
			com_ErrorCodes com_errno = COM_ERR_NONE;
			retVal = com_GetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,&tech,&com_errno);
			DBGF_TRACE("GET SIM TECH %d, error %d",retVal,com_errno);
			switch(tech){
			case COM_RADIO_ACCESS_TECHNOLOGY_2G:
				netTech ="E";
				break;
			case COM_RADIO_ACCESS_TECHNOLOGY_3G :
				netTech ="3G";
				break;
			case COM_RADIO_ACCESS_TECHNOLOGY_4G:
				netTech ="LTE";
				break;
			case COM_RADIO_ACCESS_TECHNOLOGY_AUTO :
				netTech ="A";
				break;
			default:
				netTech ="U";
				break;
			}
			DBGF_TRACE("Net Tech %s",netTech.c_str());



    	  std::string lSignal=AppComponents::getInstance()->getNetworkProfile()->GetSIMSignal();
    	  lSignal=lSignal.substr(0,lSignal.find(" "));
    	  int signal_level=((atoi(lSignal.c_str()))/20.0)+0.5; // 0..5, update level value for next refresh
    	  char sigstr[5];
    	  memset(sigstr,0,sizeof(sigstr));
    	  sprintf(sigstr,"%d",signal_level);
		  values["sys_mob_netw_signal_level"]=sigstr;
		  values["mob_sim_slot"]=AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM()[0];
		  values["mob_sim_tech"] =netTech;
		  values["mob_netw_oper"]=AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM().substr(2);
    	  DBGF_TRACE("Status Bar Refresh");
      }
    }
}

#include <stdio.h>
#include <iostream>
#include <string>
#include <vector>
#include <log/liblog.h>
#include <com/libcom.h>
#include <html/gui.h>
#include <html/jsobject.h>

#include "wlan.h"

using namespace std;

namespace wlan {
	Profile::Profile() {
		m_sectype = NONE;
	}

	bool Profile::setSsid(string ssid) {
		m_ssid = ssid;
		return true;
	}

	string Profile::getSsid() {
		return m_ssid;
	}

	SecurityType Profile::getSecurity() {
		return m_sectype;
	}

	bool Profile::setSecurity(SecurityType sectype) {
		m_sectype = sectype;
		return true;
	}

	bool Profile::setPsk(string psk) {
		m_psk = psk;
		return true;
	}

	bool Profile::setAuthAlg(AuthAlg authalg) {
		m_authalg = authalg;
		return true;
	}

	bool Profile::setWep0(string wepkey) {
		m_wepkey[0] = wepkey;
		return true;
	}

	bool Profile::setWep1(string wepkey) {
		m_wepkey[1] = wepkey;
		return true;
	}

	bool Profile::setWep2(string wepkey) {
		m_wepkey[2] = wepkey;
		return true;
	}

	bool Profile::setWep3(string wepkey) {
		m_wepkey[3] = wepkey;
		return true;
	}

	bool Profile::save() {
		FILE *xml = fopen("NET_PROFILE.XML", "w+");

		if (xml == NULL) {
#ifdef _VRXEVO
			DBGF_TRACE("Failed to open NET_PROFILE %d", errno);
#else
			DBGF_TRACE("Failed to open NET_PROFILE");
#endif
			return false;
		}

		DBGF_TRACE("Saving WLAN NET_PROFILE...");

		DBGF_TRACE("SSID [%s] AUTH_ALG [%s] PSK [%s] m_sectype: %d", m_ssid.c_str(), ((m_authalg == SHARED) ? "SHARED" : "OPEN"),
			m_psk.c_str(), m_sectype);

		DBGF_TRACE("=== ");

		fprintf(xml, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
		fprintf(xml, "<NETWORK_PROFILE>\n");
		fprintf(xml, "<TYPE>WLAN</TYPE>\n");
		fprintf(xml, "<DEVICE_NAME>WLAN0</DEVICE_NAME>\n");
		fprintf(xml, "<STARTUP_MODE>AUTO</STARTUP_MODE>\n");
		fprintf(xml, "<TIMEOUT>60000</TIMEOUT>\n");
		fprintf(xml, "<DHCP_ENABLED>1</DHCP_ENABLED>\n");
		fprintf(xml, "<WLAN_NODE>\n");
		fprintf(xml, "\t<SSID>%s</SSID>\n", m_ssid.c_str());
		fprintf(xml, "\t<AUTH_ALG>%s</AUTH_ALG>\n",
					  (m_authalg == SHARED) ? "SHARED" : "OPEN");
		if (m_sectype == WPA_PSK) {
			fprintf(xml, "\t<PROTO>WPA</PROTO>\n");
			fprintf(xml, "\t<KEY_MGMT>PSK</KEY_MGMT>\n");
			fprintf(xml, "\t<PSK>%s</PSK>\n", m_psk.c_str());
		} else if (m_sectype == WPA2_PSK) {
			fprintf(xml, "\t<PROTO>WPA2</PROTO>\n");
			fprintf(xml, "\t<KEY_MGMT>PSK</KEY_MGMT>\n");
			fprintf(xml, "\t<PSK>%s</PSK>\n", m_psk.c_str());
		} else if (m_sectype == WEP) {
			fprintf(xml, "\t<KEY_MGMT>WEP</KEY_MGMT>\n");
			fprintf(xml, "\t<WEP_INDEX>%d</WEP_INDEX>\n", m_wepkeyidx);
			if (!m_wepkey[0].empty()) {
				fprintf(xml, "\t<WEP0>%s</WEP0>\n", m_wepkey[0].c_str());
			}
			if (!m_wepkey[1].empty()) {
				fprintf(xml, "\t<WEP1>%s</WEP1>\n", m_wepkey[1].c_str());
			}
			if (!m_wepkey[2].empty()) {
				fprintf(xml, "\t<WEP2>%s</WEP2>\n", m_wepkey[2].c_str());
			}
			if (!m_wepkey[3].empty()) {
				fprintf(xml, "\t<WEP3>%s</WEP3>\n", m_wepkey[3].c_str());
			}
		} else if (m_sectype == NONE) {
			fprintf(xml, "\t<KEY_MGMT>NONE</KEY_MGMT>\n");
		} else {
			fclose(xml);
			return false;
		}
		fprintf(xml, "</WLAN_NODE>\n");
		fprintf(xml, "</NETWORK_PROFILE>\n");

		fseek(xml, 0L, SEEK_END);
		int sz = ftell(xml);

		DBGF_TRACE("nET prOFILE size %d", sz);

		fclose(xml);
		
		return true;
	}

	void Profile::setRssi(int rssi) {
		m_rssi = rssi;
	}

	int Profile::getRssi() {
		return m_rssi;
	}
	
	std::vector<Profile *> getSiteSurvey() {
		DBGF_TRACE("WLAN_get_site_survey");
		std::vector<Profile *> list;
		enum com_ErrorCodes err;
		char data[20000];
		bool returncode;
		DBGF_TRACE("WLAN_get_site_survey calling...");

		returncode = com_GetDevicePropertyString(COM_PROP_WLAN_SITE_SURVEY, data, sizeof(data), &err);
		DBGF_TRACE("WLAN_get_site_survey returning...");
		if (returncode) {
			DBGF_TRACE("WLAN Site Survey failed [err %d: %s]", (int)err, com_GetErrorString(err));
		} else {
			DBGF_TRACE("WLAN Site Survey succeeded: %s", data);
			vfigui::JSObject jsobj;
			if (!jsobj.load(std::string(data))){
				DBGF_TRACE("Wlan site survey parsing failed");
				return list;
			}
			char surveyNumber[3];
			for (unsigned int i = 0 ; i < 32; i++) {
				snprintf(surveyNumber, sizeof(surveyNumber), "%u", i);
				surveyNumber[2] = '\0';
				std::string name("WLAN");
				std::string entry;
				name.append(surveyNumber);
				entry = name;
				entry.append("_SSID");
				if(jsobj.exists(entry)) {
					Profile *p = new Profile();
					p->setSsid(jsobj(entry).getString());

					entry = name; entry.append("_DBM");
					p->setRssi(jsobj(entry).getInt());

					entry = name; entry.append("_PERCENTAGE");
					int percentage = jsobj(entry).getInt();

					entry = name; entry.append("_KEY_MGMT");
					enum com_WLANKeyMgmt key_mgmt = (enum com_WLANKeyMgmt)jsobj(entry).getInt();
					if (key_mgmt == COM_WLAN_KEY_MGMT_PSK) {
						entry = name; entry.append("_PROTO");
						enum com_WLANProto protocol = (enum com_WLANProto)jsobj(entry).getInt();
						if (protocol == COM_WLAN_PROTO_WPA) {
							p->setSecurity(WPA_PSK);
						} else {
							p->setSecurity(WPA2_PSK);
						}
					} else if (key_mgmt == COM_WLAN_KEY_MGMT_NONE) {
						entry = name; entry.append("_PROTO");
						enum com_WLANProto protocol = (enum com_WLANProto)jsobj(entry).getInt();
						if (protocol == COM_WLAN_PROTO_WEP) {
							p->setSecurity(WEP);
						} else {
							p->setSecurity(NONE);
						}
					} else {
						DBGF_TRACE("WLAN Key management not supported, skipping network");
						delete p;
						continue;
					}

					DBGF_TRACE("WLAN ssid=%s security=%d rssi=%d", p->getSsid().c_str(), p->getSecurity(), p->getRssi());
					list.push_back(p);
				} 
			}
		}
		return list;
	}

}
/* TESTING
int
main(void) 
{
	wlan::Profile profile;
	profile.setSsid("VFI_GUEST");
	profile.setSecurity(wlan::WPA2_PSK);
	profile.setPsk("Vfiguest");
	profile.save();
	return 0;
}
*/

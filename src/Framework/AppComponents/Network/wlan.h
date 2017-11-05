#ifndef _WLAN_H_
#define _WLAN_H_

using namespace std;

namespace wlan {
	typedef enum { 
		// Open/Plain-text WiFi network
		NONE,
		// Network configured for 40 or 104 bit static WEP keys
		WEP,
		// Network configured WPA-Personal/PSK
		WPA_PSK,		// Implies we will set WPA1/TKIP to ADK
		WPA2_PSK,		// Implies we will set WPA2/CCMP-AES to ADK
		WPA_ENTERPRISE,	// TODO: Not currently supported by AFC
		WPA2_ENTERPRISE	// TODO: Not currently supported by AFC
	} SecurityType;

	// Open or Shared WEP mode.  Should be represented as a selection option
	// only when WEP security is used.
	typedef enum { 
		OPEN,
		SHARED
	} AuthAlg;

	class Profile {
		public:
			// SSID of WiFi network.  No more than 32 characters in length.
			bool setSsid(string ssid);
			string getSsid();

			bool setSecurity(SecurityType sectype);
			SecurityType getSecurity();

			bool setAuthAlg(AuthAlg authalg);
			AuthAlg getAuthAlg();
	
			// Is the network configured yet, or is this entry from a scan /
			// site-survey?
			// This class is used to represent both WiFi networks read from a 
			// site-survey as well as WiFi networks to be configured to the ADK.
			// In the former case, only the observable characteristics will be
			// present (e.g. security type and SSID).
			// In the latter case, further configurations are required.  The
			// APIs below this line should be used to configure them based on
			// the network needs.
			bool isConfigured();
		
		
			// If m_sectype == WPA_PSK || m_sectype == WPA2_PSK
			// WPA(2)-PSK Passphrase must be at least 8 bytes in length but
			// no more than 63 bytes in length.  ADK limits Verix to plain text
			// keys only (e.g. no hex-encoded text strings).  This API will only
			// allow plain text keys.
			bool setPsk(string psk);

			// if m_sectype == WEP
			// Keys must be either 40-bits (5 bytes) or 104-bit (13 bytes)
			// Specified as either plain text strings or as ASCII hex strings  
			// This means keys MUST be one of the following:
			// 		* 5 bytes (40-bit text string)
			// 		* 10 bytes (40-bit hex encoded text string)
			//		* 13 bytes (104-bit text string)
			//		* 26 bytes (104-bit hex encoeded text string)
			// All keys MUST be of the same bit-length, though conceivably a 
			// user might want to specify some as text and others as hex.
			// Up to 4 keys can be used, but only 1 is required for WEP.
			bool setWep0(string wepkey);
			bool setWep1(string wepkey);
			bool setWep2(string wepkey);
			bool setWep3(string wepkey);

			// Default transmit key index, from 0-3
			bool setWepDefaultKey(int index);

			// Save network parameters
			bool save();

			int getRssi();
			void setRssi(int rssi);

			Profile();
		private:
			string m_ssid;
			string m_psk;
			string m_wepkey[4];
			int m_wepkeyidx;
			SecurityType m_sectype;
			AuthAlg m_authalg;
			bool m_configured;
			int m_rssi;
	};
	
	void setTimeout(int timeout);
	int getTimeout();
	void setCountryCode(string country);
	string getCountryCode();
	std::vector<Profile *> getSiteSurvey();

}

#endif /* !_WLAN_H_ */

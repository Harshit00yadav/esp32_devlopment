#include "wifi_deauth.h"
#include <WiFi.h>

namespace wifi_deauth_mod {

void begin(Adafruit_SSD1306 &display){
	display.clearDisplay();
	display.setTextSize(1);
	display.setTextColor(SSD1306_WHITE);
	display.setCursor(0, 0);
	display.println("WifiDeauth");
	display.println("Scanning network...");
	display.display();
	WiFi.mode(WIFI_STA);
	int n = WiFi.scanNetworks();
	for (int i=0; i<n; i++){
		display.printf("%d  %s\n", i, WiFi.SSID(i).c_str());
	}
	display.display();
}
void tick(Adafruit_SSD1306 &display){}
void end(){
	WiFi.scanDelete();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

const Module wifi_deauth = {
	"WifiDeauth",
	&::wifi_deauth,
	wifi_deauth_mod::begin,
	wifi_deauth_mod::tick,
	wifi_deauth_mod::end
};
}

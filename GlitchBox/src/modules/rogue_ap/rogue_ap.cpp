#include "rogue_ap.h"

namespace rogue_ap_mod {

const char* AP_SSID = "Free Wifi";
const IPAddress apIP(192, 168, 4, 1);

DNSServer dns;
WebServer server(80);

const char PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
	<meta name="viewport" content="width=device-width,initial-scale=1">
	<title>Welcome</title>
	<style>
  body{margin:0;background:#000;color:#fff;font-family:sans-serif;
       text-align:center;display:flex;flex-direction:column;
       align-items:center;justify-content:center;min-height:100vh}
  img{max-width:100%;height:auto}
  h1{font-size:1.6rem;margin:1rem}
	</style>
</head>
<body>
  <h1>I am not a robot</h1>
</body></html>
)HTML";

void handleRoot() {
	server.send_P(200, "text/html", PAGE);
}

void handleRedirect() {
	server.sendHeader("Location", "http://192.168.4.1/", true);
	server.send(302, "text/plain", "");
}

void begin(Adafruit_SSD1306 &display){
	display.clearDisplay();
	display.setTextSize(1);
	display.setTextColor(SSD1306_WHITE);
	display.setCursor(0, 0);
	display.println("Rogue-Access-Point");
	display.display();
	WiFi.mode(WIFI_AP);
	if (!WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0)) || 
			!WiFi.softAP(AP_SSID)){
		display.println("[FAILED] Access-Point");
		display.display();
		return;
	}
	display.println("[OK] Access-Point");
	display.display();
	dns.start(53, "*", apIP);
	display.println("[OK] DNS");
	display.display();
	server.on("/", handleRoot);
	server.onNotFound(handleRedirect);
	server.begin();
	display.println("[OK] http server");
	display.display();
}
void tick(Adafruit_SSD1306 &display, int delta, bool enter){
	dns.processNextRequest();
	server.handleClient();
}

void end(){
	server.stop();
	dns.stop();
	WiFi.softAPdisconnect(true);
	WiFi.mode(WIFI_OFF);
	delay(100);
}

const Module rogue_ap = {
	"Rogue-AP",
	&::rogue_ap,
	rogue_ap_mod::begin,
	rogue_ap_mod::tick,
	rogue_ap_mod::end
};
}

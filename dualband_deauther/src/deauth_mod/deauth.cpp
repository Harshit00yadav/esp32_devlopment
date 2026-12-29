#include "deauth.h"

extern "C" int ieee80211_raw_frame_sanity_check(int32_t arg, int32_t arg2, int32_t arg3) {
	if (arg == 31337) return 1;
	else return 0;
}

namespace deauth_mod {
	static ScanResult results[MAX_APS];
	static size_t result_count = 0;

	static const char* auth_str(uint8_t m) {
		switch(m) {
			case WIFI_AUTH_OPEN:            return "OPEN";
			case WIFI_AUTH_WEP:             return "WEP";
			case WIFI_AUTH_WPA_PSK:         return "WPA";
			case WIFI_AUTH_WPA2_PSK:        return "WPA2";
			case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA/WPA2";
			case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA-ENT";
			case WIFI_AUTH_WPA3_PSK:        return "WPA3";
			case WIFI_AUTH_WPA2_WPA3_PSK:   return "WPA2/WPA3";
			case WIFI_AUTH_WAPI_PSK:        return "WAPI";
			case WIFI_AUTH_OWE:             return "OWE";
			default:                        return "?";
		}
	}

	static bool pmf_risk(uint8_t m) {
		return m == WIFI_AUTH_WPA3_PSK || m == WIFI_AUTH_WPA2_WPA3_PSK ||
			m == WIFI_AUTH_WPA3_ENT_192 || m == WIFI_AUTH_OWE;
	}

	static String mac_str(const uint8_t *m) {
		char b[18];
		snprintf(b, sizeof b, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
		return String(b);
	}

	esp_err_t wifi_scan_init() {
		esp_err_t err;
		err = nvs_flash_init();
		if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
			err = nvs_flash_erase();
			if (err != ESP_OK) return err;
			err = nvs_flash_init();
		}
		if (err != ESP_OK) return err;
		err = esp_netif_init();
		if (err != ESP_OK) return err;
		err = esp_event_loop_create_default();
		if (err != ESP_OK) return err;
		esp_netif_create_default_wifi_sta();
		wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
		err = esp_wifi_init(&cfg);
		if (err != ESP_OK) return err;
		err = esp_wifi_set_mode(WIFI_MODE_STA);
		if (err != ESP_OK) return err;
		err = esp_wifi_start();
		if (err != ESP_OK) return err;
		return ESP_OK;
	}

	size_t ap_count() { return result_count; }

	const ScanResult* AP(size_t i) { return i < result_count ? &results[i] : nullptr; }

	esp_err_t scan_networks() {
		static wifi_ap_record_t recs[MAX_APS];
		result_count = 0;
		esp_err_t err;
		err = esp_wifi_set_promiscuous(false);
		if (err != ESP_OK) return err;
		err = esp_wifi_set_country_code("US", true);
		if (err != ESP_OK) return err;
		err = esp_wifi_set_band_mode(WIFI_BAND_MODE_AUTO);
		if (err != ESP_OK) return err;
		wifi_scan_config_t sc = {};
		sc.ssid        = nullptr;
		sc.bssid       = nullptr;
		sc.channel     = 0;
		sc.show_hidden = true;
		sc.scan_type   = WIFI_SCAN_TYPE_ACTIVE;
		sc.scan_time.active.min = 80;
		sc.scan_time.active.max = 300;
		err = esp_wifi_scan_start(&sc, true);
		if (err != ESP_OK) return err;
		uint16_t n = MAX_APS;
		err = esp_wifi_scan_get_ap_records(&n, recs);
		if (err != ESP_OK) return err;
		if (n > MAX_APS) n = MAX_APS;
		for (uint16_t i = 0; i < n; i++) {
			memcpy(results[i].bssid, recs[i].bssid, 6);
			results[i].channel = recs[i].primary;
			results[i].rssi    = recs[i].rssi;
			results[i].auth    = recs[i].authmode;
			strncpy(results[i].ssid, (const char *)recs[i].ssid, 32);
			results[i].ssid[32] = 0;
			if (!results[i].ssid[0]) strcpy(results[i].ssid, "<hidden>");
		}
		result_count = n;
		return ESP_OK;
	}

	void serial_print_scan() {
		Serial.printf("--- %u APs ---\n", (unsigned)result_count);
		for (size_t i = 0; i < result_count; i++) {
			const ScanResult &r = results[i];
			Serial.printf("%2u %-17s ch=%-3u %s rssi=%-4d %-8s %s%s\n",
					(unsigned)i,
					mac_str(r.bssid).c_str(),
					r.channel,
					r.channel <= 14 ? "2.4G" : "5G  ",
					r.rssi,
					auth_str(r.auth),
					r.ssid,
					pmf_risk(r.auth) ? "  [PMF]" : "");
		}
		Serial.println("--- end ---");
	}
}

#pragma once
#include <Arduino.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <nvs_flash.h>
#include "../base_mod.h"

namespace deauth_mod {
	enum { MAX_APS=24, MAX_CLIENTS=26, CLIENT_TTL_MS=30000 };
	struct ScanResult {
		uint8_t bssid[6];
		uint8_t channel;
		int8_t rssi;
		uint8_t auth;
		char ssid[33];
	};

	esp_err_t wifi_scan_init();
	esp_err_t scan_networks();
	void serial_print_scan();
	size_t ap_count();
	const ScanResult* AP(size_t i);
}

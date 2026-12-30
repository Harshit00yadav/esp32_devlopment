#pragma once
#include <Arduino.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <nvs_flash.h>
#include "../base_mod.h"

namespace deauth_mod {
	enum { MAX_APS = 24, MAX_CLIENTS = 26 };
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

	// harvest-while-hammering: continuous victim discovery. Arm once before
	// the hammer loop; drain from the main loop while deauths transmit.
	// bssids: flat array, 6 bytes per BSSID (both bands of the target).
	void harvest_start(const char *ssid, const uint8_t *bssids, size_t n_bssids);
	bool harvest_pop(uint8_t *out_mac);

	// client_macs: flat array, 6 bytes per client (n_clients * 6), may be null
	esp_err_t send_deauth_hop(const uint8_t *bssid, const uint8_t *client_macs, size_t n_clients, uint16_t reason, int reps);
	void hop_stats(uint32_t &ok, uint32_t &fail);
}

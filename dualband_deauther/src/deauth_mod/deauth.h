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

	struct ClientResult {
		uint8_t mac[6];
		uint8_t channel;
		int8_t rssi;
		uint32_t last_seen_ms;
	};

	// diagnostics
	struct ScanDebug { uint32_t rx_total, rx_data, rx_probe; };
	void last_scan_debug(ScanDebug &out);
	void hop_stats(uint32_t &ok, uint32_t &fail);

	esp_err_t wifi_scan_init();
	esp_err_t scan_networks();
	void serial_print_scan();
	size_t ap_count();
	const ScanResult* AP(size_t i);
	esp_err_t passiveClientScan(const uint8_t *bssid, uint32_t duration_ms = 5000);
	esp_err_t activeClientScan(const uint8_t *bssid, uint32_t duration_ms = 5000);
	esp_err_t send_deauth_burst(const uint8_t *mac, const uint8_t *bssid, uint16_t reason, int count, uint32_t interval_ms);
	// client_macs: flat array, 6 bytes per client (n_clients * 6), may be null
	esp_err_t send_deauth_hop(const uint8_t *bssid, const uint8_t *client_macs, size_t n_clients, uint16_t reason, int reps);
	size_t client_count();
	const ClientResult* client(size_t i);
	void serial_print_clients();
	void clients_clear();
}

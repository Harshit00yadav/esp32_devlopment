#include "src/base_mod.h"
#include "src/deauth_mod/deauth.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("[OK] ESP32-C5 serial ready");
  esp_err_t err = deauth_mod::wifi_scan_init();
  if (err != ESP_OK) {
    Serial.printf("[FAILED] Wifi init\n\t\\__ err: %s\n", esp_err_to_name(err));
    return;
  }
}

void loop() {
  esp_err_t err = deauth_mod::scan_networks();
  if (err != ESP_OK) {
    Serial.printf("[FAILED] unable to perform scan\n\t\\__ err: %s\n", esp_err_to_name(err));
    for (;;) { delay(1000); }
  }
  deauth_mod::serial_print_scan();
  Serial.printf(
      "[OK] Scan completed\n\t\\__ APs found: %d\n",
      deauth_mod::ap_count()
      );
  delay(1000);
}

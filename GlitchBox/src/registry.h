#pragma once

#include "modules/fake_worker/fake_worker.h"
#include "modules/hiducky/hiducky.h"
#include "modules/wifi_deauth/wifi_deauth.h"
#include "modules/rogue_ap/rogue_ap.h"

const Module *const MODULES[] = {
	&fake_worker::fake_worker,
	&hiducky_mod::hiducky,
	&wifi_deauth_mod::wifi_deauth,
  &rogue_ap_mod::rogue_ap
};
const size_t MODULE_COUNT = sizeof(MODULES) / sizeof(MODULES[0]);

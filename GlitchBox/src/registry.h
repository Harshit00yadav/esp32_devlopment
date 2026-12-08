#pragma once

#include "modules/fake_worker/fake_worker.h"
#include "modules/hiducky/hiducky.h"

const Module *const MODULES[] = { &fake_worker::fake_worker, &hiducky_mod::hiducky };
const size_t MODULE_COUNT = sizeof(MODULES) / sizeof(MODULES[0]);
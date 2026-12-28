#pragma once
#include "mm_io/shared_memory.h"
namespace anyslider {
bool InitializeMmLedHooks(LPCWSTR name, bool diagnostics);
void ShutdownMmLedHooks();
}

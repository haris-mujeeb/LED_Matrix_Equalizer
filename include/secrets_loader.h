#pragma once
// Uses include/secrets.h when present, otherwise falls back to the example so
// the project still compiles (Wi-Fi will simply fail to connect).
#if __has_include("secrets.h")
#include "secrets.h"
#else
#warning "include/secrets.h not found - using secrets.example.h placeholders"
#include "secrets.example.h"
#endif

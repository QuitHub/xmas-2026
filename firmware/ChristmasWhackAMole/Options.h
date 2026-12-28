#pragma once
// No server, household details or deployment settings ship with the source.
// Private builds can supply an ignored LocalConfig.h alongside this file.
#if __has_include("LocalConfig.h")
#include "LocalConfig.h"
#endif

#ifndef XMAS_LOCAL_UPDATE
#define XMAS_LOCAL_UPDATE 0
#endif
#ifndef XMAS_RELAY_URI
#define XMAS_RELAY_URI ""
#endif
static constexpr bool relayConfigured = sizeof(XMAS_RELAY_URI) > 1;
static_assert(!relayConfigured || __builtin_strncmp(XMAS_RELAY_URI, "wss://", 6) == 0,
              "The optional relay requires a secure WebSocket URL.");

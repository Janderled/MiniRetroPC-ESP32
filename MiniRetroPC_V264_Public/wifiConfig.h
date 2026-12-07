#pragma once
// Configure locally. Never publish your credentials.
// ESP32 supports 2.4 GHz Wi-Fi only. Blank SSID = offline.
static const char* WIFI_SSID = "";
static const char* WIFI_PASSWORD = "";
// Opt-in only: choose a unique password of at least 12 characters.
static const bool SD_MANAGER_ENABLED = false;
static const char* SD_MANAGER_PASSWORD = "";
// POSIX timezone; BRT3 = UTC-3, no DST.
static const char* RETRO_TZ = "BRT3";

#pragma once
// Copy to Config.h. NEVER commit Config.h to GitHub.
#define WIFI_SSID "YOUR_2_4_GHZ_WIFI"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define BRIDGE_HOST "192.168.1.100" // IP of your Windows PC, no http://
#define BRIDGE_PORT 8765
#define BRIDGE_TOKEN "COPY_TOKEN_FROM_INSTALLER"
// Norway: automatic CET/CEST daylight saving.
#define TIME_ZONE "CET-1CEST,M3.5.0/2,M10.5.0/3"
// Set to 1 to recalibrate on next boot, then change back to 0 and upload again.
#define FORCE_TOUCH_CALIBRATION 0

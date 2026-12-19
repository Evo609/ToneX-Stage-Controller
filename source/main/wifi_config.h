/*
 Copyright (C) 2024  Greg Smith

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
 
*/

#pragma once
#include <stdint.h>
#include "sdkconfig.h"

enum WiFiSyncTypes
{
    WIFI_SYNC_TYPE_PARAMS,
    WIFI_SYNC_TYPE_PRESET_NAME,
    WIFI_SYNC_TYPE_PRESET,
    WIFI_SYNC_TYPE_CONFIG
};

void wifi_config_init(void);

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// The Wi-Fi of the controller, switched on or off without a restart: from the settings, the footswitches, the app
#define WIFI_STATE_OFF          0
#define WIFI_STATE_ON           1       // on, no phone yet
#define WIFI_STATE_CONNECTED    2       // a phone (or the router in station mode) is connected
void wifi_config_set_enabled(uint8_t on);
uint8_t wifi_config_state(void);
#endif

// threadsafe API
void wifi_request_sync(uint8_t type, void* arg1, void* arg2);
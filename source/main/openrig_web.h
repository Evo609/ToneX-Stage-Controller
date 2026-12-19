/*
 Phone panel for a ToneX One running OpenRig, served by the Builty web server.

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

#ifndef _OPENRIG_WEB_H
#define _OPENRIG_WEB_H

#include "esp_http_server.h"

#ifdef __cplusplus
extern "C" {
#endif

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// the panel, its state and commands, and for the app: firmware update, settings backup and restore, the catalog
#define OPENRIG_WEB_HANDLERS    7
#else
#define OPENRIG_WEB_HANDLERS    3
#endif

// Register before the wildcard file handler
void openrig_web_register(httpd_handle_t server);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

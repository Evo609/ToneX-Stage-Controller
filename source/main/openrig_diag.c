/*
 Counts signs of a weak power supply, for the phone panel.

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

// The chip that switches the backlight resets at a higher voltage than the
// processor, so a short dip can leave a controller that works with a dark screen.

#include <string.h>

#include "esp_system.h"
#include "nvs.h"

#include "openrig_diag.h"

#define DIAG_NAMESPACE      "openrig"
#define DIAG_KEY            "diag"
#define DIAG_SAVE_MS        60000

typedef struct
{
    uint16_t restored;
    uint16_t low_voltage;
} Counters;

static Counters counters;
static uint8_t start;
static volatile uint8_t checks;         // 0: none yet, 1: the chip answers right, 2: it does not
static volatile uint32_t errors;
static volatile uint8_t changed;
static uint8_t saved_once;
static uint32_t saved_ms;

static void count(uint16_t* counter)
{
    if (*counter < UINT16_MAX)
        (*counter)++;
    changed = 1;
}

void openrig_diag_init(void)
{
    nvs_handle_t handle;
    Counters stored;
    size_t size = sizeof(stored);

    if (nvs_open(DIAG_NAMESPACE, NVS_READONLY, &handle) == ESP_OK)
    {
        if ((nvs_get_blob(handle, DIAG_KEY, &stored, &size) == ESP_OK) && (size == sizeof(stored)))
            counters = stored;
        nvs_close(handle);
    }

    switch (esp_reset_reason())
    {
        case ESP_RST_BROWNOUT:
            start = OPENRIG_START_LOW_VOLTAGE;
            count(&counters.low_voltage);
            break;

        case ESP_RST_PANIC:
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
            start = OPENRIG_START_CRASH;
            break;

        default:
            start = OPENRIG_START_NORMAL;
            break;
    }
}

void openrig_diag_display(uint8_t ok, uint8_t lost)
{
    if (!ok)
    {
        errors++;
        return;
    }
    // Right after the start the outputs are known to be set. A chip that says otherwise then cannot be
    // trusted later, and its outputs are only written again, not counted.
    if (checks == 0)
        checks = lost ? 2 : 1;
    else if (lost && (checks == 1))
        count(&counters.restored);
}

void openrig_diag_get(OpenRigDiag* diag)
{
    diag->start = start;
    diag->watched = checks == 1;
    diag->restored = counters.restored;
    diag->low_voltage = counters.low_voltage;
    diag->errors = errors;
}

void openrig_diag_clear(void)
{
    memset(&counters, 0, sizeof(counters));
    errors = 0;
    changed = 1;
}

void openrig_diag_save(uint32_t now_ms)
{
    nvs_handle_t handle;
    Counters copy = counters;

    if (!changed || (saved_once && ((now_ms - saved_ms) < DIAG_SAVE_MS)))
        return;
    changed = 0;
    saved_once = 1;
    saved_ms = now_ms;
    if (nvs_open(DIAG_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK)
        return;
    if (nvs_set_blob(handle, DIAG_KEY, &copy, sizeof(copy)) == ESP_OK)
        nvs_commit(handle);
    nvs_close(handle);
}

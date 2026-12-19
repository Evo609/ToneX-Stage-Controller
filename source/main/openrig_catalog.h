/*
 Copyright (C) 2026  buzzyc (fork of TonexOneController by Greg Smith)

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

#ifndef _OPENRIG_CATALOG_H
#define _OPENRIG_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t category;
    uint8_t model;
    const char* name;
    const char* parameter[4];
    uint8_t parameter_used_mask;
} OpenRigCatalogModel;

const OpenRigCatalogModel* openrig_catalog_find_model(uint8_t category, uint8_t model);

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// The editor of the app (CATALOG.md of the app): every model of a block and all of its parameters.
// id is the number of /stage/state and of "p id value"; source the parameter in the table of the pedal.
#define TONEX_EDITOR_FIRST  28

typedef struct
{
    uint8_t id;
    uint8_t source;
    const char* name;
    const char* unit;
    uint8_t decimals;
    const char* options;        // "Pre|Post": buttons in place of a slider; NULL for none
} TonexEditorParam;

typedef struct
{
    uint8_t value;              // of the parameter that chooses the model
    const char* name;
    uint8_t count;
    const TonexEditorParam* params;
} TonexEditorModel;

typedef struct
{
    uint8_t category;           // as in the blocks of /stage/state; its name is the "category" of the catalog
    uint8_t model_id;           // the parameter that chooses the model; 0: one model
    uint8_t model_count;
    const TonexEditorModel* models;
} TonexEditorCategory;

const TonexEditorCategory* tonex_editor_categories(uint8_t* count);
// The ids from TONEX_EDITOR_FIRST: how many, and the parameter of the pedal of one (-1 for none)
uint8_t tonex_editor_count(void);
int tonex_editor_source(uint8_t id);
#endif
const char* openrig_catalog_category_name(uint8_t category);
const char* openrig_catalog_block_slot(uint8_t id);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

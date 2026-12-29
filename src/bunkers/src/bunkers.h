/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#ifndef __BUNKERS__H__
#define __BUNKERS__H__

typedef struct bunker_instance_t *bunker_t;

void
bunkersCreate(void);

void
bunkersDestroy(void);

void
bunkersOnCollision(void *data);

#ifdef UNIT_TESTING
#include "collision.h"
#include "graphGlutCallbacks.h"

typedef struct sprite sprite_t;

void
helperUT_bunkersInitPool(void);

bunker_t
helperUT_bunkersInjectInPool(int index);

sprite_t *
helperUT_bunkersGetSprite(bunker_t bunker);

bunker_t
helperUT_bunkersGetBunkerInstance(int bunker_index);

void
helperUT_bunkersSetCollisionHandle(bunker_t bunker, collision_handle_t collision_handle);

void
helperUT_bunkersSetDrawId(bunker_t bunker, graph_draw_id_t draw_id);
#endif /* UNIT_TESTING */

#endif /* __BUNKERS__H__ */

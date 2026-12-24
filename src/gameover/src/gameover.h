/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#ifndef __GAMEOVER_H__
#define __GAMEOVER_H__

void
gameOverInit(void);

void
gameOverDestroy(void);

#ifdef UNIT_TESTING
#include "fonts.h"
#include "graphGlutCallbacks.h"

void
helperUT_gameOverSetState(graph_draw_id_t border, graph_draw_id_t rectangle, fonts_handler_t *fonts);
#endif /* UNIT_TESTING */

#endif /* __GAMEOVER_H__ */

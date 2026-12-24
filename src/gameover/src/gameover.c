/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "fonts.h"
#include "graph.h"
#include <string.h>

#define GAMEOVER_BOX_WIDTH 57
#define GAMEOVER_BOX_HEIGTH 10

static fonts_handler_t *gameover_fonts;
static const char *gameover_text = "GAME OVER";
static graph_draw_params_t params = {
    .x = (GAME_WIDTH - GAMEOVER_BOX_WIDTH) / 2,
    .y = GAME_HEIGHT / 2,
    .w = GAMEOVER_BOX_WIDTH,
    .h = GAMEOVER_BOX_HEIGTH,
};
static graph_draw_id_t rectangle_id = GRAPH_DRAW_ID_INVALID;
static graph_draw_id_t border_id = GRAPH_DRAW_ID_INVALID;

void
gameOverInit(void)
{
    graph_drawable_t drawable = {
        .on_register_fn = NULL,
        .on_register_data = NULL,
        .on_draw_fn = graphDrawBorder,
        .on_draw_data = &params,
        .on_unregister_fn = NULL,
        .on_unregister_data = NULL,
        .layer = LAYER_OVERLAY,
    };

    border_id = graphRegisterDrawFunction(&drawable);
    drawable.on_draw_fn = graphDrawRectangle;
    rectangle_id = graphRegisterDrawFunction(&drawable);

    gameover_fonts = fontsCreateFontsHandler(strlen(gameover_text));
    fontsInitLayout(gameover_fonts, (GAME_WIDTH - GAMEOVER_BOX_WIDTH) / 2 + 2, GAME_HEIGHT / 2 + 2, LAYER_OVERLAY);
    fontsDraw(gameover_text, gameover_fonts);
}

void
gameOverDestroy(void)
{
    graphUnregisterDrawFunction(border_id);
    graphUnregisterDrawFunction(rectangle_id);
    fontsDestroyFontsHandler(gameover_fonts);
}

#ifdef UNIT_TESTING
void
helperUT_gameOverSetState(graph_draw_id_t border, graph_draw_id_t rectangle, fonts_handler_t *fonts)
{
    border_id = border;
    rectangle_id = rectangle;
    gameover_fonts = fonts;
}
#endif /* UNIT_TESTING */

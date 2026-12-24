/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "testGameOver.h"
#include "fonts.h"
#include "gameover.h"
#include "graph.h"
#include "graphGlutCallbacks.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define DRAWABLE_CTX_POOL_SIZE 2

typedef struct
{
    graph_on_draw_fn expected_draw_fn;
    graph_draw_params_t expected_params;
} drawable_check_ctx_t;

static const fonts_handler_t *fake_handler = (const fonts_handler_t *)(uintptr_t)0xCAFEBABE;
static const graph_draw_id_t expected_border_id = 10;
static const graph_draw_id_t expected_rectangle_id = 20;

static int
checkDrawable(CMockaValueData value, CMockaValueData check_data)
{
    const graph_drawable_t *drawable = (const graph_drawable_t *)value.ptr;
    const drawable_check_ctx_t *ctx = (const drawable_check_ctx_t *)check_data.ptr;
    const graph_draw_params_t *params;

    assert_non_null(drawable);
    assert_non_null(ctx);
    assert_non_null(drawable->on_draw_data);

    params = (const graph_draw_params_t *)drawable->on_draw_data;

    assert_int_equal(drawable->layer, LAYER_OVERLAY);
    assert_null(drawable->on_register_fn);
    assert_null(drawable->on_register_data);
    assert_ptr_equal(drawable->on_draw_fn, ctx->expected_draw_fn);
    assert_int_equal(params->x, ctx->expected_params.x);
    assert_int_equal(params->y, ctx->expected_params.y);
    assert_int_equal(params->w, ctx->expected_params.w);
    assert_int_equal(params->h, ctx->expected_params.h);
    assert_null(drawable->on_unregister_fn);
    assert_null(drawable->on_unregister_data);

    return 1;
}

static int
checkString(CMockaValueData value, CMockaValueData check_data)
{
    const char *const *actual = value.const_ptr;
    const char *expected = check_data.const_ptr;

    return actual != NULL && *actual != NULL && expected != NULL && strcmp(*actual, expected) == 0;
}

static void
expectRegisterDrawable(graph_on_draw_fn fn, const graph_draw_params_t *expected_params, graph_draw_id_t return_id)
{
    static drawable_check_ctx_t ctx_pool[DRAWABLE_CTX_POOL_SIZE];
    static size_t next_ctx = 0;
    drawable_check_ctx_t *ctx;

    if (next_ctx >= DRAWABLE_CTX_POOL_SIZE)
    {
        fail_msg("ctx_pool exhausted (%u entries): increase DRAWABLE_CTX_POOL_SIZE", DRAWABLE_CTX_POOL_SIZE);
    }

    ctx = &ctx_pool[next_ctx++];
    ctx->expected_draw_fn = fn;
    ctx->expected_params = *expected_params;

    expect_check_data(__wrap_graphRegisterDrawFunction, drawable, checkDrawable, (CMockaValueData){.ptr = ctx});
    expect_function_call(__wrap_graphRegisterDrawFunction);
    will_return(__wrap_graphRegisterDrawFunction, return_id);
}

void
testGameOverInit(void **status)
{
    (void)status;

    const int box_w = 57;
    const int box_h = 10;
    const graph_draw_params_t expected_params = {
        .x = (GAME_WIDTH - box_w) / 2,
        .y = GAME_HEIGHT / 2,
        .w = box_w,
        .h = box_h,
    };
    const char *expected_text = "GAME OVER";

    expectRegisterDrawable(graphDrawBorder, &expected_params, expected_border_id);
    expectRegisterDrawable(graphDrawRectangle, &expected_params, expected_rectangle_id);

    expect_int_value(__wrap_fontsCreateFontsHandler, size, strlen(expected_text));
    expect_function_call(__wrap_fontsCreateFontsHandler);
    will_return(__wrap_fontsCreateFontsHandler, fake_handler);

    expect_uint_value(__wrap_fontsInitLayout, h, (uintptr_t)fake_handler);
    expect_int_value(__wrap_fontsInitLayout, x, expected_params.x + 2);
    expect_int_value(__wrap_fontsInitLayout, y, expected_params.y + 2);
    expect_uint_value(__wrap_fontsInitLayout, layer, LAYER_OVERLAY);
    expect_function_call(__wrap_fontsInitLayout);

    expect_check_data(__wrap_fontsDraw, text, checkString, (CMockaValueData){.const_ptr = expected_text});
    expect_uint_value(__wrap_fontsDraw, fonts_handler, (uintptr_t)fake_handler);
    expect_function_call(__wrap_fontsDraw);

    gameOverInit();
}

static void
expectUnregisterDrawable(graph_draw_id_t id, int return_code)
{
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, id);
    expect_function_call(__wrap_graphUnregisterDrawFunction);
    will_return(__wrap_graphUnregisterDrawFunction, return_code);
}

void
testGameOverDestroy(void **status)
{
    (void)status;

    helperUT_gameOverSetState(expected_border_id, expected_rectangle_id, (fonts_handler_t *)fake_handler);

    expectUnregisterDrawable(expected_border_id, 0);
    expectUnregisterDrawable(expected_rectangle_id, 0);

    expect_uint_value(__wrap_fontsDestroyFontsHandler, fonts_handler, (uintptr_t)fake_handler);
    expect_function_call(__wrap_fontsDestroyFontsHandler);

    gameOverDestroy();
}

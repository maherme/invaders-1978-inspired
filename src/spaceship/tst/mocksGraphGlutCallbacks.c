/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "graphGlutCallbacks.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

graph_draw_id_t
__wrap_graphRegisterDrawFunction(graph_drawable_t *drawable)
{
    assert_non_null(drawable);

    check_expected_ptr(drawable);
    function_called();

    return (graph_draw_id_t)mock();
}

int
__wrap_graphUnregisterDrawFunction(graph_draw_id_t id)
{
    check_expected_uint(id);
    function_called();
    return (int)mock();
}

void
__wrap_graphRegisterDrawSprite(void *data)
{
    (void)data;
    function_called();
}

void
__wrap_graphDrawSprite(void *data)
{
    (void)data;
    function_called();
}

void
__wrap_graphUnregisterDrawSprite(void *data)
{
    (void)data;
    function_called();
}

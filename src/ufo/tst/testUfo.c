/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "testUfo.h"
#include "collision.h"
#include "entity_types.h"
#include "events.h"
#include "graph.h"
#include "ufo.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

int
__wrap_rand(void)
{
    function_called();
    return (int)mock();
}

static int
checkCollisionHandleStruct(CMockaValueData value, CMockaValueData check_data)
{
    collision_handle_t *expected = (collision_handle_t *)check_data.ptr;
    collision_handle_t *actual = (collision_handle_t *)value.ptr;

    return (actual->generation == expected->generation && actual->index == expected->index);
}

static collision_handle_t expected_collision_handle;

static void
checkCollisionUnregisterCollider(collision_handle_t handle)
{
    expected_collision_handle = handle;

    expect_check_data(__wrap_collisionUnregisterCollider,
                      handle,
                      checkCollisionHandleStruct,
                      cast_ptr_to_cmocka_value(&expected_collision_handle));

    will_return(__wrap_collisionUnregisterCollider, 0);
    expect_function_call(__wrap_collisionUnregisterCollider);
}

static int
checkUfoCollider(CMockaValueData value, CMockaValueData check_data)
{
    const collider_t *actual = (const collider_t *)value.ptr;
    ufo_t expected_ufo = (ufo_t)check_data.ptr;
    sprite_t *sprite = helperUT_ufoGetSprite();

    assert_non_null(actual);
    assert_non_null(sprite);

    assert_ptr_equal(actual->x, &sprite->x);
    assert_ptr_equal(actual->y, &sprite->y);
    assert_int_equal(actual->width, sprite->width);
    assert_int_equal(actual->height, sprite->height);
    assert_ptr_equal(actual->pixel_data_ref, (const char **)&sprite->image);
    assert_int_equal(actual->entity, ENTITY_UFO);
    assert_ptr_equal(actual->owner, expected_ufo);

    return 1;
}

static int
checkUfoDrawable(CMockaValueData value, CMockaValueData check_data)
{
    (void)check_data;
    const graph_drawable_t *actual = (const graph_drawable_t *)value.ptr;
    sprite_t *sprite = helperUT_ufoGetSprite();

    assert_non_null(actual);
    assert_non_null(sprite);

    assert_int_equal(actual->layer, LAYER_GAME_OBJECTS);
    assert_ptr_equal(actual->on_register_fn, graphRegisterDrawSprite);
    assert_ptr_equal(actual->on_draw_fn, graphDrawSprite);
    assert_ptr_equal(actual->on_unregister_fn, graphUnregisterDrawSprite);
    assert_ptr_equal(actual->on_register_data, sprite);
    assert_ptr_equal(actual->on_draw_data, sprite);
    assert_ptr_equal(actual->on_unregister_data, sprite);

    return 1;
}

void
testUfoCreateLeftDirection(void **status)
{
    (void)status;
    collision_handle_t fake_collision_handle = {0};
    ufo_t ufo = helperUT_ufoGetInstance();

    will_return(__wrap_rand, 1);
    expect_function_call(__wrap_rand);

    expect_function_call(__wrap_graphUpdateTimeSprite);

    expect_check_data(__wrap_graphRegisterDrawFunction, drawable, checkUfoDrawable, cast_ptr_to_cmocka_value(ufo));
    will_return(__wrap_graphRegisterDrawFunction, (graph_draw_id_t)(1));
    expect_function_call(__wrap_graphRegisterDrawFunction);

    expect_check_data(__wrap_collisionRegisterCollider, collider, checkUfoCollider, cast_ptr_to_cmocka_value(ufo));
    will_return(__wrap_collisionRegisterCollider, &fake_collision_handle);
    expect_function_call(__wrap_collisionRegisterCollider);

    (void)ufoCreate();
    assert_int_equal(LEFT, ufoGetDirection(ufo));
}

void
testUfoCreateRightDirection(void **status)
{
    (void)status;
    collision_handle_t fake_collision_handle = {0};
    ufo_t ufo = helperUT_ufoGetInstance();

    will_return(__wrap_rand, RAND_MAX);
    expect_function_call(__wrap_rand);

    expect_function_call(__wrap_graphUpdateTimeSprite);

    expect_check_data(__wrap_graphRegisterDrawFunction, drawable, checkUfoDrawable, cast_ptr_to_cmocka_value(ufo));
    will_return(__wrap_graphRegisterDrawFunction, (graph_draw_id_t)(1));
    expect_function_call(__wrap_graphRegisterDrawFunction);

    expect_check_data(__wrap_collisionRegisterCollider, collider, checkUfoCollider, cast_ptr_to_cmocka_value(ufo));
    will_return(__wrap_collisionRegisterCollider, &fake_collision_handle);
    expect_function_call(__wrap_collisionRegisterCollider);

    (void)ufoCreate();
    assert_int_equal(RIGHT, ufoGetDirection(ufo));
}

void
testUfoDestroyNullParameter(void **status)
{
    (void)status;

    ufoDestroy(NULL);
}

void
testUfoDestroy(void **status)
{
    (void)status;
    ufo_t ufo = helperUT_ufoGetInstance();
    helperUT_ufoSetCollisionHandle(ufo, expected_collision_handle);
    graph_draw_id_t expected_draw_id = 3;
    helperUT_ufoSetDrawId(ufo, expected_draw_id);

    will_return(__wrap_graphUnregisterDrawFunction, 0);
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, expected_draw_id);
    expect_function_call(__wrap_graphUnregisterDrawFunction);
    checkCollisionUnregisterCollider(expected_collision_handle);

    ufoDestroy(ufo);

    assert_false(ufoAlive(ufo));
}

void
testUfoAliveNullParameter(void **status)
{
    (void)status;

    assert_false(ufoAlive(NULL));
}

void
testUfoAliveFalse(void **status)
{
    (void)status;
    ufo_t ufo = helperUT_ufoGetInstance();
    helperUT_ufoSetAlive(ufo, false);

    assert_false(ufoAlive(ufo));
}

void
testUfoAliveTrue(void **status)
{
    (void)status;
    ufo_t ufo = helperUT_ufoGetInstance();

    assert_true(ufoAlive(ufo));
}

void
testUfoGetDirectionNullParameter(void **status)
{
    (void)status;

    assert_int_equal(INVALID_DIR, ufoGetDirection(NULL));
}

void
testUfoCheckForMovingNullParameter(void **status)
{
    (void)status;

    assert_false(ufoCheckForMoving(NULL));
}

void
testUfoCheckForMovingAliveFalse(void **status)
{
    (void)status;

    ufo_t ufo = helperUT_ufoGetInstance();
    helperUT_ufoSetAlive(ufo, false);

    assert_false(ufoCheckForMoving(ufo));
}

void
testUfoCheckForMovingTimeoutFalse(void **status)
{
    (void)status;

    ufo_t ufo = helperUT_ufoGetInstance();
    helperUT_ufoSetTimeToAppear(ufo, 1);

    will_return(__wrap_utilsCheckTimeout, false);
    expect_function_call(__wrap_utilsCheckTimeout);

    assert_false(ufoCheckForMoving(ufo));
}

void
testUfoCheckForMovingTrue(void **status)
{
    (void)status;

    ufo_t ufo = helperUT_ufoGetInstance();
    helperUT_ufoSetTimeToAppear(ufo, 1);

    will_return(__wrap_utilsCheckTimeout, true);
    expect_function_call(__wrap_utilsCheckTimeout);

    assert_true(ufoCheckForMoving(ufo));
}

void
testUfoCheckForMovingTrueMoreCalls(void **status)
{
    (void)status;

    ufo_t ufo = helperUT_ufoGetInstance();
    helperUT_ufoSetTimeToAppear(ufo, 1);

    will_return(__wrap_utilsCheckTimeout, true);
    expect_function_call(__wrap_utilsCheckTimeout);

    assert_true(ufoCheckForMoving(ufo));
    /* no more calls to utilsCheckTimeout are expected from here */
    assert_true(ufoCheckForMoving(ufo));
}

void
testUfoGetPoints(void **status)
{
    (void)status;

    unsigned int expected_points = 50;
    helperUT_ufoSetPoints(expected_points);

    assert_uint_equal(expected_points, ufoGetPoints());
}

void
testUfoPointsByDangerLevel(void **status)
{
    (void)status;
    danger_level_t danger_lv = DANGER_LOW;
    unsigned int expected_points = 50;

    ufoOnDangerLevelChanged(&danger_lv);
    assert_uint_equal(expected_points, helperUT_ufoGetPoints());

    danger_lv = DANGER_MID;
    expected_points = 150;

    ufoOnDangerLevelChanged(&danger_lv);
    assert_uint_equal(expected_points, helperUT_ufoGetPoints());

    danger_lv = DANGER_HIGH;
    expected_points = 300;

    ufoOnDangerLevelChanged(&danger_lv);
    assert_uint_equal(expected_points, helperUT_ufoGetPoints());
}

void
testUfoOnCollisionEntityA(void **status)
{
    (void)status;

    ufo_t ufo = helperUT_ufoGetInstance();
    graph_draw_id_t expected_draw_id = 3;
    helperUT_ufoSetDrawId(ufo, expected_draw_id);
    helperUT_ufoSetCollisionHandle(ufo, expected_collision_handle);
    unsigned int expected_points = 150;
    helperUT_ufoSetPoints(expected_points);

    collision_event_t collision_data = {
        .entity_a = ENTITY_UFO,
        .owner_a = ufo,
        .bounds_a =
            {
                .x = 10,
                .y = 20,
                .width = 16,
                .height = 8,
            },
        .entity_b = ENTITY_SPACESHIP_BULLET,
        .bounds_b =
            {
                .x = 100,
                .y = 200,
                .width = 32,
                .height = 16,
            },
    };

    expect_uint_value(__wrap_eventEmit, type, EVENT_ENTITY_DIED);
    expect_function_call(__wrap_eventEmit);

    will_return(__wrap_graphUnregisterDrawFunction, 0);
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, expected_draw_id);
    expect_function_call(__wrap_graphUnregisterDrawFunction);

    checkCollisionUnregisterCollider(expected_collision_handle);

    ufoOnCollision(&collision_data);

    assert_int_equal(10, death_event_data.x);
    assert_int_equal(20, death_event_data.y);
    assert_int_equal(16, death_event_data.width);
    assert_int_equal(8, death_event_data.height);
    assert_uint_equal(expected_points, death_event_data.points);
    assert_int_equal(ENTITY_UFO, death_event_data.entity_type);
}

void
testUfoOnCollisionEntityB(void **status)
{
    (void)status;

    ufo_t ufo = helperUT_ufoGetInstance();
    graph_draw_id_t expected_draw_id = 3;
    helperUT_ufoSetDrawId(ufo, expected_draw_id);
    helperUT_ufoSetCollisionHandle(ufo, expected_collision_handle);
    unsigned int expected_points = 300;
    helperUT_ufoSetPoints(expected_points);

    collision_event_t collision_data = {
        .entity_a = ENTITY_SPACESHIP_BULLET,
        .owner_a = NULL,
        .bounds_a =
            {
                .x = 100,
                .y = 200,
                .width = 32,
                .height = 16,
            },
        .entity_b = ENTITY_UFO,
        .owner_b = ufo,
        .bounds_b =
            {
                .x = 30,
                .y = 40,
                .width = 16,
                .height = 8,
            },
    };

    expect_uint_value(__wrap_eventEmit, type, EVENT_ENTITY_DIED);
    expect_function_call(__wrap_eventEmit);

    will_return(__wrap_graphUnregisterDrawFunction, 0);
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, expected_draw_id);
    expect_function_call(__wrap_graphUnregisterDrawFunction);

    checkCollisionUnregisterCollider(expected_collision_handle);

    ufoOnCollision(&collision_data);

    assert_int_equal(30, death_event_data.x);
    assert_int_equal(40, death_event_data.y);
    assert_int_equal(16, death_event_data.width);
    assert_int_equal(8, death_event_data.height);
    assert_uint_equal(expected_points, death_event_data.points);
    assert_int_equal(ENTITY_UFO, death_event_data.entity_type);
}

void
testUfoOnCollisionNoUfo(void **status)
{
    (void)status;

    collision_event_t collision_data = {
        .entity_a = ENTITY_COUNT,
        .owner_a = NULL,
        .entity_b = ENTITY_COUNT,
        .owner_b = NULL,
    };

    ufoOnCollision(&collision_data);
}

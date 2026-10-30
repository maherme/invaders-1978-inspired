/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2025 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "testSpaceship.h"
#include "collision.h"
#include "events.h"
#include "graph.h"
#include "spaceship.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

static void
foo_cb(void)
{
    function_called();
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
checkSpaceshipCollider(CMockaValueData value, CMockaValueData check_data)
{
    const collider_t *actual = (const collider_t *)value.ptr;
    spaceship_t expected_spaceship = (spaceship_t)check_data.ptr;
    sprite_t *sprite = helperUT_spaceshipGetSprite();

    assert_non_null(actual);
    assert_non_null(sprite);

    assert_ptr_equal(actual->x, &sprite->x);
    assert_ptr_equal(actual->y, &sprite->y);
    assert_int_equal(actual->width, sprite->width);
    assert_int_equal(actual->height, sprite->height);
    assert_ptr_equal(actual->pixel_data_ref, (const char **)&sprite->image);
    assert_int_equal(actual->entity, ENTITY_SPACESHIP);
    assert_ptr_equal(actual->owner, expected_spaceship);

    return 1;
}

static int
checkSpaceshipDrawable(CMockaValueData value, CMockaValueData check_data)
{
    (void)check_data;
    const graph_drawable_t *actual = (const graph_drawable_t *)value.ptr;
    sprite_t *sprite = helperUT_spaceshipGetSprite();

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
testSpaceshipCreate(void **status)
{
    (void)status;
    collision_handle_t fake_collision_handle = {0};
    int x_pos = 10;
    int y_pos = 20;
    spaceship_t spaceship = helperUT_spaceshipGetInstance();

    expect_check_data(__wrap_graphRegisterDrawFunction, drawable, checkSpaceshipDrawable, cast_ptr_to_cmocka_value(spaceship));
    will_return(__wrap_graphRegisterDrawFunction, (graph_draw_id_t)(1));
    expect_function_call(__wrap_graphRegisterDrawFunction);

    expect_check_data(__wrap_collisionRegisterCollider, collider, checkSpaceshipCollider, cast_ptr_to_cmocka_value(spaceship));
    will_return(__wrap_collisionRegisterCollider, &fake_collision_handle);
    expect_function_call(__wrap_collisionRegisterCollider);

    (void)spaceshipCreate(x_pos, y_pos, foo_cb);

    assert_true(spaceshipAlive(spaceship));
}

void
testSpaceshipAliveNullParameter(void **status)
{
    (void)status;

    assert_false(spaceshipAlive(NULL));
}

void
testSpaceshipAliveFalse(void **status)
{
    (void)status;
    spaceship_t spaceship = helperUT_spaceshipGetInstance();
    helperUT_spaceshipSetAlive(spaceship, false);

    assert_false(spaceshipAlive(spaceship));
}

void
testSpaceshipAliveTrue(void **status)
{
    (void)status;
    spaceship_t spaceship = helperUT_spaceshipGetInstance();

    assert_true(spaceshipAlive(spaceship));
}

void
testSpaceshipOnCollisionEntityA(void **status)
{
    (void)status;

    spaceship_t spaceship = helperUT_spaceshipGetInstance();
    helperUT_spaceshipSetCollisionHandle(spaceship, expected_collision_handle);
    graph_draw_id_t expected_draw_id = 3;
    helperUT_spaceshipSetDrawId(spaceship, expected_draw_id);

    collision_event_t collision_data = {
        .entity_a = ENTITY_SPACESHIP,
        .owner_a = spaceship,
        .bounds_a =
            {
                .x = 10,
                .y = 20,
                .width = 13,
                .height = 8,
            },
        .entity_b = ENTITY_ALIEN_BULLET,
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

    spaceshipOnCollision(&collision_data);

    assert_int_equal(10, death_event_data.x);
    assert_int_equal(20, death_event_data.y);
    assert_int_equal(13, death_event_data.width);
    assert_int_equal(8, death_event_data.height);
    assert_int_equal(ENTITY_SPACESHIP, death_event_data.entity_type);
}

void
testSpaceshipOnCollisionEntityB(void **status)
{
    (void)status;

    spaceship_t spaceship = helperUT_spaceshipGetInstance();
    helperUT_spaceshipSetCollisionHandle(spaceship, expected_collision_handle);
    graph_draw_id_t expected_draw_id = 3;
    helperUT_spaceshipSetDrawId(spaceship, expected_draw_id);

    collision_event_t collision_data = {
        .entity_a = ENTITY_ALIEN_BULLET,
        .owner_a = NULL,
        .bounds_a =
            {
                .x = 100,
                .y = 200,
                .width = 32,
                .height = 16,
            },
        .entity_b = ENTITY_SPACESHIP,
        .owner_b = spaceship,
        .bounds_b =
            {
                .x = 30,
                .y = 40,
                .width = 13,
                .height = 8,
            },
    };

    expect_uint_value(__wrap_eventEmit, type, EVENT_ENTITY_DIED);
    expect_function_call(__wrap_eventEmit);

    will_return(__wrap_graphUnregisterDrawFunction, 0);
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, expected_draw_id);
    expect_function_call(__wrap_graphUnregisterDrawFunction);

    checkCollisionUnregisterCollider(expected_collision_handle);

    spaceshipOnCollision(&collision_data);

    assert_int_equal(30, death_event_data.x);
    assert_int_equal(40, death_event_data.y);
    assert_int_equal(13, death_event_data.width);
    assert_int_equal(8, death_event_data.height);
    assert_int_equal(ENTITY_SPACESHIP, death_event_data.entity_type);
}

void
testSpaceshipOnCollisionNoSpaceship(void **status)
{
    (void)status;

    collision_event_t collision_data = {
        .entity_a = ENTITY_COUNT,
        .owner_a = NULL,
        .entity_b = ENTITY_COUNT,
        .owner_b = NULL,
    };

    spaceshipOnCollision(&collision_data);
}

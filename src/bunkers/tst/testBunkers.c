/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "testBunkers.h"
#include "bunkers.h"
#include "collision.h"
#include "mocksExplosion.h"
#include "mocksGraph.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

int
setup(void **state)
{
    (void)state;
    helperUT_bunkersInitPool();
    return 0;
}

static int
checkBunkerCollider(CMockaValueData value, CMockaValueData check_data)
{
    const collider_t *actual = (const collider_t *)value.ptr;
    bunker_t expected_bunker = (bunker_t)check_data.ptr;
    sprite_t *sprite = helperUT_bunkersGetSprite(expected_bunker);

    assert_non_null(actual);
    assert_non_null(sprite);

    assert_ptr_equal(actual->x, &sprite->x);
    assert_ptr_equal(actual->y, &sprite->y);
    assert_int_equal(actual->width, sprite->width);
    assert_int_equal(actual->height, sprite->height);
    assert_ptr_equal(actual->pixel_data_ref, (const char **)&sprite->image);
    assert_int_equal(actual->entity, ENTITY_BUNKER);
    assert_ptr_equal(actual->owner, expected_bunker);

    return 1;
}

static int
checkBunkerDrawable(CMockaValueData value, CMockaValueData check_data)
{
    const graph_drawable_t *actual = (const graph_drawable_t *)value.ptr;
    bunker_t expected_bunker = (bunker_t)check_data.ptr;
    sprite_t *sprite = helperUT_bunkersGetSprite(expected_bunker);

    assert_non_null(actual);
    assert_non_null(sprite);

    assert_int_equal(actual->layer, LAYER_BACKGROUND);
    assert_ptr_equal(actual->on_register_fn, graphRegisterDrawSprite);
    assert_ptr_equal(actual->on_draw_fn, graphDrawSprite);
    assert_ptr_equal(actual->on_unregister_fn, graphUnregisterDrawSprite);
    assert_ptr_equal(actual->on_register_data, sprite);
    assert_ptr_equal(actual->on_draw_data, sprite);
    assert_ptr_equal(actual->on_unregister_data, sprite);

    return 1;
}

void
testBunkersCreate(void **status)
{
    (void)status;
    collision_handle_t fake_collision_handle = {0};

    for (size_t i = 0; i < NUM_TEST_BUNKERS; i++)
    {
        bunker_t bunker = helperUT_bunkersGetBunkerInstance(i);

        expect_check_data(__wrap_graphRegisterDrawFunction, drawable, checkBunkerDrawable, cast_ptr_to_cmocka_value(bunker));
        will_return(__wrap_graphRegisterDrawFunction, (graph_draw_id_t)(i + 1));
        expect_function_call(__wrap_graphRegisterDrawFunction);

        expect_check_data(__wrap_collisionRegisterCollider, collider, checkBunkerCollider, cast_ptr_to_cmocka_value(bunker));
        will_return(__wrap_collisionRegisterCollider, &fake_collision_handle);
        expect_function_call(__wrap_collisionRegisterCollider);
    }

    bunkersCreate();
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

void
testBunkersDestroy(void **status)
{
    (void)status;
    for (size_t i = 0; i < NUM_TEST_BUNKERS; i++)
    {
        bunker_t bunker = helperUT_bunkersInjectInPool(i);
        helperUT_bunkersSetCollisionHandle(bunker, expected_collision_handle);
        helperUT_bunkersSetDrawId(bunker, (graph_draw_id_t)i);
    }

    for (size_t i = 0; i < NUM_TEST_BUNKERS; i++)
    {
        will_return(__wrap_graphUnregisterDrawFunction, 0);
        expect_uint_value(__wrap_graphUnregisterDrawFunction, id, (graph_draw_id_t)i);
        expect_function_call(__wrap_graphUnregisterDrawFunction);
        checkCollisionUnregisterCollider(expected_collision_handle);
    }

    bunkersDestroy();
}

static void
runBunkersOnCollisionBulletTest(entity_type_t bullet_type, bool bunker_is_entity_a)
{
    bunker_t bunker = helperUT_bunkersInjectInPool(0);
    sprite_t *bunker_sprite = helperUT_bunkersGetSprite(bunker);

    helperUT_explosionsSetStaticFrameSize(6, 8);

    collision_event_t collision = {
        .entity_a = bunker_is_entity_a ? ENTITY_BUNKER : bullet_type,
        .entity_b = bunker_is_entity_a ? bullet_type : ENTITY_BUNKER,
        .owner_a = bunker_is_entity_a ? bunker : NULL,
        .owner_b = bunker_is_entity_a ? NULL : bunker,
        .bounds_a =
            {
                .x = 40,
                .y = 60,
                .width = 4,
                .height = 8,
            },
        .bounds_b =
            {
                .x = 80,
                .y = 100,
                .width = 10,
                .height = 12,
            },
    };

    const collision_bounds_t *bullet_bounds = bunker_is_entity_a ? &collision.bounds_b : &collision.bounds_a;

    expect_uint_value(__wrap_explosionsGetStaticFrame, type, bullet_type);
    expect_int_value(__wrap_explosionsGetStaticFrame, num_frame, 0);
    expect_function_call(__wrap_explosionsGetStaticFrame);

    expect_uint_value(__wrap_graphMakeFootprintSprite, sprite, (uintptr_t)bunker_sprite);
    expect_any(__wrap_graphMakeFootprintSprite, mask);
    expect_function_call(__wrap_graphMakeFootprintSprite);

    expect_uint_value(__wrap_graphUpdateSprite, sprite, (uintptr_t)bunker_sprite);
    expect_function_call(__wrap_graphUpdateSprite);

    bunkersOnCollision(&collision);

    const sprite_t *mask = helperUT_getCapturedMask();

    /* mask width / 2 = 3 */
    assert_int_equal(mask->x, bullet_bounds->x - 3);

    int expected_y = bullet_bounds->y;

    if (bullet_type == ENTITY_ALIEN_BULLET)
    {
        expected_y -= bullet_bounds->height / 2;
    }

    assert_int_equal(mask->y, expected_y);
    assert_int_equal(mask->width, 6);
    assert_int_equal(mask->height, 8);

    assert_ptr_equal(helperUT_getCapturedFootprintSprite(), bunker_sprite);
    assert_ptr_equal(helperUT_getCapturedUpdatedSprite(), bunker_sprite);
}

void
testBunkersOnCollisionShipBulletEntityA(void **status)
{
    (void)status;
    runBunkersOnCollisionBulletTest(ENTITY_SPACESHIP_BULLET, true);
}

void
testBunkersOnCollisionAlienBulletEntityA(void **status)
{
    (void)status;
    runBunkersOnCollisionBulletTest(ENTITY_ALIEN_BULLET, true);
}

void
testBunkersOnCollisionShipBulletEntityB(void **status)
{
    (void)status;
    runBunkersOnCollisionBulletTest(ENTITY_SPACESHIP_BULLET, false);
}

void
testBunkersOnCollisionAlienBulletEntityB(void **status)
{
    (void)status;
    runBunkersOnCollisionBulletTest(ENTITY_ALIEN_BULLET, false);
}

void
testBunkersOnCollisionNoBunker(void **status)
{
    (void)status;

    collision_event_t collision = {
        .entity_a = ENTITY_ALIEN,
        .entity_b = ENTITY_SPACESHIP_BULLET,
        .owner_a = NULL,
        .owner_b = NULL,
    };

    bunkersOnCollision(&collision);
}

void
testBunkersOnCollisionNullOwner(void **status)
{
    (void)status;

    collision_event_t collision = {
        .entity_a = ENTITY_BUNKER,
        .entity_b = ENTITY_SPACESHIP_BULLET,
        .owner_a = NULL,
        .owner_b = NULL,
    };

    bunkersOnCollision(&collision);
}

void
testBunkersOnCollisionUnsupportedEntity(void **status)
{
    (void)status;

    bunker_t bunker = helperUT_bunkersInjectInPool(0);

    collision_event_t collision = {
        .entity_a = ENTITY_BUNKER,
        .entity_b = ENTITY_ALIEN,
        .owner_a = bunker,
        .owner_b = NULL,
    };

    bunkersOnCollision(&collision);
}

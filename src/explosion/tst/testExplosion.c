/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "testExplosion.h"
#include "entity_types.h"
#include "events.h"
#include "explosion.h"
#include "graph.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

int
teardown(void **state)
{
    (void)state;
    helperUT_explosionResetList();
    return 0;
}

int
__wrap_clock_gettime(clockid_t clockid, struct timespec *tp)
{
    assert_int_equal(clockid, CLOCK_MONOTONIC);
    assert_non_null(tp);
    tp->tv_sec = (time_t)mock_type(time_t);
    tp->tv_nsec = (long)mock_type(long);
    function_called();
    return 0;
}

static const unsigned int expected_explosion_heights[] = {
    [ENTITY_SPACESHIP_BULLET] = 8,
    [ENTITY_ALIEN_BULLET] = 8,
    [ENTITY_SPACESHIP] = 8,
    [ENTITY_UFO] = 8,
    [ENTITY_ALIEN] = 8,
};

static const unsigned int expected_explosion_widths[] = {
    [ENTITY_SPACESHIP_BULLET] = 8,
    [ENTITY_ALIEN_BULLET] = 6,
    [ENTITY_SPACESHIP] = 16,
    [ENTITY_UFO] = 24,
    [ENTITY_ALIEN] = 14,
};

static const void *captured_sprite_ptr = NULL;

static int
checkExplosionDrawable(CMockaValueData value, CMockaValueData check_data)
{
    (void)check_data;
    const graph_drawable_t *actual = (const graph_drawable_t *)value.ptr;

    assert_non_null(actual);
    assert_non_null(actual->on_register_data);

    assert_int_equal(actual->layer, LAYER_EFFECTS);
    assert_ptr_equal(actual->on_register_fn, graphRegisterDrawSprite);
    assert_ptr_equal(actual->on_draw_fn, graphDrawSprite);
    assert_ptr_equal(actual->on_unregister_fn, graphUnregisterDrawSprite);
    /* The three pointers point to the same object */
    assert_ptr_equal(actual->on_register_data, actual->on_draw_data);
    assert_ptr_equal(actual->on_register_data, actual->on_unregister_data);

    captured_sprite_ptr = actual->on_register_data;

    return 1;
}

static void
checkExplosionCreate(entity_type_t type)
{
    captured_sprite_ptr = NULL;

    expect_function_call(__wrap_utilsCalloc);
    expect_function_call(__wrap_utilsCalloc);
    if (type == ENTITY_SPACESHIP)
    {
        will_return(__wrap_clock_gettime, 0); /* tv_sec */
        will_return(__wrap_clock_gettime, 0); /* tv_nsec */
        expect_function_call(__wrap_clock_gettime);
    }
    will_return(__wrap_clock_gettime, 0); /* tv_sec */
    will_return(__wrap_clock_gettime, 0); /* tv_nsec */
    expect_function_call(__wrap_clock_gettime);

    expect_check_data(__wrap_graphRegisterDrawFunction, drawable, checkExplosionDrawable, cast_ptr_to_cmocka_value(NULL));
    will_return(__wrap_graphRegisterDrawFunction, (graph_draw_id_t)1);
    expect_function_call(__wrap_graphRegisterDrawFunction);
}

static explosion_t
registerExplosion(int x, int y, entity_type_t type, void (*callback)(void))
{
    checkExplosionCreate(type);

    explosion_t created_explosion = explosionCreate(x, y, type, callback);
    assert_non_null(created_explosion);
    assert_non_null(captured_sprite_ptr);
    assert_ptr_equal(captured_sprite_ptr, helperUT_getSpritePtrFromExplosion(created_explosion));

    sprite_t created_sprite = helperUT_getSpriteFromExplosion(created_explosion);
    assert_int_equal(created_sprite.x, x - (int)expected_explosion_widths[type] / 2);
    assert_int_equal(created_sprite.y, y);
    assert_true(created_sprite.visible);
    assert_ptr_equal(callback, helperUT_getCallbackFromExplosion(created_explosion));

    if (type == ENTITY_SPACESHIP)
    {
        assert_int_equal(created_sprite.num_frames, 2);
        assert_non_null(created_sprite.image_base);
    }

    return created_explosion;
}

static entity_type_t explosions[] = {ENTITY_SPACESHIP_BULLET, ENTITY_ALIEN_BULLET, ENTITY_SPACESHIP, ENTITY_UFO, ENTITY_ALIEN};

void
testExplosionCreate(void **status)
{
    (void)status;

    for (size_t i = 0; i < sizeof(explosions) / sizeof(explosions[0]); i++)
    {
        (void)registerExplosion(0, 0, explosions[i], NULL);
    }
}

void
testExplosionsDestroyListEmpty(void **status)
{
    (void)status;

    explosionsDestroy();
}

void
testExplosionsDestroyTimeoutFalse(void **status)
{
    (void)status;
    registerExplosion(0, 0, ENTITY_SPACESHIP_BULLET, NULL);

    will_return(__wrap_utilsCheckTimeout, false);
    expect_function_call(__wrap_utilsCheckTimeout);
    explosionsDestroy();
}

void
testExplosionsDestroyTimeoutTrue(void **status)
{
    (void)status;
    explosion_t explosion = registerExplosion(0, 0, ENTITY_SPACESHIP_BULLET, NULL);
    graph_draw_id_t expected_draw_id = 3;
    helperUT_explosionSetDrawId(explosion, expected_draw_id);

    will_return(__wrap_utilsCheckTimeout, true);
    expect_function_call(__wrap_utilsCheckTimeout);

    will_return(__wrap_graphUnregisterDrawFunction, 0);
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, expected_draw_id);
    expect_function_call(__wrap_graphUnregisterDrawFunction);

    explosionsDestroy();
}

static void
foo(void)
{
    function_called();
}

void
testExplosionsDestroyTimeoutCallback(void **status)
{
    (void)status;
    explosion_t explosion = registerExplosion(0, 0, ENTITY_SPACESHIP_BULLET, foo);
    graph_draw_id_t expected_draw_id = 3;
    helperUT_explosionSetDrawId(explosion, expected_draw_id);

    will_return(__wrap_utilsCheckTimeout, true);
    expect_function_call(__wrap_utilsCheckTimeout);

    will_return(__wrap_graphUnregisterDrawFunction, 0);
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, expected_draw_id);
    expect_function_call(__wrap_graphUnregisterDrawFunction);

    expect_function_call(foo);

    explosionsDestroy();
}

void
testExplosionsDestroyTwoExplosions(void **status)
{
    (void)status;
    int number_explosions = 2;

    for (int i = 0; i < number_explosions; i++)
    {
        explosion_t explosion = registerExplosion(0, 0, ENTITY_SPACESHIP_BULLET, NULL);
        helperUT_explosionSetDrawId(explosion, i);
    }

    /* first explosion visited by explosionsDestroy (id = 1, inserted last via list_add) */
    will_return(__wrap_utilsCheckTimeout, false);
    expect_function_call(__wrap_utilsCheckTimeout);

    /* second explosion visited by explosionsDestroy (id = 0, inserted first via list_add) */
    will_return(__wrap_utilsCheckTimeout, true);
    expect_function_call(__wrap_utilsCheckTimeout);

    will_return(__wrap_graphUnregisterDrawFunction, 0);
    expect_uint_value(__wrap_graphUnregisterDrawFunction, id, 0);
    expect_function_call(__wrap_graphUnregisterDrawFunction);

    explosionsDestroy();
}

void
testExplosionDestroyMoreOneFrame(void **status)
{
    (void)status;

    /* Only EXPLOSION_SPACESHIP has more than one frame */
    registerExplosion(0, 0, ENTITY_SPACESHIP, NULL);

    will_return(__wrap_utilsCheckTimeout, true);
    expect_function_call(__wrap_utilsCheckTimeout);
    expect_function_call(__wrap_graphNextImageToPrint);
    will_return(__wrap_clock_gettime, 0); /* tv_sec */
    will_return(__wrap_clock_gettime, 0); /* tv_nsec */
    expect_function_call(__wrap_clock_gettime);
    will_return(__wrap_utilsCheckTimeout, false);
    expect_function_call(__wrap_utilsCheckTimeout);

    explosionsDestroy();
}

void
testExplosionDestroyMoreOneFrameTimeoutFalse(void **status)
{
    (void)status;

    /* Only EXPLOSION_SPACESHIP has more than one frame */
    registerExplosion(0, 0, ENTITY_SPACESHIP, NULL);

    will_return(__wrap_utilsCheckTimeout, false);
    expect_function_call(__wrap_utilsCheckTimeout);
    will_return(__wrap_utilsCheckTimeout, false);
    expect_function_call(__wrap_utilsCheckTimeout);

    explosionsDestroy();
}

void
testExplosionAllFinishedTrue(void **status)
{
    (void)status;

    assert_true(explosionsAllFinished());
}

void
testExplosionAllFinishedFalse(void **status)
{
    (void)status;

    registerExplosion(0, 0, ENTITY_SPACESHIP_BULLET, NULL);
    assert_false(explosionsAllFinished());
}

void
testExplosionsGetExplosionHeight(void **status)
{
    (void)status;

    for (size_t i = 0; i < sizeof(explosions) / sizeof(explosions[0]); i++)
    {
        assert_uint_equal(expected_explosion_heights[explosions[i]], explosionsGetExplosionHeight(explosions[i]));
    }
}

static void
foo_callback(void)
{
    /* do nothing, dummy callback */
}

static entity_type_t explosions_on_finish_action[] = {ENTITY_ALIEN, ENTITY_UFO, ENTITY_SPACESHIP};

void
testExplosionOnEntityDiedOnFinishAction(void **status)
{
    (void)status;

    for (size_t i = 0; i < sizeof(explosions_on_finish_action) / sizeof(explosions_on_finish_action[0]); i++)
    {
        entity_death_event_t death_data = {.x = 10,
                                           .y = 10,
                                           .width = 20,
                                           .entity_type = explosions_on_finish_action[i],
                                           .on_finish = foo_callback};

        checkExplosionCreate(death_data.entity_type);

        explosionsOnEntityDied(&death_data);

        explosion_t explosion = helperUT_getExplosionFromPoolByType(explosions_on_finish_action[i]);
        sprite_t explosion_sprite = helperUT_getSpriteFromExplosion(explosion);

        assert_uint_equal(death_data.entity_type, helperUT_getEntityTypeFromExplosion(explosion));
        assert_int_equal(death_data.x + death_data.width / 2 - expected_explosion_widths[explosions_on_finish_action[i]] / 2,
                         explosion_sprite.x);
        assert_int_equal(death_data.y, explosion_sprite.y);
        assert_ptr_equal(death_data.on_finish, helperUT_getCallbackFromExplosion(explosion));
    }
}

static entity_type_t explosions_on_finish_null[] = {ENTITY_SPACESHIP_BULLET, ENTITY_ALIEN_BULLET};

void
testExplosionOnEntityDiedOnFinishNull(void **status)
{
    (void)status;

    for (size_t i = 0; i < sizeof(explosions_on_finish_null) / sizeof(explosions_on_finish_null[0]); i++)
    {
        entity_death_event_t death_data = {.x = 10, .y = 10, .entity_type = explosions_on_finish_null[i], .on_finish = NULL};

        checkExplosionCreate(death_data.entity_type);

        explosionsOnEntityDied(&death_data);

        explosion_t explosion = helperUT_getExplosionFromPoolByType(explosions_on_finish_null[i]);
        sprite_t explosion_sprite = helperUT_getSpriteFromExplosion(explosion);

        assert_uint_equal(death_data.entity_type, helperUT_getEntityTypeFromExplosion(explosion));
        assert_int_equal(death_data.x - expected_explosion_widths[explosions_on_finish_null[i]] / 2, explosion_sprite.x);
        assert_int_equal(death_data.y, explosion_sprite.y);
        assert_ptr_equal(death_data.on_finish, helperUT_getCallbackFromExplosion(explosion));
    }
}

void
testExplosionOnEntityDiedNothingToDo(void **status)
{
    (void)status;

    entity_death_event_t death_data = {.entity_type = ENTITY_BUNKER};
    explosionsOnEntityDied(&death_data);

    death_data.entity_type = ENTITY_COUNT;
    explosionsOnEntityDied(&death_data);
}

void
testExplosionsGetStaticFrameEntityReturnNull(void **status)
{
    (void)status;

    sprite_t *returned_sprite = explosionsGetStaticFrame(ENTITY_ALIEN, 0);
    assert_null(returned_sprite);

    returned_sprite = explosionsGetStaticFrame(ENTITY_ALIEN, 0);
    assert_null(returned_sprite);

    returned_sprite = explosionsGetStaticFrame(ENTITY_UFO, 0);
    assert_null(returned_sprite);

    returned_sprite = explosionsGetStaticFrame(ENTITY_BUNKER, 0);
    assert_null(returned_sprite);

    returned_sprite = explosionsGetStaticFrame(ENTITY_SPACESHIP, 0);
    assert_null(returned_sprite);

    returned_sprite = explosionsGetStaticFrame(ENTITY_COUNT, 0);
    assert_null(returned_sprite);
}

void
testExplosionGetStaticFrameSpaceshipBullet(void **status)
{
    (void)status;

    sprite_t *returned_sprite = explosionsGetStaticFrame(ENTITY_SPACESHIP_BULLET, 0);
    assert_int_equal(returned_sprite->width, helperUT_expectedExplosionWidth(ENTITY_SPACESHIP_BULLET));
    assert_int_equal(returned_sprite->height, helperUT_expectedExplosionHeight(ENTITY_SPACESHIP_BULLET));
    assert_ptr_equal(returned_sprite->image, helperUT_expectedExplosionImage(ENTITY_SPACESHIP_BULLET));
}

void
testExplosionGetStaticFrameAlienBullet(void **status)
{
    (void)status;

    sprite_t *returned_sprite = explosionsGetStaticFrame(ENTITY_ALIEN_BULLET, 0);
    assert_int_equal(returned_sprite->width, helperUT_expectedExplosionWidth(ENTITY_ALIEN_BULLET));
    assert_int_equal(returned_sprite->height, helperUT_expectedExplosionHeight(ENTITY_ALIEN_BULLET));
    assert_ptr_equal(returned_sprite->image, helperUT_expectedExplosionImage(ENTITY_ALIEN_BULLET));
}

/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "mocksCollision.h"
#include "collision.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

static size_t expected_alien_index = 0;
static size_t expected_collider_calls = 0;

size_t
mocksCollisionGetExpectedAlienIndex(void)
{
    return expected_alien_index;
}

void
mocksCollisionResetExpectedAlienIndex(void)
{
    expected_alien_index = 0;
}

size_t
mocksCollisionGetExpectedColliderCalls(void)
{
    return expected_collider_calls;
}

void
mocksCollisionResetExpectedColliderCalls(void)
{
    expected_collider_calls = 0;
}

collision_handle_t
__wrap_collisionRegisterCollider(collider_t *collider)
{
    assert_non_null(collider);
    check_expected_ptr(collider);
    function_called();

    collision_handle_t *handle = mock_ptr_type(collision_handle_t *);
    assert_non_null(handle);

    expected_collider_calls++;
    expected_alien_index++;

    return *handle;
}

int
__wrap_collisionUnregisterCollider(collision_handle_t handle)
{
    check_expected_any(handle);
    function_called();
    return (int)mock();
}

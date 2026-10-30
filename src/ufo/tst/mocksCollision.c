/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Manuel Hernández Méndez
 *
 * Authors:
 *   Manuel Hernández Méndez <maherme.dev@gmail.com>
 */

#include "collision.h"
#include <cmocka.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

collision_handle_t
__wrap_collisionRegisterCollider(collider_t *collider)
{
    assert_non_null(collider);
    check_expected_ptr(collider);
    function_called();

    collision_handle_t *handle = mock_ptr_type(collision_handle_t *);
    assert_non_null(handle);

    return *handle;
}

int
__wrap_collisionUnregisterCollider(collision_handle_t handle)
{
    check_expected_any(handle);
    function_called();
    return (int)mock();
}

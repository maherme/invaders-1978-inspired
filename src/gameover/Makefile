#
# SPDX-License-Identifier: MIT
# 
# Copyright (c) 2026 Manuel Hernández Méndez
# 
# Authors:
#   Manuel Hernández Méndez <maherme.dev@gmail.com>
# 
 
include ../../toolchain.mk
include ../common.mk

INCLUDES += -I../fonts/src \
			-I../graphicglut/src \
			-I../graphic/src

LDFLAGS += -Wl,--wrap=graphRegisterDrawFunction \
		   -Wl,--wrap=graphUnregisterDrawFunction \
		   -Wl,--wrap=graphDrawBorder \
		   -Wl,--wrap=graphDrawRectangle \
		   -Wl,--wrap=fontsCreateFontsHandler \
		   -Wl,--wrap=fontsInitLayout \
		   -Wl,--wrap=fontsDraw \
		   -Wl,--wrap=fontsDestroyFontsHandler

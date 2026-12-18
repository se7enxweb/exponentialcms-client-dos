# exponentialcms-client-dos - GNU make, for the DJGPP cross compiler on a development host (or DJGPP on DOS itself).
#
#   make TARGET=dos WATT=/path/to/watt MBEDTLS=/path/to/mbedtls    DOS, 32-bit protected mode, Watt-32, TLS via Mbed TLS
#   make TARGET=dos WATT=/path/to/watt NO_TLS=1                    the same without Mbed TLS: plain http:// only
#   make TARGET=host                                               the POSIX host: the core as strict C89 and its tests
#
# WATT is the Watt-32 tree with inc/ and lib/libwatt.a (scripts/fetch-deps.sh takes DJGPP's build of it); MBEDTLS the
# Mbed TLS source tree, built here with config/exp_mbedtls_config.h. CROSS is the prefix of the DJGPP tools (default
# i586-pc-msdosdjgpp-). Everything is written to build/$(TARGET)/: libexpclient.a, EXPCAT.EXE and EXPREAD.EXE.
#
# SPDX-FileCopyrightText: 2026 7x (se7enx.com), Exponential Foundation and 7x
# SPDX-License-Identifier: MIT OR LGPL-2.1-or-later OR GPL-2.0-or-later

TARGET ?= dos
CROSS ?= i586-pc-msdosdjgpp-
WATT ?=
MBEDTLS ?=
NO_TLS ?=
OUT := build/$(TARGET)

CORE := src/exp_json.c src/exp_client.c src/exp_api.c
WARN := -Wall -Wextra -Wno-unused-parameter -Wdeclaration-after-statement
CFLAGS_BASE := -Iinclude -Isrc $(WARN)

# Every file of Mbed TLS's library/: what config/exp_mbedtls_config.h leaves out compiles to nothing
MBEDTLS_SRC = $(notdir $(wildcard $(MBEDTLS)/library/*.c))

ifeq ($(TARGET),dos)
  CC := $(CROSS)gcc
  AR := $(CROSS)ar
  STRIP := $(CROSS)strip
  # i386 code that runs on any 386 with a 387 (or EMU387.DXE); tuned for the 486 and Pentium
  CPU := -march=i386 -mtune=i486
  CFLAGS := $(CFLAGS_BASE) -O2 $(CPU) -I$(WATT)/inc
  LIBS := -L$(WATT)/lib -lwatt
  NET := src/exp_net_mbedtls.c src/exp_cp437.c
  ifeq ($(WATT),)
    $(error WATT must name the Watt-32 tree (scripts/fetch-deps.sh))
  endif
  ifeq ($(NO_TLS),)
    ifeq ($(wildcard $(MBEDTLS)/include/mbedtls/ssl.h),)
      $(error MBEDTLS must name the Mbed TLS source tree (scripts/fetch-deps.sh), or build with NO_TLS=1)
    endif
    # Mbed TLS without the Watt-32 headers: it has no use for sockets
    TLS_DEFS := -DMBEDTLS_USER_CONFIG_FILE='"exp_mbedtls_config.h"' -Iconfig -I$(MBEDTLS)/include
    MBEDTLS_CFLAGS := -O2 $(CPU) $(TLS_DEFS) -I$(MBEDTLS)/library -w
    CFLAGS += $(TLS_DEFS)
    # exp_seed.c is Mbed TLS's platform glue (entropy, clock): it goes into its library
    TLS_OBJ := $(patsubst %.c,$(OUT)/mbedtls/%.o,$(MBEDTLS_SRC)) $(OUT)/src/exp_seed.o
    TLS_LIB := $(OUT)/libexpmbedtls.a
    LIBS := -lexpmbedtls $(LIBS)
  else
    CFLAGS += -DEXP_NO_TLS
  endif
  PROGRAMS := $(OUT)/EXPCAT.EXE $(OUT)/EXPREAD.EXE
else ifeq ($(TARGET),host)
  CC ?= cc
  AR ?= ar
  CFLAGS := $(CFLAGS_BASE) -O2 -Werror
  NET := tests/stub_net.c src/exp_cp437.c
  PROGRAMS :=
else
  $(error unknown TARGET $(TARGET): dos or host)
endif

OBJ := $(patsubst %.c,$(OUT)/%.o,$(CORE) $(NET))

.PHONY: all clean c89 test
all: $(OUT)/libexpclient.a $(PROGRAMS)
ifeq ($(TARGET),host)
all: c89
endif

$(OUT)/%.o: %.c include/exponential/*.h src/exp_internal.h config/exp_mbedtls_config.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/mbedtls/%.o: $(MBEDTLS)/library/%.c config/exp_mbedtls_config.h
	@mkdir -p $(dir $@)
	$(CC) $(MBEDTLS_CFLAGS) -c $< -o $@

$(OUT)/libexpmbedtls.a: $(TLS_OBJ)
	$(AR) rcs $@ $^

$(OUT)/libexpclient.a: $(OBJ)
	$(AR) rcs $@ $^

$(OUT)/EXPCAT.EXE: examples/cli/expcat.c $(OUT)/libexpclient.a $(TLS_LIB)
	$(CC) $(CFLAGS) $< -o $@ -L$(OUT) -lexpclient $(LIBS)
	$(STRIP) $@

$(OUT)/EXPREAD.EXE: examples/reader/expread.c $(OUT)/libexpclient.a $(TLS_LIB)
	$(CC) $(CFLAGS) $< -o $@ -L$(OUT) -lexpclient $(LIBS)
	$(STRIP) $@

# The portable core, the CP437 table and the CLI as strict C89 (the transports use headers that are not)
c89:
	@mkdir -p $(OUT)
	$(CC) -std=c89 -pedantic-errors $(CFLAGS_BASE) -Werror -fsyntax-only $(CORE) src/exp_cp437.c examples/cli/expcat.c

# The parser, the generated decoders and the CP437 table against tests/fixtures, and the core's HTTP/1.1 against a
# mock server in memory (GET, POST with a JSON body, If-None-Match and 304, problems); host only, no network
test: $(OUT)/libexpclient.a
	$(CC) $(CFLAGS) tests/test_decode.c -o $(OUT)/test_decode -L$(OUT) -lexpclient
	$(OUT)/test_decode
	$(CC) $(CFLAGS) tests/test_cp437.c -o $(OUT)/test_cp437 -L$(OUT) -lexpclient
	$(OUT)/test_cp437
	$(CC) $(CFLAGS) tests/test_http.c $(CORE) -o $(OUT)/test_http
	$(OUT)/test_http

clean:
	rm -rf build

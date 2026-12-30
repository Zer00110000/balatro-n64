ROMNAME := Balatro_N64_v0.4.1
BUILD_DIR := build
SOURCE_DIR := src
include $(N64_INST)/include/n64.mk
N64_CFLAGS += $(EXTRA_CFLAGS)
N64_LDFLAGS += --wrap surface_alloc

.DEFAULT_GOAL := all
all: $(ROMNAME).z64

C_FILES := $(wildcard src/*.c)
OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_FILES))

$(BUILD_DIR)/$(ROMNAME).elf: $(OBJS)
$(BUILD_DIR)/$(ROMNAME).dfs: $(shell find filesystem -type f)
$(ROMNAME).z64: $(BUILD_DIR)/$(ROMNAME).dfs Makefile
$(ROMNAME).z64: N64_ROM_REGIONFREE=true
ifeq ($(LAB),1)
N64_CFLAGS += -DBALATRO_LAB
$(ROMNAME).z64: N64_ROM_TITLE="Balatro LAB 0.4.1"
$(ROMNAME).z64: N64_ROM_SAVETYPE=none
else
$(ROMNAME).z64: N64_ROM_TITLE="Balatro N64 0.4.1"
$(ROMNAME).z64: N64_ROM_SAVETYPE=eeprom16k
endif
$(ROMNAME).z64: N64_ROM_CONTROLLER1=n64

HOST_CC ?= cc

test:
	mkdir -p $(BUILD_DIR)
	$(HOST_CC) -std=c11 -O2 -Wall -Wextra -Werror src/core.c src/market.c tests/core_test.c -o $(BUILD_DIR)/core_test
	$(BUILD_DIR)/core_test
	$(HOST_CC) -std=c11 -O2 -Wall -Wextra -Werror src/animation.c tests/animation_test.c -lm -o $(BUILD_DIR)/animation_test
	$(BUILD_DIR)/animation_test
	$(HOST_CC) -std=c11 -O2 -Wall -Wextra -Werror src/core.c src/market.c tests/progression_test.c -o $(BUILD_DIR)/progression_test
	$(BUILD_DIR)/progression_test
	$(HOST_CC) -std=c11 -O2 -Wall -Wextra -Werror src/core.c src/market.c src/save_format.c tests/save_test.c -o $(BUILD_DIR)/save_test
	$(BUILD_DIR)/save_test
	$(HOST_CC) -Itests/stubs -std=c11 -O2 -Wall -Wextra -Werror src/core.c src/market.c src/save_format.c tests/journal_test.c -o $(BUILD_DIR)/journal_test
	$(BUILD_DIR)/journal_test
	$(HOST_CC) -std=c11 -O2 -Wall -Wextra -Werror src/core.c src/market.c src/save_format.c tests/expansion_test.c -lm -o $(BUILD_DIR)/expansion_test
	$(BUILD_DIR)/expansion_test
	$(HOST_CC) -std=c11 -O2 -Wall -Wextra -Werror src/core.c src/market.c src/save_format.c tests/campaign_test.c -lm -o $(BUILD_DIR)/campaign_test
	$(BUILD_DIR)/campaign_test
	python3 tests/localization_test.py

lab:
	$(MAKE) LAB=1 ROMNAME=Balatro_N64_v0.4.1_LAB BUILD_DIR=build-lab all

test-ui:
	sh tests/host_run.sh

clean:
	rm -rf $(BUILD_DIR) $(ROMNAME).z64 build-lab Balatro_N64_v0.4.1_LAB.z64

.PHONY: all test lab test-ui clean
-include $(wildcard $(BUILD_DIR)/*.d)

TARGET := iphone:clang:latest:15.0
ARCHS := arm64 arm64e

include $(THEOS)/makefiles/common.mk

TOOL_NAME = hydraesp
hydraesp_FILES = $(wildcard src/*.c)
hydraesp_CFLAGS = -Iinclude -Wall -O2 -fomit-frame-pointer
hydraesp_CODESIGN_FLAGS = -Sent.plist

include $(THEOS_MAKE_PATH)/tool.mk

after-all::
	cp "$(THEOS_OBJ_DIR)/$(TOOL_NAME)" ./$(TOOL_NAME)

TARGET := iphone:clang:latest:15.0
ARCHS := arm64 arm64e

THEOS_PACKAGE_SCHEME ?= roothide

include $(THEOS)/makefiles/common.mk

TWEAK_NAME = HydraESP
HydraESP_FILES = $(wildcard src/*.x) $(wildcard src/*.m) $(wildcard src/*.c)
HydraESP_CFLAGS = -fobjc-arc -O2 -Iinclude
HydraESP_FRAMEWORKS = UIKit QuartzCore Foundation

before-package::
	mkdir -p layout/var/mobile/hydraesp
	cp ../backend/hydraesp layout/var/mobile/hydraesp/hydraesp
	cp ../config.ini layout/var/mobile/hydraesp/config.ini

include $(THEOS_MAKE_PATH)/tweak.mk

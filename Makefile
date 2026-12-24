ARCHS = armv7 arm64
TARGET = iphone:clang:9.3:9.0
DEBUG = 0
FINALPACKAGE = 1
PACKAGE_VERSION = $(shell cat VERSION)
THEOS_PLATFORM_DEB_COMPRESSION_TYPE = gzip
PYTHON ?= python3
# Use public SDK frameworks rather than the private WebKit stub in old SDKs.
TARGET_PRIVATE_FRAMEWORK_INCLUDE_PATH = $(ISYSROOT)/System/Library/Frameworks
TARGET_PRIVATE_FRAMEWORK_PATH = $(SYSROOT)/System/Library/Frameworks

include $(THEOS)/makefiles/common.mk

TWEAK_NAME = TweetEnablerPlus
TweetEnablerPlus_FILES = src/TETransportNative.m
TweetEnablerPlus_CFLAGS = -fobjc-arc -O0 -g0 -Wno-unused-function -Wno-unused-variable -DTE_INDEPENDENT_BUILD=1 -DTE_BUILD_VERSION=\"$(PACKAGE_VERSION)\"
TweetEnablerPlus_FRAMEWORKS = Foundation Security CFNetwork UIKit WebKit QuartzCore CoreGraphics CoreText
TweetEnablerPlus_LIBRARIES = substrate
TweetEnablerPlus_INSTALL_PATH = /Library/MobileSubstrate/DynamicLibraries

include $(THEOS_MAKE_PATH)/tweak.mk

# Twitter for iOS 5.0.x (iOS 5-8, armv7): separate module, see src/legacy5.
SUBPROJECTS = src/legacy5
include $(THEOS_MAKE_PATH)/aggregate.mk

before-all::
	$(PYTHON) scripts/build-stamp.py begin build/standalone

after-all::
	mkdir -p build/standalone
	cp "$(THEOS_OBJ_DIR)/TweetEnablerPlus.dylib" build/standalone/TETransportFix.dylib
	cp "$(THEOS_OBJ_DIR)/TweetEnablerPlusLegacy.dylib" build/standalone/TweetEnablerPlusLegacy.dylib
	$(PYTHON) scripts/build-stamp.py finish build/standalone

before-package::
	$(FAKEROOT) $(PYTHON) scripts/theos-package.py stage "$(THEOS_STAGING_DIR)"

after-package::
	$(PYTHON) scripts/theos-package.py manifest "$(__THEOS_LAST_PACKAGE_FILENAME)"

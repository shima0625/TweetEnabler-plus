# Twitter for iOS 5.0.x module: 32-bit only (5.0.x has no arm64 slice),
# iOS 5.0 minimum. Built as a Theos subproject of the top-level Makefile.
ARCHS = armv7
TARGET = iphone:clang:9.3:5.0
DEBUG = 0
FINALPACKAGE = 1
PACKAGE_VERSION ?= $(shell cat ../../VERSION)
TARGET_PRIVATE_FRAMEWORK_INCLUDE_PATH = $(ISYSROOT)/System/Library/Frameworks
TARGET_PRIVATE_FRAMEWORK_PATH = $(SYSROOT)/System/Library/Frameworks

include $(THEOS)/makefiles/common.mk

TWEAK_NAME = TweetEnablerPlusLegacy
TweetEnablerPlusLegacy_FILES = TE5Main.m T5Foundation.m T5Accounts.m
T5Accounts.m_CFLAGS = -fno-objc-arc
TweetEnablerPlusLegacy_CFLAGS = -fobjc-arc -fno-modules -O0 -g0 -include T5Prefix.h -Wno-unused-function -Wno-unused-variable -Wno-unguarded-availability -Wno-unguarded-availability-new -DTE_INDEPENDENT_BUILD=1 -DTE_BUILD_VERSION=\"$(PACKAGE_VERSION)\"
TweetEnablerPlusLegacy_FRAMEWORKS = Foundation Security CFNetwork CoreText CoreGraphics
# The iOS 9 SDK puts NSURLConnection/NSURLProtocol/NSHTTPURLResponse in
# CFNetwork; on iOS 5-8 they live in Foundation. Flat namespace lets dyld
# bind them from whichever loaded image exports them.
TweetEnablerPlusLegacy_LDFLAGS = -Wl,-flat_namespace
TweetEnablerPlusLegacy_INSTALL_PATH = /Library/MobileSubstrate/DynamicLibraries

include $(THEOS_MAKE_PATH)/tweak.mk

# cross-platform C/C++ makefile for Write
# - platform-specific, project-independent stuff is in shared fragments in ../ulib/make (unix.mk, msvc.mk,
#  ios.mk, mac.mk, wasm.mk; see shared.mk); Android uses ndk-build instead
# - generates files in ./build/Release (default) or ./build/Debug (with DEBUG=1 passed to make)
# useful ref: https://www.gnu.org/software/make/manual/html_node/Quick-Reference.html

ifeq ($(OS),Windows_NT)
  PLATFORM = windows
else ifneq ($(MACOS),)
  # pass MACOS=1 to make to force macOS build (instead of default of iOS on mac)
  PLATFORM = mac
else ifneq ($(XPC_FLAGS)$(IOS),)
  # XPC_FLAGS seems to be defined on macOS; pass IOS=1 to cross build on Linux - see ulib/make/ios.mk
  PLATFORM = ios
else ifneq ($(BUILD_SHARED_LIBRARY),)
  PLATFORM = android
else ifneq ($(EMSDK),)
  PLATFORM = wasm
else
  PLATFORM = linux
endif

# build dir for each platform (Windows and Linux use default build/Debug, build/Release)
ifeq ($(PLATFORM),mac)
  DEBUG ?= 0
  BUILDDIR ?= build/Mac$(if $(filter 0,$(DEBUG)),Release,Debug)
else ifeq ($(PLATFORM),ios)
  # iOS builds are debug builds by default; Linux cross build is kept separate from native build w/ Ios prefix
  DEBUG ?= 1
  BUILDDIR ?= build/$(if $(filter Darwin,$(shell uname -s)),,Ios)$(if $(filter-out 0,$(SIM)),Sim)$(if $(filter-out 0,$(IAP)),IAP)$(if $(filter 0,$(DEBUG)),Release,Debug)
else ifeq ($(PLATFORM),wasm)
  DEBUG ?= 0
  BUILDDIR ?= build/Em$(if $(filter 0,$(DEBUG)),Release,Debug)
endif

# if source contains ../ paths, this should be the <current> directory; if ../../, <parent>/<current>; etc.
# - this ensures object files remain under build directory
TOPDIR = syncscribble
EXCEPTIONS = 0
WARN_FLAGS = -Wshadow -Wno-unused-parameter -Wno-unused-function -Wno-unused

# version from git tags (GIT_REV, GIT_DESCRIBE, VERSION_CODE, APP_VERSION, ...; see ulib/make/version.mk): version
#  codes 1 - 24 were set by hand (last: 3.0.24), so releases (v* tags) count from 24; keep in sync w/ android/gww
VERSION_CODE_BASE = 24

# ndk-build's my-dir (LOCAL_PATH below) needs this Makefile to be the last one read (version.mk is included there
#  after my-dir)
ifneq ($(PLATFORM),android)
  include ../ulib/make/shared.mk
  include ../ulib/make/version.mk
endif

TARGET = Write
# build application.cpp first since that contains impl. for single header libraries
SOURCES = \
  application.cpp \
  resources.cpp \
  basics.cpp \
  strokebuilder.cpp \
  element.cpp \
  page.cpp \
  syncundo.cpp \
  selection.cpp \
  document.cpp \
  scribblemode.cpp \
  scribbleinput.cpp \
  scribbleview.cpp \
  bookmarkview.cpp \
  clippingview.cpp \
  scribblearea.cpp \
  scribbledoc.cpp \
  scribblewidget.cpp \
  scribbleconfig.cpp \
  scribblesync.cpp \
  swbserver.cpp \
  documentlist.cpp \
  rulingdialog.cpp \
  configdialog.cpp \
  linkdialog.cpp \
  pentoolbar.cpp \
  syncdialog.cpp \
  touchwidgets.cpp \
  mainwindow.cpp \
  scribbleapp.cpp

SOURCES += \
  ../ugui/svggui.cpp \
  ../ugui/widgets.cpp \
  ../ugui/textedit.cpp \
  ../ugui/colorwidgets.cpp \
  ../ugui/platforms/http_unet.cpp

SOURCES += \
  ../usvg/geom.cpp \
  ../usvg/image.cpp \
  ../usvg/path2d.cpp \
  ../usvg/painter.cpp \
  ../usvg/svgnode.cpp \
  ../usvg/svgstyleparser.cpp \
  ../usvg/svgparser.cpp \
  ../usvg/svgpainter.cpp \
  ../usvg/svgwriter.cpp \
  ../usvg/pdfwriter.cpp \
  ../usvg/cssparser.cpp \
  ../nanovgXC/src/nanovg.c \
  ../pugixml/src/pugixml.cpp

# image I/O; stb_image and stb_image_write are included inline in uvg/image.cpp
SOURCES += \
  ../miniz/miniz.c \
  ../miniz/miniz_tdef.c \
  ../miniz/miniz_tinfl.c

# -I and -isystem include paths
INC = . .. ../nanovgXC/src ../nanovgXC/glad
INCSYS = ../pugixml/src ../stb

# defines for pugixml config instead of forking whole repo; use external STB libs in nanovg
DEFS = PUGIXML_NO_XPATH PUGIXML_NO_EXCEPTIONS
# git rev is only passed to the source that uses it (see end of file)
REV_DEFS = SCRIBBLE_REV_NUMBER="$(GIT_REV)"

# release packages (PACKAGE_BUILD, see ulib/make/shared.mk): no UI automation, and source w/ version info is
#  always rebuilt (FORCE), which also forces relink, so an executable from a dev build (w/ automation, or w/ old
#  git rev) is never packaged
ifneq ($(PACKAGE_BUILD),)
  AUTOMATION = 0
endif
# UI automation (`Write --automation`, see automation.cpp): desktop dev builds and iOS debug builds (pass
#  AUTOMATION=0 to exclude; see iOS section); always included in WriteTest
AUTOMATION ?= 1
AUTOMATION_SOURCES = ../ugui/uidriver.cpp automation.cpp
# fails if packaged executable includes UI automation (string from automation.cpp)
PACKAGE_CHECK = if grep -q "UI automation: reading commands" $(TGT); then echo "error: $(TGT) includes UI automation"; exit 1; fi


ifeq ($(PLATFORM),windows)

# platform layer: ugui/platforms/winmain.cpp; Wintab (Wacom helper code) in windows/
SOURCES += \
  windows/winhelper.cpp \
  windows/wintab/Utils.c \
  ../ugui/platforms/winmain.cpp \
  ../nanovgXC/glad/glad.c
ifneq ($(AUTOMATION), 0)
  SOURCES += $(AUTOMATION_SOURCES)
endif

RESOURCES = windows/resources.rc
RCFLAGS = /DVERSIONSTR=\"$(GIT_DESCRIBE)\" /DVERSIONCSV="$(VERSION_CSV)"
DEFS += SVGGUI_NO_SDL SCRIBBLE_TEST_PATH="\"$(CURDIR)/../scribbletest\""
DEFS += _USE_MATH_DEFINES UNICODE NOMINMAX FONS_WPATH

# only dependencies under this path will be tracked in .d files; note [\\] must be used for "\"
# ensure that no paths containing spaces are included
FWDSLASH := /
BACKSLASH_ESC := [\\]
DEPENDBASE ?= $(subst $(FWDSLASH),$(BACKSLASH_ESC),$(abspath ..))

# ws2_32 for sockets; shell32 for ShellExecute, CommandLineToArgvW, drag and drop; imm32 for IME
LIBS = \
  ws2_32.lib \
  shell32.lib \
  user32.lib \
  gdi32.lib \
  opengl32.lib \
  imm32.lib

FORCECPP = ../layout/layout.obj

# distribution package
MSIFILE = write-$(GIT_REV).msi
ZIPFILE = write-$(GIT_REV).zip
ZIPDIR = Write
DISTRES = \
  ..\scribbleres\fonts\Roboto-Regular.ttf \
  ..\scribbleres\fonts\DroidSansFallback.ttf \
  ..\scribbleres\Intro.svg
# installer
WXS = windows\InstallWrite.wxs

include ../ulib/make/msvc.mk

else ifeq ($(PLATFORM),mac)

APPDIR = Write.app
SOURCES += macos/macoshelper.m ../nanovgXC/glad/glad.c
ifneq ($(AUTOMATION), 0)
  SOURCES += $(AUTOMATION_SOURCES)
endif
INCSYS += ../SDL/include
DEFS += SCRIBBLE_TEST_PATH='"$(CURDIR)/../scribbletest"'
LIBS = ../SDL/MacRelease/libSDL2.a -liconv
FRAMEWORKS = CoreServices CoreGraphics IOKit Metal OpenGL AppKit CoreVideo Carbon
#AudioToolbox CoreAudio ForceFeedback
# copied to root of app bundle
INFOPLIST = macos/Info.plist
# copied to Resources/ in app bundle
DISTRES = \
  ../scribbleres/macos/write.icns \
  ../scribbleres/fonts/SanFranciscoDisplay-Regular.otf \
  ../scribbleres/fonts/DroidSansFallback.ttf \
  ../scribbleres/Intro.svg
# copied to root of dmg
DMGRES = ../scribbleres/macos/Readme.txt

include ../ulib/make/mac.mk

else ifeq ($(PLATFORM),ios)

# platform layer: ugui/platforms/iosApp.mm (app's main() and UIApplication delegate)
SOURCES += ios/ioshelper.m ../ugui/platforms/iosApp.mm
DEFS += SVGGUI_NO_SDL GLES_SILENCE_DEPRECATION
XIB = ios/LaunchView.xib
# app store now requires app icon be in an asset catalog
XCASSETS = ../scribbleres/Assets.xcassets
IOSRES = \
  ../scribbleres/fonts/SanFranciscoDisplay-Regular.otf \
  ../scribbleres/fonts/DroidSansFallback.ttf \
  ../scribbleres/Intro.svg
# Linux cross build (no actool): ios/actool/ (write3, from XCASSETS) and ios/actool-iap/ (write3a, from
#  ../xcode/WriteIAP/Write/Assets.xcassets - different icon color) have the output of Xcode 16.2 actool
#  (Assets.car and loose icon PNGs; CFBundleIcons in ios/Info.plist matches its partial.plist) - regenerate on
#  macOS when the icon changes: xcrun actool --app-icon AppIcon --compress-pngs --development-region en --target-device iphone
#   --target-device ipad --minimum-deployment-target 15.0 --platform iphoneos
#   --product-type com.apple.product-type.application --output-partial-info-plist <out>/partial.plist
#   --compile <out> ../scribbleres/Assets.xcassets
ifneq ($(shell uname -s),Darwin)
  IOSRES += $(ACTOOLDIR)/Assets.car $(ACTOOLDIR)/AppIcon60x60@2x.png $(ACTOOLDIR)/AppIcon76x76@2x~ipad.png
endif
INFOPLIST = ios/Info.plist
# version: keep in sync w/ MARKETING_VERSION in Xcode project
PLISTENV = CURRENT_PROJECT_VERSION=$(VERSION_CODE) MARKETING_VERSION=1.6.2

# Xcode generated provisioning profile for free account is per-app and expires every 7 days; w/ paid account, 1-year profile w/ all apps (com.styluslabs.*) can be generated
# For signing, we expect a valid .xcent file - the value for com.apple.developer.team-identifier can be found under the "Organizational Unit" field in "Get Info" for the iPhone Developer certificate in the Keychain Access app
# run `security find-identity -v -p codesigning` to get argument for codesign --sign

# macOS (Xcode toolchain) signing; Linux cross build signs w/ zsign using ~/ios-sdk/signing/signing.mk (see
#  ulib/make/ios.mk) and builds the App Store ipa w/ `make IOS=1 DEBUG=0 appstore`
ifeq ($(shell uname -s),Darwin)
DIST ?= 0
ifeq ($(DIST), 0)
  APPDIR = Write.app
  PROVISIONING_PROFILE = /Users/mwhite/Documents/mwhite_iOS_Dev_2024.mobileprovision
  XCENT = ios/Dev.app.xcent
  CODESIGN = /usr/bin/codesign --force --sign 9E6635D070FC516CD66467812DDFA3CFDD010E3D --timestamp=none
else
  ifneq ($(DEBUG), 0)
    $(error DIST build requires DEBUG=0)
  endif
  APPDIR = Payload/Write.app
  ifeq ("$(DIST)", "appstore")
    PROVISIONING_PROFILE = /Users/mwhite/Documents/Stylus_Labs_App_Store_2024.mobileprovision
    XCENT = ios/AppStore.app.xcent
  else
    PROVISIONING_PROFILE = /Users/mwhite/Documents/Stylus_Labs_AdHoc_2020.mobileprovision
    XCENT = ios/AdHoc.app.xcent
  endif
  CODESIGN = /usr/bin/codesign --force --sign 55648202533A2234B7ED12254A2C271BC52ACED187E0 --timestamp=none
endif
else
  APPDIR = Write.app
  XCENT = ios/Dev.app.xcent
endif

FRAMEWORKS = Foundation UIKit CoreGraphics OpenGLES QuartzCore StoreKit

# UI automation over TCP port 5555 (`iproxy 5555 5555` on dev machine; see application.cpp): debug builds, or
#  release builds w/ AUTOMATION=1 on command line; `appstore` target refuses an exe w/ automation (PACKAGE_CHECK)
ifneq ($(if $(filter command line,$(origin AUTOMATION)),$(AUTOMATION),$(if $(filter 0,$(DEBUG)),0,$(AUTOMATION))),0)
  SOURCES += $(AUTOMATION_SOURCES)
endif

IAP ?= 0
ifneq ($(IAP), 0)
  DEFS += SCRIBBLE_IAP
  IOS_BUNDLE_ID = com.styluslabs.write3a
  ACTOOLDIR = ios/actool-iap
  XCENT = ios/IAPDev.app.xcent
  # TODO: App Store entitlements and profile for write3a
else
  IOS_BUNDLE_ID = com.styluslabs.write3
  ACTOOLDIR = ios/actool
  XCENT_DIST = ios/AppStore.app.xcent
endif

include ../ulib/make/ios.mk

else ifeq ($(PLATFORM),android)
# ./start_gradle assembleRelease && cp app/build/outputs/apk/release/app-release.apk . && ./resignapk.sh app-release.apk ~/styluslabs.keystore && mv signed_app-release.apk write300.apk

LOCAL_PATH := $(call my-dir)
include $(LOCAL_PATH)/../ulib/make/version.mk
include $(CLEAR_VARS)

# platform layer: ugui/platforms/androidApp.cpp + ugui/platforms/android/ (Java)
SOURCES += android/androidhelper.cpp ../ugui/platforms/androidApp.cpp
DEFS += SVGGUI_NO_SDL $(REV_DEFS)

# loaded by com.styluslabs.writeqt.MainActivity
LOCAL_MODULE := main

ALL_INC := $(INC) $(INCSYS)
LOCAL_C_INCLUDES := $(addprefix $(LOCAL_PATH)/, $(ALL_INC))

LOCAL_CFLAGS := $(addprefix -D, $(DEFS))
LOCAL_CPPFLAGS := -std=c++14 -Wno-unused -Wno-error=format-security

LOCAL_SRC_FILES := $(addprefix $(LOCAL_PATH)/, $(SOURCES))
# libandroid needed for ANativeWindow_* fns
LOCAL_LDLIBS := -lGLESv3 -lEGL -llog -ljnigraphics -landroid

include $(BUILD_SHARED_LIBRARY)

else ifeq ($(PLATFORM),wasm)

# platform layer: ugui/platforms/wasmmain.cpp (requires JSPI); HTTP via fetch(); SW rendering only
# - `source ~/emsdk/emsdk_env.sh` then `make` builds build/EmRelease/Write.html (+ .js, .wasm); serve w/ any web
#  server, e.g. `python3 -m http.server -d build/EmRelease`, and open /Write.html
SOURCES += \
  ../ugui/platforms/wasmmain.cpp \
  ../ugui/platforms/http_fetch.cpp
DEFS += SVGGUI_NO_SDL PLATFORM_HTTP_BACKEND
# JSPI: main() (and anything called from it) can suspend while awaiting a JS Promise - see wasmmain.cpp
LDFLAGS += -sJSPI -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1MB -sEXPORTED_FUNCTIONS=_main,_malloc,_free
LDFLAGS += -sEXPORTED_RUNTIME_METHODS=HEAPU8,UTF8ToString,stringToNewUTF8
LDFLAGS += --shell-file ../ugui/platforms/wasmshell.html
# files in /app (appDir) in Emscripten's in-memory FS
EMBED_FILES = \
  ../scribbleres/fonts/Roboto-Regular.ttf@/app/Roboto-Regular.ttf \
  ../scribbleres/Intro.svg@/app/Intro.svg

include ../ulib/make/wasm.mk

else
# Linux

SOURCES += ../nanovgXC/glad/glad.c
# HTTP(S) client: libcurl (loaded at runtime, so not a hard dependency); http_unet.cpp (plain HTTP) is fallback
SOURCES += ../ugui/platforms/http_curl.cpp
DEFS += HTTP_CURL_DLOPEN PLATFORM_HTTP_BACKEND
# platform layer (provides main()) - only linked into Write, not WriteTest
MAIN_SOURCES = ../ugui/platforms/linuxmain.cpp
ifneq ($(AUTOMATION), 0)
  MAIN_SOURCES += $(AUTOMATION_SOURCES)
endif
SOURCES += $(MAIN_SOURCES)
# `make test` builds and runs WriteTest, which runs tests using a headless platform layer
TEST_TARGET = WriteTest
TEST_SOURCES = \
  ../scribbletest/scribbletest.cpp \
  ../scribbletest/imagecompare.cpp \
  ../scribbletest/doccompare.cpp \
  ../scribbletest/headless.cpp \
  ../scribbletest/redrawcheck.cpp \
  ../scribbletest/swbservertest.cpp \
  ../scribbletest/filetest.cpp \
  ../scribbletest/textedittest.cpp \
  ../scribbletest/strokebuildertest.cpp \
  ../scribbletest/svgtest.cpp \
  ../scribbletest/testmain.cpp \
  $(AUTOMATION_SOURCES)
TEST_LIBS = -lEGL
# `make redrawcheck` builds WriteRedrawCheck: Write w/ redraw check (compares each partial SW redraw to a full
#  redraw - see scribbletest/redrawcheck.cpp)
REDRAWCHECK_TARGET = WriteRedrawCheck
REDRAWCHECK_SOURCES = \
  ../scribbletest/redrawcheckmain.cpp \
  ../scribbletest/redrawcheck.cpp \
  ../scribbletest/imagecompare.cpp
DEFS += SVGGUI_NO_SDL SCRIBBLE_TEST_PATH='"$(CURDIR)/../scribbletest"'
# test and redrawcheck executables: objects built by unix.mk (EXTRA_SOURCES), rules below
EXTRA_SOURCES = $(TEST_SOURCES) $(REDRAWCHECK_SOURCES)
EXTRA_TGTS = $(TEST_TGT) $(REDRAWCHECK_TGT)
# ASan and UBSan by default for debug build
ifneq ($(DEBUG), 0)
  ASAN ?= 1
  UBSAN ?= 1
endif
#~ USE_SYSTEM_SDL ?= 0
#~ ifneq ($(USE_SYSTEM_SDL),0)
#~   # Linux - pass `USE_SYSTEM_SDL=1` to use the system SDL2 (via pkg-config Makefile.unix)
#~   PKGS += sdl2
#~ else
#~   # Linux - uses SDL 2.0.10 (branch write-linux); see scribbleres/SDL-Makefile.unix
#~   INCSYS += ../SDL/Release/include
#~   #INCFILES = ../scribbleres/force_link_glibc_2.14.h  -- doesn't work anymore, build in chroot instead
#~   ifneq ($(DEBUG), 0)
#~     LIBS = ../SDL/Debug/libSDL2d.a
#~   else
#~     # use $(BUILDDIR) to support Release and LinuxRel
#~     LIBS = ../SDL/$(BUILDDIR)/libSDL2.a
#~   endif
#~ endif

# must use this instead of just -lpthread so the defines needed by force_glibc.h are created
CFLAGS += -pthread
# X11 and Xi needed for linuxtablet.c
LIBS += -pthread -ldl -lX11 -lXi -lXext -lXcursor -lXrandr -lOpenGL -lGLX

# distribution package
TGZ = write-$(GIT_DESCRIBE).tar.gz
TGZ_FOLDER = Write
DISTRES = \
  ../scribbleres/fonts/Roboto-Regular.ttf \
  ../scribbleres/fonts/DroidSansFallback.ttf \
  ../scribbleres/Intro.svg \
  ../scribbleres/linux/Write.desktop \
  ../scribbleres/linux/Write144x144.png \
  ../scribbleres/linux/setup.sh \
  ../scribbleres/linux/INSTALL

include ../ulib/make/unix.mk

# WriteTest: app objects w/o platform layer (MAIN_SOURCES) + TEST_SOURCES
COMMON_OBJ = $(filter-out $(patsubst %,$(OBJDIR)/%.o,$(basename $(MAIN_SOURCES))),$(OBJ))
TEST_OBJ = $(patsubst %,$(OBJDIR)/%.o,$(basename $(TEST_SOURCES)))
REDRAWCHECK_OBJ = $(patsubst %,$(OBJDIR)/%.o,$(basename $(REDRAWCHECK_SOURCES)))
TEST_TGT = $(BUILDDIR)/$(TEST_TARGET)
REDRAWCHECK_TGT = $(BUILDDIR)/$(REDRAWCHECK_TARGET)

.PHONY: tgz test test_build redrawcheck

$(TEST_TGT): $(COMMON_OBJ) $(TEST_OBJ)
	$(LD) -o $@ $^ $(LDFLAGS) $(LIBS) $(TEST_LIBS)

test_build: $(TEST_TGT)

test: $(TEST_TGT)
	$(TEST_TGT)

$(REDRAWCHECK_TGT): $(OBJ) $(REDRAWCHECK_OBJ)
	$(LD) -o $@ $^ $(LDFLAGS) $(LIBS)

redrawcheck: $(REDRAWCHECK_TGT)

# release package: build real_tgz in chroot (old glibc for compatibility)
tgz:
	sudo mount --bind $${HOME}/styluslabs $${HOME}/build-chroot$${HOME}/styluslabs/
	sudo chroot --userspec=$${USER}:$${USER} $${HOME}/build-chroot/ /bin/bash -c "cd $${HOME}/styluslabs/syncscribble && make DEBUG=0 BUILDDIR=build/LinuxRel real_tgz"
	sudo umount $${HOME}/build-chroot$${HOME}/styluslabs

# chroot build enviroment for Linux releases (.symver trick is no longer viable):

# - jessie g++ doesn't support c++14, use next release (stretch) - see https://wiki.debian.org/DebianReleases
# chroot setup:
# sudo debootstrap --variant=buildd bullseye build-chroot http://deb.debian.org/debian/
# sudo chroot build-chroot/ /bin/bash
# apt-get install --no-install-recommends git mercurial libx11-dev libxcb1-dev libudev-dev libdbus-1-dev libibus-1.0-dev libxcursor-dev libxinerama-dev libxi-dev libxrandr-dev libxss-dev libxxf86vm-dev libgl1-mesa-dev libegl1-mesa-dev
# mkdir -p /home/mwhite/styluslabs
# apt-get clean
# rm -r /usr/share/locale/*
# rm -r /usr/share/doc/*

endif

# Android (ndk-build) sets these defines globally instead
ifneq ($(PLATFORM),android)
$(OBJDIR)/scribbleapp.$(OBJEXT): DEFS += $(REV_DEFS)
ifneq ($(PACKAGE_BUILD),)
$(OBJDIR)/scribbleapp.$(OBJEXT): FORCE
endif
.PHONY: FORCE
FORCE:
endif

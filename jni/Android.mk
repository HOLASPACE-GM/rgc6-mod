LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE    := il3cpp
LOCAL_SRC_FILES := menu.cpp
LOCAL_LDLIBS    := -llog -ldl
LOCAL_CPPFLAGS  := -std=c++17 -O1 -w -fno-rtti -fno-exceptions -DANDROID -D_BIONIC_ -Wno-builtin-requires-header
LOCAL_C_INCLUDES := $(SYSROOT)/usr/include
include $(BUILD_SHARED_LIBRARY)

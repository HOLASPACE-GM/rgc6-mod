LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE    := il3cpp
LOCAL_SRC_FILES := menu.cpp
LOCAL_LDLIBS    := -llog -ldl -landroid
LOCAL_CPPFLAGS  := -std=c++17 -O2 -fvisibility=hidden \
                   -fno-rtti -fno-exceptions \
                   -DANDROID -DNDEBUG -w
LOCAL_ARM_MODE  := arm
include $(BUILD_SHARED_LIBRARY)

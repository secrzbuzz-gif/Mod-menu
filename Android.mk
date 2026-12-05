LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := plsmod
LOCAL_SRC_FILES := main.cpp And64InlineHook.cpp
LOCAL_LDLIBS := -llog
LOCAL_CFLAGS := -w -include stdint.h -include stdlib.h -include string.h
LOCAL_CPPFLAGS := -std=c++17 -fno-rtti -fno-exceptions
include $(BUILD_SHARED_LIBRARY)

LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

# Nombre de la lib: genera libMigue12HD.so (el .smali carga "Migue12HD", ver README del proyecto)
LOCAL_MODULE := Migue12HD

# Solo lo necesario: el arreglo + el framework de hooks
LOCAL_SRC_FILES := Migue12HDCamelFix.cpp MemUtils.cpp And64InlineHook.cpp

LOCAL_C_INCLUDES := $(LOCAL_PATH)
LOCAL_CFLAGS := -O2 -Wno-format-security
LOCAL_LDLIBS := -llog -ldl

include $(BUILD_SHARED_LIBRARY)

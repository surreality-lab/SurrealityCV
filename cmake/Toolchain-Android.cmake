# Toolchain wrapper for Meta Quest builds. Defers to the NDK's own toolchain
# but pins the ABI / platform / STL we want for Quest 3/3S.

if (NOT DEFINED ANDROID_NDK)
    if (DEFINED ENV{ANDROID_NDK_HOME})
        set(ANDROID_NDK $ENV{ANDROID_NDK_HOME})
    elseif (DEFINED ENV{ANDROID_NDK_ROOT})
        set(ANDROID_NDK $ENV{ANDROID_NDK_ROOT})
    else()
        message(FATAL_ERROR
            "Android NDK not found. Set -DANDROID_NDK=... or the "
            "ANDROID_NDK_HOME / ANDROID_NDK_ROOT environment variable.")
    endif()
endif()

set(ANDROID_ABI "arm64-v8a" CACHE STRING "Android ABI")
# Quest 3 / 3S ship Android 12L+. Camera2 NDK + OpenXR are well-supported on 29+.
set(ANDROID_PLATFORM "android-29" CACHE STRING "Android API level")
set(ANDROID_STL "c++_shared" CACHE STRING "Android STL")

include("${ANDROID_NDK}/build/cmake/android.toolchain.cmake")

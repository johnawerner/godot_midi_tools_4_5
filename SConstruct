#!/usr/bin/env python
import os
import sys

env = SConscript("godot-cpp/SConstruct")

# For reference:
# - CCFLAGS are compilation flags shared between C and C++
# - CFLAGS are for C-specific compilation flags
# - CXXFLAGS are for C++-specific compilation flags
# - CPPFLAGS are for pre-processor flags
# - CPPDEFINES are for pre-processor defines
# - LINKFLAGS are for linking flags

# tweak this if you want to use different folders, or more folders, to store your source code in.
env.Append(CPPPATH=["src/","fluidsynth/include/","rtmidi/"])
env.Append(LIBPATH=["fluidsynth/lib/"])
env.Append(LIBS=["fluidsynth"])
sources = Glob("src/*.cpp","rtmidi/*.cpp")

if env["platform"] == "macos":
    env.Append(CPPDEFINES=["__MACOSX_CORE__", "__UNIX_JACK__"])
#    env.Append(LIBS=["jack", "CoreMIDI", "CoreAudio", "CoreFoundation"])
    library = env.SharedLibrary(
        "bin/libmiditools.{}.{}.framework/libmiditools.{}.{}".format(
            env["platform"], env["target"], env["platform"], env["target"]
        ),
        source=sources,
    )
else:
    if env["platform"] == "linux":
        env.Append(CPPDEFINES=["__LINUX_ALSA__", "__UNIX_JACK__"])
#        env.Append(LIBS=["jack", "asound", "pthread"])
    else:
        env.Append(CPPDEFINES=["__WINDOWS_MM__"])
#        env.Append(LIBS=["winmm", "multithreaded"])

    library = env.SharedLibrary(
        "bin/libmiditools{}{}".format(env["suffix"], env["SHLIBSUFFIX"]),
        source=sources,
    )

Default(library)

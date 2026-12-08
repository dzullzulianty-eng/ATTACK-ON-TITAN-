# Architecture — Stage 1

```text
Android Activity (Kotlin)
        |
        v
NativeBridge (Java / JNI)
        |
        v
libaot_engine.so (C++20 shared library)
        |
        v
AOT native core foundation (static library)
```

## Current implementation

- `MainActivity`: displays the project and honest implementation status.
- `NativeBridge`: static Java JNI declarations; native library is loaded by Android.
- `NativeBridge.cpp`: exports the JNI entry points.
- `Engine`: exposes native engine identification and implementation status.
- `CMakeLists.txt`: builds the Android shared library and a separate host smoke-test executable.

## Not implemented yet

No PS Vita CPU instruction interpreter, JIT, memory map, kernel, module loader, filesystem emulation, GPU command processor, shader translation, audio emulation, or game executable loader exists in Stage 1. These are separate engineering milestones and must be implemented and tested before claiming game compatibility.

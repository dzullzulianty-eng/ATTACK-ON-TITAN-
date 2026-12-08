# Architecture — Stage 2

```text
Android Activity (Kotlin)
        |
        | Storage Access Framework: user-selected extracted game folder
        | reads only sce_sys/param.sfo + first 32 bytes of eboot.bin
        v
NativeBridge (Java / JNI)
        | bounded byte arrays
        v
libaot_engine.so (C++20 shared library)
        |
        +--> Engine status
        |
        +--> AOT Game Loader
                 |
                 +--> bounded PARAM.SFO parser
                 +--> AOT Title ID allowlist
                 +--> SELF / ARM ELF32 header recognition
```

## Implemented

- `MainActivity`: landscape inspector screen and Android folder picker.
- `NativeBridge`: JNI entry points for engine status and game file inspection.
- `GameLoader`: bounded parser for PSF/PARAM.SFO metadata and executable-header recognition.
- AOT Title ID allowlist for five identified regional releases.
- Host-side synthetic tests for valid metadata, region identity, malformed files, and executable header types.

## Deliberately not implemented

The loader does not parse a ZIP/VPK or retail PKG archive, decrypt files, authenticate SELF signatures, load executable sections, resolve NIDs, create a Vita process, or execute the game. It only checks metadata and a small executable header prefix.

No PS Vita CPU interpreter/JIT, memory map, kernel, module loader, GPU command processor, shader translator, or audio emulation exists yet. Those are subsequent engineering milestones.

# Stage 4A — Device test guide

## What this build can and cannot do

This build can select one extracted PS Vita game folder, remember the folder across app restarts, inspect limited metadata/header information, and share a diagnostic report.

It cannot boot or play Attack on Titan yet. A successful inspection means that the supported Title ID and expected header prefix were recognized; it is not proof that the executable can be decrypted, loaded, or run.

## Prepare the folder

Extract your legally obtained VPK with a file manager. Select the application root that contains both:

    <game-root>/
    ├── eboot.bin
    └── sce_sys/
        └── param.sfo

Do not select the parent directory containing several games, the sce_sys directory alone, or eboot.bin itself.

On Android 11 and later, the system picker may block selecting certain storage roots, including the Download root and Android/data or Android/obb. Put the extracted game under a normal child directory such as a named folder beneath Documents or Download, then select that game folder itself.

## Get the debug APK

After the Stage 4A commit is pushed, open the repository's **Actions** tab and select **Android debug APK**. The workflow first runs the native CMake test suite and then assembles the Android debug APK. When the run completes successfully, download the artifact named aot-freedom-debug-apk and install the APK on the target ARM64 Android phone. If no artifact is present, inspect the failed job logs; do not assume a successful build.

## Main test flow

1. Install and open AOT Freedom.
2. Scroll to GAME LIBRARY — TESTABLE FOLDER.
3. Press ADD / CHANGE GAME FOLDER.
4. In the Android system picker, select the extracted game root.
5. Wait for inspection. A recognized game displays AOT GAME CONTENT VALIDATED, Title ID, region, app version, and executable header type.
6. Force-stop the app, then launch it again.
7. Confirm the selected folder returns automatically and the inspection runs again without another picker step.
8. Press RECHECK and confirm the same folder is read again.
9. Press SHARE TEST REPORT and share the text through a messaging or notes app.
10. Press REMOVE. The app forgets the folder selection and releases its read permission; it does not delete the game folder or its contents.

## Failure cases worth testing

- Select a parent folder that does not directly contain eboot.bin. The report should explain that the expected file is missing.
- Select a directory without sce_sys/param.sfo. The report should show a folder-layout failure.
- Select a PARAM.SFO with an unrelated Title ID. The native allowlist should reject it.
- Select malformed/truncated PARAM.SFO. The parser should return a specific inspection failure.
- Move or delete the selected folder through the file manager. RECHECK should show that the provider can no longer access the old location; use ADD / CHANGE GAME FOLDER to choose it again.
- Remove the app's document permission from Android settings if supported by the provider. On next launch, the app should detect that the persisted read grant is missing and request folder selection again.

## Send a useful bug report

Use SHARE TEST REPORT. It includes the app version, device model, Android version, game inspection output, and current performance profile. It intentionally does not include the folder URI or a full storage path.

When reporting a problem, also state:
- Whether the folder was on internal storage or removable SD card.
- Whether it was the first import or a restore after force-stop/relaunch.
- Which action failed: add, automatic restore, recheck, remove, or share.
- The exact failure text shown by the app.

Do not send the game dump itself. The text diagnostic report is sufficient for initial troubleshooting.

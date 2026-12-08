# PS Vita game format notes — Stage 2 / Stage 4A

This loader inspects an **already extracted application directory** selected through Android Storage Access Framework. Stage 4A remembers one selected folder and its persistable read permission so the app can re-open and inspect the same location in later sessions.

The selected folder must expose:

    <game-root>/
    ├── eboot.bin
    └── sce_sys/
        └── param.sfo

## PARAM.SFO

The parser reads the 20-byte little-endian PSF header, the 16-byte index records, the key table, and the data table. It extracts the string keys TITLE, TITLE_ID, APP_VER, and CATEGORY. Every offset and length is range-checked; the SFO input is limited to 1 MiB and the number of entries is capped. String values must be NUL-terminated within their declared length.

## eboot.bin

The inspector reads no more than the first 32 bytes. It recognizes either:

- Vita SELF magic 53 43 45 00 (SCE\0), a complete 0x20-byte fixed header, header version 3, and SELF header type 1.
- A little-endian ARM ELF32 header (7F 45 4C 46, ELF32, little-endian, machine 40).

This is only header recognition. It does not authenticate a cryptographic signature, decrypt retail content, unpack SELF sections, resolve imports, map memory, or execute instructions.

## Game identity allowlist

The loader accepts only these Attack on Titan PS Vita Title IDs:

| Title ID | Region label |
|---|---|
| PCSB00898 | Europe / Australia |
| PCSE00812 | North America |
| PCSG00762 | Japan |
| PCSH00253 | Asia |
| PCSH00257 | Korea |

The Title ID is read from the selected game's own PARAM.SFO; the directory name is not trusted as identity.

## Archive formats not yet implemented

A PS Vita VPK is a ZIP-based package which commonly contains eboot.bin and sce_sys/param.sfo. Stage 2 does not open ZIP/VPK archives directly: extract the VPK with a file manager and select the resulting application folder. Retail .pkg parsing and decryption are also not implemented. Do not rename a .pkg file to .vpk; they are different containers.

## Stage 4A — Saved folder behavior

- The app asks the Android system file picker for read access to the selected directory.
- The URI is saved only after persistable read permission is successfully taken.
- The folder URI is stored in app-private SharedPreferences.
- On app foreground start, the app checks that the saved URI still has a persisted read grant and re-runs folder/file validation.
- The user can choose a replacement folder, manually recheck the saved folder, or remove the saved selection.
- Removing the selection releases the app's saved read permission; it never deletes, moves, or modifies the game files.
- A folder is retained in the library even when validation fails so the issue can be reproduced with RECHECK.
- The shareable diagnostic report contains app/device version, inspection output, and performance profile, but not the raw URI.

A persistable permission cannot restore a folder that a provider later moves or deletes. In that case the user must select the folder again. Some storage roots are restricted by Android 11+; choose the game folder itself, not a blocked storage root.

## Safety and privacy

The app reads only sce_sys/param.sfo and the first 32 bytes of eboot.bin for this inspection; it does not copy or modify the full game folder. No game files, firmware, keys, updates, DLC, or copyrighted assets are included in this repository.

## References

- [Android Storage Access Framework](https://developer.android.com/guide/topics/providers/document-provider)
- [Android shared-document access and persisted URI permissions](https://developer.android.com/training/data-storage/shared/documents-files)
- [VPK (PS Vita) format overview](https://reverseengineering.wiki/index.php/Format%3AVPK_%28PS_Vita%29)
- [PS Vita PARAM.SFO structure](https://www.psdevwiki.com/vita/PARAM.SFO)
- [SCE SELF format overview](https://reverseengineering.wiki/index.php/Format%3ASCE_SELF_%28PS3_and_PS_Vita%29)
- [Attack on Titan PS Vita release IDs](https://gamefaqs.gamespot.com/vita/179740-attack-on-titan/data)

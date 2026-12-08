# PS Vita game format notes — Stage 2

This loader currently inspects an **already extracted application directory** selected through Android Storage Access Framework. The selected folder must expose:

```text
<game-root>/
├── eboot.bin
└── sce_sys/
    └── param.sfo
```

## PARAM.SFO

The parser reads the 20-byte little-endian PSF header, the 16-byte index records, the key table, and the data table. It extracts the string keys `TITLE`, `TITLE_ID`, `APP_VER`, and `CATEGORY`. Every offset and length is range-checked; the SFO input is limited to 1 MiB and the number of entries is capped. String values must be NUL-terminated within their declared length.

## eboot.bin

The inspector reads no more than the first 32 bytes. It recognizes either:

- Vita SELF magic `53 43 45 00` (`SCE\0`), a complete 0x20-byte fixed header, header version 3, and SELF header type 1.
- A little-endian ARM ELF32 header (`7F 45 4C 46`, ELF32, little-endian, machine 40).

This is only header recognition. It does **not** authenticate a cryptographic signature, decrypt retail content, unpack SELF sections, resolve imports, map memory, or execute instructions.

## Game identity allowlist

The loader accepts only these Attack on Titan PS Vita Title IDs:

| Title ID | Region label |
|---|---|
| `PCSB00898` | Europe / Australia |
| `PCSE00812` | North America |
| `PCSG00762` | Japan |
| `PCSH00253` | Asia |
| `PCSH00257` | Korea |

The Title ID is read from the selected game's own `PARAM.SFO`; the directory name is not trusted as identity.

## Archive formats not yet implemented

A PS Vita VPK is a ZIP-based package which commonly contains `eboot.bin` and `sce_sys/param.sfo`. Stage 2 does not open ZIP/VPK archives directly: extract the VPK with a file manager and select the resulting application folder. Retail `.pkg` parsing and decryption are also not implemented. Do not rename a `.pkg` file to `.vpk`; they are different containers.

## Safety and privacy

The Android screen picker grants access to the selected folder. The app reads only `sce_sys/param.sfo` and the first 32 bytes of `eboot.bin` for this inspection; it does not copy or modify the full game folder. No game files, firmware, keys, updates, DLC, or copyrighted assets are included in this repository.

## References

- [VPK (PS Vita) format overview](https://reverseengineering.wiki/index.php/Format%3AVPK_%28PS_Vita%29)
- [PS Vita PARAM.SFO structure](https://www.psdevwiki.com/vita/PARAM.SFO)
- [SCE SELF format overview](https://reverseengineering.wiki/index.php/Format%3ASCE_SELF_%28PS3_and_PS_Vita%29)
- [Attack on Titan PS Vita release IDs](https://gamefaqs.gamespot.com/vita/179740-attack-on-titan/data)

# Metin2 format research — 4 sample files

Date: 2026-12-26

## Files

| File | Size | Magic | Result |
|---|---|---|---|
| root | 142842 | MCOZ + SZP3 @ 3364 + SZP3TAIL | not extracted |
| root.pak | 1008101 | PAK\0 | not extracted |
| data00.mdp | 16058352 | MCOZ (179 blocks) | not extracted |
| data00.mdx | 5352 | MDX1 + MCOZ | not extracted |

## Tools examined

- PackMakerLite: Type 0-6, XTEA+LZO / XTEA+Snappy. Needs client keys. Source not public.
- Archives Manager (metin2.dev/34911): EterPack + CryptecPack, xtea_snappy, custom YAML keys. Download gated. Keys tried, no EPKD.
- 42pak / VPK: AES-256-GCM, LZ4/Zstd. Magic is 42PK, not PAK\0. Not this format.
- Game Files Open (christian-roggia): classic EIX/EPK only.
- metin2-global-tools Pack DLL: EIX/EPK extractor, type-based. Not SZP3/PAK/MDX1.
- Proto Unpacker: item_proto/mob_proto only, TEA keys. Not these files.
- mdiapp MDP: "mdipack" header. Not this data00.mdp.
- WoW MD20/MD21: not this MDX1.

## Keys tried on root MCOZ

- Type 2 index and data
- reversed index
- zero
- offset 16 and 20
- Archives Manager newer key bytes
- tutorial LZO index/data
- item_proto / mob_proto TEA keys

None produced EPKD.

## Structural facts (verified)

- root: MCOZ at 0, size fields, SZP3 at 3364 with plain name "root", SZP3TAIL at end with back-offset 3364.
- root.pak: PAK\0, +8=988481, +16=19620, sum equals file size, 377*52=19604, index region high entropy.
- data00.mdp: 179 MCOZ, no 256-byte alignment, known keys fail.
- data00.mdx: MDX1 then MCOZ, +4=5328, file-20=5332, no MDP offset match except 0.

## Why extraction is blocked

These four files are not standard Type 2 EIX/EPK. The encryption key is client-specific and is not present in the files or in public open-source readers. No public SZP3, PAK\0, or MDX1 reader was found. Inventing a key or a file list would be false.

## What is required

The client binary (or its source) that produced these files, so the key and the exact decode order can be recovered from the unpack function. Without that, no honest reader can be written.

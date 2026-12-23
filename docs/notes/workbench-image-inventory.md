# Checking a collection of Workbench images

On 20-12-2026 all Workbench and AmigaOS disk images on the retro server were checked, reading only. **No images, file lists or locations are published.** The system software is copyrighted.

| Result | Number |
|---|---|
| Unique images (by SHA-256) | 296 |
| Without errors | 278 |
| With a warning, still readable | 6 |
| With errors | 12 |

## Method

1. Identify files by SHA-256, so that daily backups count once.
2. Check size, boot block, root block, folder tree and block map, and read every file.
3. Take the version from the contents (`version.library`, volume name, dates), not from the file name. The name is only a claim: of the named images that could be tested, 215 were confirmed and 2 were not.
4. Open images read-only, in memory.

## Limits

- IPF, SCP and HFE files, and PFS3 partitions, could not be checked with the tools used.
- "Without errors" means the disk structure is sound. It does not prove that a file is original.
- **The scripts were temporary and have not been kept as a tool.** The numbers can therefore not be reproduced from this repository.

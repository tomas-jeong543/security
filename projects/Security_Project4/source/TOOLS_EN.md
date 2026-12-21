# RVP4 — Python analysis tools

English technical companion to [the original integrated Korean guide](<코드_통합설명본.txt>). The five scripts reproduce portions of an educational binary's observed behavior. The source has not been changed or rerun in this documentation update.

| File | Purpose |
| --- | --- |
| [hashfunc.py](hashfunc.py) | Reconstruct the loaded PE .text section and compute the integrity hash |
| [perm1.py](perm1.py) | Independently calculate the first opcode permutation from a known intermediate state |
| [rvp4_api_hash_resolver_corrected.py](rvp4_api_hash_resolver_corrected.py) | Enumerate named PE exports and find candidates matching observed API hash values |
| [rvp4_module_hash_resolver.py](rvp4_module_hash_resolver.py) | Model module-name hashing and resolve export names, ordinals and forwarded exports |
| [rvp4_permutation.py](rvp4_permutation.py) | Reconstruct name normalization, intermediate state, both permutations and the final handler mapping |

## Shared implementation concepts

The original code uses fixed-width unsigned arithmetic. Python integers have arbitrary precision, so the reconstructions use explicit 32- or 64-bit masks to emulate wraparound. This is particularly important after multiplication, shifts, rotates and xorshift operations. The PE readers use the DOS and NT headers, section table and export directory directly rather than relying on an external PE-parsing package.

## Integrity hash

The hash utility reads the PE section table and selects .text. It reconstructs the loaded section by truncating raw data to VirtualSize or padding with zeros when virtual size exceeds raw data. The original algorithm processes two bytes at a time with a separate final-byte case for odd-length input. The script reports section dimensions and an integrity hash and can compare against an expected value. Return codes distinguish successful calculation, file/format errors and a mismatching expected hash. A patched executable or debugger breakpoint can affect the comparison.

## Opcode state

The focused perm1 utility operates on a known 64-bit intermediate value, while the integrated permutation tool starts from a name and reproduces the normalization and state calculations. The original guide documents the fixed-width xorshift and deterministic shuffle, both forward and inverse mapping directions, and sample comparisons. The second permutation additionally depends on the executable's text-section hash. Changing input or artifact can change the final handler mapping.

## API and module resolution

The API resolver enumerates named exports from selected Windows DLLs and compares the results of the observed hash algorithm. It displays DLL name, export name, hash, ordinal, function RVA and any forwarder. Default DLL paths are Windows-specific; elsewhere the files must be supplied explicitly. Results are candidate matches rather than proof of uniqueness: hashes can collide and export lists and ordinals depend on Windows version.

The module resolver can locate modules by name hash or supplied file path, then resolve a named export or ordinal. It follows ordinary forwarded exports with a bounded recursion depth. It caches parsed images and uses a limit on file scanning. Its static VA uses the preferred PE image base plus RVA, not the actual ASLR-adjusted runtime address. API-set resolution is not fully emulated.

## Usage and reproducibility

Run the scripts from this directory with Python and use their command-line help to inspect available parameters. Supply files you are authorized to analyze. The original Korean guide retains the exact historical commands, constants, intermediate values and sample outputs. Target binaries and DLL versions can affect results, and some exercise executables may not be tracked by Git. The scripts' provenance and a clean-environment test procedure still need review; no claim of a newly verified end-to-end analysis is made.

# RVP4 — State-Coupled Virtual Machine Analysis

This reverse-engineering study examines a Windows x64 VM-based license-validation exercise using static and dynamic analysis. The objective was to reconstruct the program's internal state and opcode dispatch rather than merely change its final output.

**Tools:** IDA Free, Hex-Rays, x64dbg and Python. **Scope:** educational analysis; no complete license generator was produced.

## Analysis overview

- Reconstructed input normalization and the 24-byte binary license layout.
- Identified dynamic Windows API resolution through the PEB and PE export tables.
- Examined multiple anti-debugging checks and the executable's self-integrity hash.
- Reimplemented name-dependent state calculations and two opcode permutations in Python.
- Traced the final VM handler mapping and selected handlers, and used dynamic analysis to check intermediate state and final output behavior.

```text
Input normalization -> license parsing -> API resolution
      -> environment checks -> code integrity hash
      -> name-dependent state -> two opcode permutations
      -> VM dispatch -> license result
```

## Outcome and limitations

The final opcode mapping and selected VM operations were reconstructed. The modified sample could accept a correctly formatted license without validating its contents, and the original sample showed inconsistent behavior for certain internal states. Consequently, a complete license generator was not treated as a verified deliverable.

This study demonstrates an important lesson: validate the behavior and assumptions of a reverse-engineering target before drawing conclusions from a patched output. The original report records the reasoning and debugger observations; no fresh run is claimed by this English documentation update.

## Documentation and tools

- [English technical analysis](ANALYSIS_EN.md)
- [English Python tool guide](source/TOOLS_EN.md)
- [Original Korean README](README.ko.md)
- [Original Korean analysis report (PDF)](<리버싱프로젝트4_v2.pdf>)
- [Original tool documentation (Korean)](<source/코드_통합설명본.txt>)
- [Python analysis scripts](source/)
- [Original executable inventory](exe_files/explanation.txt)

The scripts reconstruct observed algorithms; they are not the original source code of the analyzed executable. External code provenance and the origin of exercise binaries remain to be confirmed. Some historical executables may be absent from Git. Use the tools only for authorized analysis, and do not treat the public repository as a license grant. The Python reconstruction can be tested independently of the target binary.

## Reproduce the Python checks

From the `source/` directory with Python 3.12 (standard library only):

```sh
python -m compileall -q .
python rvp4_permutation.py --self-test
python -m unittest -v test_rvp4
```

All seven added regression tests and the existing self-test passed locally on 2026-12-20; the seven regression tests also passed in [GitHub Actions](https://github.com/tomas-jeong543/security/actions/runs/50620639303). These checks cover selected recorded vectors, permutation invariants and malformed input, not complete VM equivalence or license validation.

[Portfolio overview](../../README.md)

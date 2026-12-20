# RVP4 — Technical analysis

English adaptation of the original [Korean README](README.ko.md). The [full Korean report](<리버싱프로젝트4_v2.pdf>) contains debugger screenshots and detailed reasoning; this companion does not reproduce its screenshots or claim to be a complete translation of that PDF.

## 1. Target and approach

The Windows x64 exercise combines dynamic API resolution, PEB-based anti-debugging, self-integrity checking, input-dependent VM state, two opcode permutations and a custom VM. I analyzed how the state was generated and carried into VM dispatch, using IDA for static analysis, x64dbg for dynamic analysis and Python to reproduce selected computations.

## 2. Input and binary layout

The name normalization removes trailing CR/LF, trims leading/trailing spaces, collapses consecutive spaces, converts uppercase ASCII letters to lowercase, checks printable ASCII and validates length. For example, a name with extra spaces around and between words is normalized before the name hash is computed.

The hexadecimal license input is parsed as 24 bytes, provisionally identified as four fields of sizes 4, 8, 8 and 4 bytes. The field offsets and widths were reconstructed; uncertain semantics were not assigned invented meanings.

## 3. Dynamic API resolution

The executable calls Windows APIs through function pointers rather than ordinary imports. Analysis traced the module list and PE export table, identifying APIs including ReadFile, WriteFile, GetStdHandle, ExitProcess and IsDebuggerPresent. The Python tools enumerate exports and compare computed hashes against observed values; they do not mathematically invert the hash.

## 4. Environment and code integrity

Several checks contribute to a combined environmentFlags value instead of a single anti-debugging decision. Observed categories include PEB flags, debugger-query APIs, debug-register/exception context and timing. The debugger environment was observed to trigger several checks, including BeingDebugged and IsDebuggerPresent.

The target computes a hash of its loaded .text section. The original analysis records VirtualSize 0x33CE, RawOffset 0x400, RawSize 0x3400 and an observed hash 0x19F8806B for the documented sample. These are specific to the analyzed artifact, not universal constants for all builds. Software breakpoints can modify code bytes and affect integrity calculations; dynamic verification needs to distinguish observation effects from normal execution.

## 5. Name-dependent state and opcode mapping

The normalized name feeds several intermediate states (normalizedNameHash64, nameHashFolded, nameHashProduct and permutationNameState). The opcode table is not fixed: the VM's mapping depends on the normalized input and executable state. Two deterministic permutations were reconstructed, first from the name-dependent state and then with the code integrity hash. The original README and Python scripts record the intermediate values used to check the implementation.

Conceptually, a logical instruction goes through the first permutation, the inverse lookup of the second permutation and finally to its VM handler. Selected instructions, including NOP and MOV_IMM64, were identified. MOV_IMM64 stores a 64-bit immediate in a destination VM register.

## 6. Dynamic validation

Static findings were compared against x64dbg observations of normalized input, environment flags, the executable hash, permutation arrays, internal VM state and result buffers. The final output involved state-dependent XOR behavior. A patched run displayed LICENSE ACCEPTED, but a successful message alone does not demonstrate that the original validation algorithm was satisfied.

The scripts were written to reproduce observed algorithms independently and compare computed values with those observed in the debugger. This documentation update did not repeat the tests. The precise executable revision and provenance should be established before using these values as a reproducibility baseline.

## 7. Results and limits

The completed scope was the final opcode mapping, analysis of selected VM handlers and tracing the state that affects final output. The analyzed exercise had inconsistent behavior, and the modified program could report acceptance based on format alone. A fully verified license generator was therefore excluded from the completed scope.

Technical learning: PE structure, loader module lists, export tables, dynamic API resolution, x86-64 assembly, static/dynamic analysis, self-integrity checks, binary data structures, VM dispatch and Python-based analysis automation. These are educational findings, not a claim of complete VM reconstruction or production security analysis.

## Evidence

- [Original detailed PDF (Korean)](<리버싱프로젝트4_v2.pdf>)
- [Original README with values and diagrams (Korean)](README.ko.md)
- [English tool guide](source/TOOLS_EN.md)
- [Original scripts](source/)

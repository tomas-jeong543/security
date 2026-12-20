# Security & Systems Programming Portfolio

I am a computer engineering student interested in low-level systems, software security and defensive engineering. This repository collects personal projects, security club research and hands-on exercises. I am interested in contributing to open-source projects involving C/C++, operating systems, security tooling, testing and technical documentation.

[![Portfolio checks](https://github.com/tomas-jeong543/security/actions/workflows/portfolio-checks.yml/badge.svg)](https://github.com/tomas-jeong543/security/actions/workflows/portfolio-checks.yml) [![EASILE Windows checks](https://github.com/tomas-jeong543/security/actions/workflows/easile-checks.yml/badge.svg)](https://github.com/tomas-jeong543/security/actions/workflows/easile-checks.yml)

## Start here

| Project | Best evidence to review | Verification |
| --- | --- | --- |
| [EASILE](<projects/Game_project_easile(리버싱)/README.md>) | Iterative defensive engineering, source, regression tests and experiment reports | [Fresh Debug/Release builds and 49 checks each](https://github.com/tomas-jeong543/security/actions/runs/50620639290) |
| [ToyOS](projects/toyos_project/README.md) | Bootloader, kernel, shell and build system | [Fresh image build and QEMU boot passed](https://github.com/tomas-jeong543/security/actions/runs/50620639303) |
| [RVP4](projects/Security_Project4/README.md) | Python reconstruction and technical analysis | [Seven regression tests passed in CI](https://github.com/tomas-jeong543/security/actions/runs/50620639303); existing self-test passed locally |

[Reviewer guide](PORTFOLIO_GUIDE.md) · [Scope and provenance](PROVENANCE.md) · [Portfolio index](https://github.com/tomas-jeong543/My_resume)

## Featured projects

### 1. EASILE — Iterative Game Security Lab | Completed November 2026

A Windows x64 / DirectX 11 game developed as a controlled test environment for studying software integrity. I followed three Agile-inspired attack/defense iterations: binary patching, DLL injection and API hooking.

- Developed and evaluated layered defenses, including CRC32-based integrity checks, module monitoring and a watchdog.
- Established a playable baseline; archived validation records report 49 passing automated checks in both Debug and Release configurations.
- Documented a runtime code-integrity detection in the final experiment, with reports and logs preserved for review.
- Used AI assistance for initial game development and parts of the engineering workflow; the project combines assisted implementation, personal analysis and experimental validation.

**C/C++17 · Win32 · DirectX 11 · PE analysis · PowerShell · Regression testing**

[Project overview](<projects/Game_project_easile(리버싱)/README.md>) · [Security experiments (English companion)](<projects/Game_project_easile(리버싱)/SECURITY_EXPERIMENTS_EN.md>) · [Final security report (Korean PDF)](<projects/Game_project_easile(리버싱)/api_hooking_11-20/api_hooking_protect/EASILE_HK01_공격방어_최종보고서.pdf>) · [Baseline validation (English)](<projects/Game_project_easile(리버싱)/evidence/v014-validation.en.md>)

### 2. Toy OS — From BIOS boot to a minimal x86 kernel | In progress

An educational 32-bit x86 operating system project exploring the boundary between firmware, assembly and freestanding C.

- Implemented bootloader experiments, additional sector loading, protected-mode entry and VGA text output.
- The current source includes kernel initialization, keyboard input handling and a small command shell with help, clear, version and echo commands.
- A GNU Make build links the freestanding kernel and assembles a bootable disk image; the build includes a size check to avoid silently truncating the kernel.
- Earlier QEMU verification is documented in Korean. The current source passed a clean build, image-layout check and headless QEMU boot to the kernel shell prompt in GitHub Actions.

**x86 Assembly · C · NASM · GCC · GNU Make · QEMU · BIOS · GDT**

[Project overview](projects/toyos_project/README.md) · [Design and validation (English)](projects/toyos_project/docs/DESIGN_AND_VALIDATION_EN.md) · [Source directory](projects/toyos_project/) · [Kernel](projects/toyos_project/kernel.c) · [Shell](projects/toyos_project/shell.c) · [Build system](projects/toyos_project/Makefile)

### 3. RVP4 — State-coupled virtual machine analysis

Static and dynamic analysis of a Windows x64 VM-based license-validation exercise.

- Investigated dynamic API resolution, anti-debugging, code integrity checks and input-dependent VM state.
- Reimplemented analysis algorithms in Python and reconstructed two-stage opcode permutations.
- Documented the final opcode mapping and validated selected behavior; a complete license generator was outside the completed scope.

**Python · IDA · x64dbg · PE analysis · Reverse engineering**

[Project overview](projects/Security_Project4/README.md) · [Technical analysis (English)](projects/Security_Project4/ANALYSIS_EN.md) · [Analysis tools](projects/Security_Project4/source/TOOLS_EN.md)

## Additional security practice

- **Reverse engineering / wargames:** data transformation, binary analysis and runtime debugging using Python, IDA and GDB/pwndbg. [Exercises](Reversing/War_Game/)
- **Web security:** authentication and authorization, XSS, CSRF and CSS injection exercises in controlled study environments. [Study notes and exercises](Web_hacking/web_study/)

## Technical interests

| Area | Experience demonstrated in this repository |
| --- | --- |
| Systems programming | x86 boot flow, protected mode, freestanding C, keyboard input and shell development |
| Software security | PE analysis, runtime integrity monitoring, defensive design and controlled security experiments |
| Software engineering | Iterative requirements, regression testing, build scripts, experiment logs and technical reports |
| Languages and tools | C, C++, x86 Assembly, Python, PowerShell, Git, Visual Studio, NASM, GCC, QEMU, IDA and x64dbg |

## Repository guide

| Directory | Contents |
| --- | --- |
| [projects/](projects/) | Game security, Toy OS and reverse-engineering projects |
| [Reversing/War_Game/](Reversing/War_Game/) | Security exercises and solution notes |
| [Web_hacking/](Web_hacking/) | Web security study materials |
| [Reversing/lectures/](Reversing/lectures/) | Learning records |
| [Reversing/assignments/](Reversing/assignments/) | Security club assignments |

## Scope, authorship and reproducibility

This is a learning portfolio rather than a single packaged software product. Original analysis scripts, educational target binaries, reconstructed code, build artifacts and reports are kept together in some historical directories. Toy OS development uses AI explanations and scaffolding as learning aids; EASILE also uses AI-assisted engineering. Third-party exercise materials and generated artifacts are not claimed as original work.

The linked historical validation records are not a new CI run. See the reviewer guide for the separately executed December 2026 checks and reproducible commands. Some files depend on particular Windows builds or local tools, and some reports are written in Korean. A public repository is not itself a license grant; check applicable permissions before reusing third-party material.

## 한국어 소개

시스템 프로그래밍과 소프트웨어 보안을 중심으로 개인 프로젝트 및 보안 동아리 활동을 정리한 포트폴리오입니다. EASILE의 반복적 보안 실험과 Toy OS의 저수준 시스템 구현을 대표 프로젝트로 소개하며, 리버싱 및 웹 보안 학습 기록을 함께 보관합니다. 각 프로젝트의 실제 수행 범위와 검증 자료는 위 링크에서 확인할 수 있습니다.

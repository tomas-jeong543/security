# Reviewer guide

This repository is a portfolio of systems and software-security work, not one installable product.

## Suggested review order

1. **[ToyOS](projects/toyos_project/README.md)** — read the boot flow, kernel, shell and Makefile; the design notes distinguish implemented features from future milestones.
2. **[EASILE](<projects/Game_project_easile(리버싱)/README.md>)** — review the defensive design, test source and historical experiment evidence. The current source and historical binaries are not necessarily identical builds.
3. **[RVP4](projects/Security_Project4/README.md)** — read the English analysis and the Python regression tests. Tests do not require executing the target binary.

## Verification

| Check | Status as of 2026-12-20 |
| --- | --- |
| ToyOS Makefile dry run | Passed |
| ToyOS C source syntax (GCC 14.2, 32-bit freestanding, four files) | Passed |
| ToyOS clean linked image and QEMU boot | Passed in [GitHub Actions](https://github.com/tomas-jeong543/security/actions/runs/50620639303); image 49,152 bytes, kernel 5,716 bytes, shell prompt reached |
| RVP4 Python compilation, existing self-test, seven new unit tests | Passed locally (Python 3.12); [seven tests passed in CI](https://github.com/tomas-jeong543/security/actions/runs/50620639303) |
| EASILE fresh Windows Debug/Release builds and regression tests | [Passed in GitHub Actions](https://github.com/tomas-jeong543/security/actions/runs/50620639290); 49 checks per configuration |
| EASILE historical baseline | Archived report records 49 passing checks per configuration |

The above CI runs verify commit `77459d4d05c9bfd07483ac551a57932924f4e7a4` on 2026-12-20. They do not rerun historical security experiments, validate a GUI, test interactive keyboard input, or prove complete VM equivalence.

For local reproduction, follow each project's README. For ToyOS, the image checker validates layout, payload and boot signature, and optionally checks the kernel's visible startup messages with QEMU. The RVP4 unit tests exercise reconstructed algorithms against recorded vectors and malformed inputs; they do not validate any third-party license.

## Maintenance

- The historical suggestion-box exercise's installed `node_modules/` directory was removed from the active branch. Its manifest and lockfile are retained; restore dependencies with `npm ci` in `Web_hacking/web_study/War_game/suggestion_box/deploy/app/deploy/` only in an authorized isolated lab. The original tree remains on the archive branch.
- Keep new artifacts, dependency installs and caches out of version control where practical.
- Preserve historical reports and evidence; distinguish them from fresh verification.
- Use small commits, explain intent, and include verification steps.
- For attribution and licensing, see [PROVENANCE.md](PROVENANCE.md).

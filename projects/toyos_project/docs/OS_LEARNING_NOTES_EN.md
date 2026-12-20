# OS learning notes

English translation of [newOsknowledge.docx](newOsknowledge.docx).

- Paging serves two purposes: address translation and memory protection. Protection remains effective even when virtual and physical addresses are identical (identity mapping).
- Address translation lets programs execute without knowing where their data resides physically and can isolate programs in different address spaces.
- Page tables use a user/supervisor (U/S) permission bit, rather than storing the ring number directly. Other flags include Present (P) and Read/Write (R/W).
- While investigating memory boundaries, I learned that `kernel_entry.asm` handles kernel entry and the initial execution environment. The linker and linker script determine the placement of code and data from different object files. Inspecting that layout helps establish the kernel's start and end addresses.
- The size of the kernel file and the memory used at runtime need not be identical. For example, an uninitialized global array `char buffer[4096];` belongs in BSS. Its initial bytes need not be stored in the file, but the program still requires 4,096 bytes of memory at runtime.

Technical note: effective page permissions also depend on the paging hierarchy and relevant CPU control registers. These notes document learning, not completed paging implementation.

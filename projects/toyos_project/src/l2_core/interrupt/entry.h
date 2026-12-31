#ifndef TOYOS_INTERRUPT_ENTRY_H
#define TOYOS_INTERRUPT_ENTRY_H
/* C/NASM linkage for DD-INT §4–5. Index is the CPU vector 0..47.
 * Vector 8 is a task gate, so its entry is not consumed. */
typedef void (*InterruptEntry)(void);
extern InterruptEntry const interrupt_entry_table[48];
void interrupt_double_fault_entry(void);
#endif

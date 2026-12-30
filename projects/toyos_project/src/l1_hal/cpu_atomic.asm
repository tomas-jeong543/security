[BITS 32]
section .text

global cpu_atomic_exchange

cpu_atomic_exchange:

    ; TODO 1: 첫 번째 인자인 메모리 주소를
    ; 범용 레지스터에 가져오기
    mov edx, [esp + 4]

    ; TODO 2: 두 번째 인자인 새로운 값을
    ; 반환값 레지스터에 가져오기
    mov eax, [esp + 8]

    ; TODO 3: XCHG를 사용하여
    ; 메모리의 기존 값과 새로운 값을 원자적으로 교환
    xchg eax, [edx]

    ret

section .note.GNU-stack noalloc noexec nowrite progbits

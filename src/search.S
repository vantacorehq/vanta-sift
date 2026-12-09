/*
 * Byte-oriented Boyer-Moore-Horspool search with an SSE2 single-byte path.
 * System V AMD64 ABI; ASCII-only case folding.
 */
    .text
    .globl vanta_find
    .type vanta_find, @function
vanta_find:
    pushq %rbp
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rdi, %rbx
    movq %rsi, %r12
    movq %rdx, %r13
    movq %rcx, %r14
    movl %r8d, %r9d
    testq %r14, %r14
    jz .Lempty_needle
    cmpq %r12, %r14
    ja .Lnot_found
    cmpq $1, %r14
    jne .Lgeneral
    testl %r9d, %r9d
    jnz .Lgeneral
    /* SSE2 is part of the x86-64 baseline. Never read beyond haystack_len. */
    movzbl (%r13), %eax
    movq %r12, %r8
    xorq %r10, %r10
    cmpq $16, %r8
    jb .Lsingle_tail
.Lsingle_vector:
    movd %eax, %xmm0
    punpcklbw %xmm0, %xmm0
    punpcklwd %xmm0, %xmm0
    punpckldq %xmm0, %xmm0
    punpcklqdq %xmm0, %xmm0
    movdqu (%rbx,%r10), %xmm1
    pcmpeqb %xmm0, %xmm1
    pmovmskb %xmm1, %edx
    testl %edx, %edx
    jnz .Lsingle_vector_hit
    addq $16, %r10
    subq $16, %r8
    cmpq $16, %r8
    jae .Lsingle_vector
.Lsingle_tail:
    testq %r8, %r8
    jz .Lnot_found
    cmpb %al, (%rbx,%r10)
    je .Lsingle_found
    incq %r10
    decq %r8
    jmp .Lsingle_tail
.Lsingle_vector_hit:
    bsfl %edx, %edx
    addq %rdx, %r10
.Lsingle_found:
    leaq (%rbx,%r10), %rax
    jmp .Lepilogue

.Lgeneral:
    leaq -1(%r14), %r15
    /* A capped shift is conservative: it may compare extra bytes but never
     * skips a possible match. This keeps the 256-entry table byte-sized. */
    subq $256, %rsp
    movq %rsp, %rbp
    movq %r15, %rax
    cmpq $255, %rax
    jbe .Ldefault_ready
    movq $255, %rax
.Ldefault_ready:
    testq %rax, %rax
    jnz .Ldefault_nonzero
    movq $1, %rax
.Ldefault_nonzero:
    movq %rbp, %rdi
    movl $256, %ecx
    rep stosb
    xorq %r10, %r10
.Lbuild_table:
    cmpq %r15, %r10
    jae .Lsearch_start
    movzbl (%r13,%r10), %eax
    testl %r9d, %r9d
    jz .Ltable_char_ready
    cmpb $'A', %al
    jb .Ltable_char_ready
    cmpb $'Z', %al
    ja .Ltable_char_ready
    addb $32, %al
.Ltable_char_ready:
    movzbl %al, %edx
    movq %r15, %rax
    subq %r10, %rax
    cmpq $255, %rax
    jbe .Lstore_shift
    movq $255, %rax
.Lstore_shift:
    movb %al, (%rbp,%rdx)
    incq %r10
    jmp .Lbuild_table
.Lsearch_start:
    xorq %r10, %r10
    movq %r12, %r8
    subq %r14, %r8
.Lcandidate:
    cmpq %r8, %r10
    ja .Lnot_found_stack
    movq %r15, %r11
.Lcompare:
    leaq (%rbx,%r10), %rdx
    movzbl (%rdx,%r11), %eax
    movzbl (%r13,%r11), %edx
    testl %r9d, %r9d
    jz .Lcompare_bytes
    cmpb $'A', %al
    jb .Lfold_needle
    cmpb $'Z', %al
    ja .Lfold_needle
    addb $32, %al
.Lfold_needle:
    cmpb $'A', %dl
    jb .Lcompare_bytes
    cmpb $'Z', %dl
    ja .Lcompare_bytes
    addb $32, %dl
.Lcompare_bytes:
    cmpb %dl, %al
    jne .Lmismatch
    testq %r11, %r11
    jz .Lfound
    decq %r11
    jmp .Lcompare
.Lmismatch:
    leaq (%rbx,%r10), %rdx
    movzbl (%rdx,%r15), %eax
    testl %r9d, %r9d
    jz .Lshift_ready
    cmpb $'A', %al
    jb .Lshift_ready
    cmpb $'Z', %al
    ja .Lshift_ready
    addb $32, %al
.Lshift_ready:
    movzbl %al, %eax
    movzbl (%rbp,%rax), %eax
    addq %rax, %r10
    jmp .Lcandidate
.Lfound:
    leaq (%rbx,%r10), %rax
    jmp .Lreturn_stack
.Lnot_found_stack:
    xorq %rax, %rax
.Lreturn_stack:
    addq $256, %rsp
    jmp .Lepilogue
.Lempty_needle:
    movq %rbx, %rax
    jmp .Lepilogue
.Lnot_found:
    xorq %rax, %rax
.Lepilogue:
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbx
    popq %rbp
    ret
    .size vanta_find, .-vanta_find
    .section .note.GNU-stack,"",@progbits

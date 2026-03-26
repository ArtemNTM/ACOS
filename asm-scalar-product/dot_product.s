    .intel_syntax noprefix

    .text
    .global dot_product

dot_product:
    push rbp
    mov rbp, rsp

    vxorps ymm0, ymm0, ymm0
    xorps xmm3, xmm3
    xor rcx, rcx
for:
    cmp rdi, 8
    jb next

    vmovups ymm1, [rsi + rcx]
    vmovups ymm2, [rdx + rcx]
    vmulps ymm1, ymm1, ymm2
    vaddps ymm0, ymm0, ymm1

    add rcx, 32
    sub rdi, 8
    jmp for
next:
    cmp rdi, 0
    jz end
    movss xmm1, [rsi + rcx]
    movss xmm2, [rdx + rcx]
    mulss xmm1, xmm2
    addss xmm3, xmm1

    add rcx, 4
    sub rdi, 1
    jmp next
end:
    vhaddps ymm0, ymm0, ymm0
    vhaddps ymm0, ymm0, ymm0
    vextractf128 xmm1, ymm0, 1
    addss xmm0, xmm1
    addss xmm0, xmm3

    mov rsp, rbp
    pop rbp
    ret

.intel_syntax noprefix
.section .data
    .align 16
one_vector: .float 1.0, 1.0, 1.0, 1.0

.section .text
.globl formula2

formula2:
    # x - rdi, y - rsi, length - rdx
    # Returns: sum of (Xk*Yk) / product((Xi^2+Yi^2-2*Xi*Yi+1))

    # Early return for zero length
    test rdx, rdx
    jz .return_zero

    # Initialize xmm registers
    vxorps xmm5, xmm5, xmm5       # accumulator for final sum
    vxorps xmm2, xmm2, xmm2
    vxorps xmm3, xmm3, xmm3
    vxorps xmm8, xmm8, xmm8
    vxorps xmm6, xmm6, xmm6
    vmovaps xmm7, [one_vector]
    vmovaps xmm4, [one_vector]     # product accumulator (starts at 1.0)

    # Counters
    xor r8, r8                      # byte offset
    xor r9, r9                      # element counter
    mov r10, rdx                    # save original length
    subq rdx, 3                    # SIMD loop bound (length - 3)

.product_loop_simd:
    cmp r9, rdx
    jge .product_loop_simd_end

    vmovaps xmm0, [rdi + r8]
    vmovaps xmm1, [rsi + r8]

    vmulps xmm6, xmm0, xmm1       # xy
    vmulps xmm0, xmm0, xmm0       # x^2
    vmulps xmm1, xmm1, xmm1       # y^2
    vaddps xmm2, xmm0, xmm1       # x^2 + y^2
    vaddps xmm6, xmm6, xmm6       # 2xy
    vsubps xmm3, xmm2, xmm6       # x^2 + y^2 - 2xy
    vaddps xmm3, xmm3, xmm7       # x^2 + y^2 - 2xy + 1
    vmulps xmm4, xmm3, xmm4       # accumulate product

    add r8, 16
    add r9, 4
    jmp .product_loop_simd

.product_loop_simd_end:
    # Reduce 4 product lanes to 1
    vshufps xmm9, xmm4, xmm4, 0b01001110
    vmulps xmm4, xmm9, xmm4
    vshufps xmm9, xmm4, xmm4, 0b10110001
    vmulps xmm4, xmm9, xmm4

    # Scalar remainder for product
    mov rdx, r10                   # restore original length

.product_loop_scalar:
    cmp r9, rdx
    je .product_loop_scalar_end

    movss xmm0, [rdi + r8]
    movss xmm1, [rsi + r8]
    shufps xmm0, xmm0, 0x0
    shufps xmm1, xmm1, 0x0

    vmulps xmm6, xmm0, xmm1
    vmulps xmm0, xmm0, xmm0
    vmulps xmm1, xmm1, xmm1
    vaddps xmm2, xmm0, xmm1
    vaddps xmm6, xmm6, xmm6
    vsubps xmm3, xmm2, xmm6
    vaddps xmm3, xmm3, xmm7
    vmulps xmm4, xmm3, xmm4

    add r8, 4
    add r9, 1
    jmp .product_loop_scalar

.product_loop_scalar_end:
    # Reset counters for sum loop
    xor r8, r8
    xor r9, r9
    sub rdx, 3                     # SIMD bound

.sum_loop_simd:
    cmp r9, rdx
    jge .sum_loop_simd_end

    vmovaps xmm0, [rdi + r8]
    vmovaps xmm1, [rsi + r8]
    vmulps xmm6, xmm0, xmm1       # xy
    vdivps xmm6, xmm6, xmm4       # xy / product
    vaddps xmm5, xmm6, xmm5       # accumulate sum

    add r8, 16
    add r9, 4
    jmp .sum_loop_simd

.sum_loop_simd_end:
    # Reduce 4 sum lanes to 1
    vshufps xmm8, xmm5, xmm5, 0b01001110
    vaddps xmm5, xmm8, xmm5
    vshufps xmm8, xmm5, xmm5, 0b10110001
    vaddps xmm5, xmm8, xmm5

    add rdx, 3                     # restore length

.sum_loop_scalar:
    cmp r9, rdx
    je .sum_loop_scalar_end

    movss xmm0, [rdi + r8]
    movss xmm1, [rsi + r8]
    shufps xmm0, xmm0, 0x0
    shufps xmm1, xmm1, 0x0
    vmulps xmm6, xmm0, xmm1
    vdivps xmm6, xmm6, xmm4
    vaddps xmm5, xmm6, xmm5

    add r8, 4
    add r9, 1
    jmp .sum_loop_scalar

.sum_loop_scalar_end:
    vmovaps xmm0, xmm5
    ret

.return_zero:
    vxorps xmm0, xmm0, xmm0
    ret

.section .note.GNU-stack,"",@progbits

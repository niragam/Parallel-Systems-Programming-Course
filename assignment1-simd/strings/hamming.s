.section .data

.section .text
.globl hamming_dist
.align 16

hamming_dist:
    movupd      (%rdi), %xmm0
    movupd      (%rsi), %xmm1
    xor         %rax, %rax              # result accumulator
    xor         %rbx, %rbx
    xor         %rcx, %rcx              # loop counter (0..15 => 256 bytes)

loop:
    pxor        %xmm2, %xmm2
    vpcmpeqb    %xmm0, %xmm1, %xmm2   # byte-wise equality: 0xFF if equal, 0x00 if not
    vpmovmskb   %xmm2, %ebx            # extract MSB of each byte
    movzx       %bx, %rbx

    xor         $0xffff, %bx            # invert: 1 = different
    popcntl     %ebx, %ebx             # count differing bytes
    add         %ebx, %eax

    inc         %rcx
    add         $16, %rdi
    add         $16, %rsi
    movupd      (%rdi), %xmm0
    movupd      (%rsi), %xmm1

    cmp         $16, %rcx              # 16 * 16 = 256 bytes = MAX_STR
    jne         loop

    ret

.section .note.GNU-stack,"",@progbits

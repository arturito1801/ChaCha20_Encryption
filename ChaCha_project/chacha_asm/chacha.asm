.const
rot16 BYTE 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13, 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13
rot8  BYTE 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14, 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14

.code
ROTL MACRO reg, n
    vpsrld  ymm4, reg, 32 - n
    vpslld  reg, reg, n
    vpor    reg, reg, ymm4
ENDM

QROUND MACRO
    vpaddd  ymm0, ymm0, ymm1
    vpxor   ymm3, ymm3, ymm0
    vpshufb ymm3, ymm3, ymm5
    vpaddd  ymm2, ymm2, ymm3
    vpxor   ymm1, ymm1, ymm2
    ROTL    ymm1, 12
    vpaddd  ymm0, ymm0, ymm1
    vpxor   ymm3, ymm3, ymm0
    vpshufb ymm3, ymm3, ymmword ptr [rot8]
    vpaddd  ymm2, ymm2, ymm3
    vpxor   ymm1, ymm1, ymm2
    ROTL    ymm1, 7
ENDM

chacha20_blocks PROC
    test    rdx, rdx
    jz      done
    vmovdqu ymm5, ymmword ptr [rot16]

pair_loop:
    vmovdqu ymm0, ymmword ptr [rcx]
    vmovdqu ymm1, ymmword ptr [rcx + 32]
    vmovdqu ymm2, ymmword ptr [rcx + 64]
    vmovdqu ymm3, ymmword ptr [rcx + 96]
    mov     eax, 10

round_loop:
    QROUND
    vpshufd ymm1, ymm1, 39h
    vpshufd ymm2, ymm2, 4Eh
    vpshufd ymm3, ymm3, 93h
    QROUND
    vpshufd ymm1, ymm1, 93h
    vpshufd ymm2, ymm2, 4Eh
    vpshufd ymm3, ymm3, 39h
    dec     eax
    jnz     round_loop

    vpaddd  ymm0, ymm0, ymmword ptr [rcx]
    vpaddd  ymm1, ymm1, ymmword ptr [rcx + 32]
    vpaddd  ymm2, ymm2, ymmword ptr [rcx + 64]
    vpaddd  ymm3, ymm3, ymmword ptr [rcx + 96]
    vmovdqu ymmword ptr [rcx], ymm0
    vmovdqu ymmword ptr [rcx + 32], ymm1
    vmovdqu ymmword ptr [rcx + 64], ymm2
    vmovdqu ymmword ptr [rcx + 96], ymm3

    add     rcx, 128
    dec     rdx
    jnz     pair_loop
    vzeroupper
done:
    ret
chacha20_blocks ENDP

END

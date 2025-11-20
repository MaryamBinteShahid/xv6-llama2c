# Context switch
#
#   void swtch(struct context *old, struct context *new);
# 
# Save current registers in old. Load from new.	


.globl swtch
swtch:
        sd ra, 0(a0)
        sd sp, 8(a0)
        sd s0, 16(a0)
        sd s1, 24(a0)
        sd s2, 32(a0)
        sd s3, 40(a0)
        sd s4, 48(a0)
        sd s5, 56(a0)
        sd s6, 64(a0)
        sd s7, 72(a0)
        sd s8, 80(a0)
        sd s9, 88(a0)
        sd s10, 96(a0)
        sd s11, 104(a0)
        
        
        // save FP registers f0..f31 into old->f[0..31] 
    // compute base pointer = a0 + offset_of(f[0])
    // offset of f[0] = 112 (since 14 words * 8 = 112)  
    addi t0, a0, 112

    
    fsd f0, 0(t0)
    fsd f1, 8(t0)
    fsd f2, 16(t0)
    fsd f3, 24(t0)
    fsd f4, 32(t0)
    fsd f5, 40(t0)
    fsd f6, 48(t0)
    fsd f7, 56(t0)
    fsd f8, 64(t0)
    fsd f9, 72(t0)
    fsd f10, 80(t0)
    fsd f11, 88(t0)
    fsd f12, 96(t0)
    fsd f13, 104(t0)
    fsd f14, 112(t0)
    fsd f15, 120(t0)
    fsd f16, 128(t0)
    fsd f17, 136(t0)
    fsd f18, 144(t0)
    fsd f19, 152(t0)
    fsd f20, 160(t0)
    fsd f21, 168(t0)
    fsd f22, 176(t0)
    fsd f23, 184(t0)
    fsd f24, 192(t0)
    fsd f25, 200(t0)
    fsd f26, 208(t0)
    fsd f27, 216(t0)
    fsd f28, 224(t0)
    fsd f29, 232(t0)
    fsd f30, 240(t0)
    fsd f31, 248(t0)
    
    addi t1,t0,256
    frcsr t2
    sd t2, 0(t1)

    

        ld ra, 0(a1)
        ld sp, 8(a1)
        ld s0, 16(a1)
        ld s1, 24(a1)
        ld s2, 32(a1)
        ld s3, 40(a1)
        ld s4, 48(a1)
        ld s5, 56(a1)
        ld s6, 64(a1)
        ld s7, 72(a1)
        ld s8, 80(a1)
        ld s9, 88(a1)
        ld s10, 96(a1)
        ld s11, 104(a1)
        
        
         // restore FP registers from new->f array
    addi t0, a1, 112
    fld f0, 0(t0)
    fld f1, 8(t0)
    fld f2, 16(t0)
    fld f3, 24(t0)
    fld f4, 32(t0)
    fld f5, 40(t0)
    fld f6, 48(t0)
    fld f7, 56(t0)
    fld f8, 64(t0)
    fld f9, 72(t0)
    fld f10, 80(t0)
    fld f11, 88(t0)
    fld f12, 96(t0)
    fld f13, 104(t0)
    fld f14, 112(t0)
    fld f15, 120(t0)
    fld f16, 128(t0)
    fld f17, 136(t0)
    fld f18, 144(t0)
    fld f19, 152(t0)
    fld f20, 160(t0)
    fld f21, 168(t0)
    fld f22, 176(t0)
    fld f23, 184(t0)
    fld f24, 192(t0)
    fld f25, 200(t0)
    fld f26, 208(t0)
    fld f27, 216(t0)
    fld f28, 224(t0)
    fld f29, 232(t0)
    fld f30, 240(t0)
    fld f31, 248(t0)
    
    addi t1,t0, 256
    ld t2, 0(t1)
    fscsr t2
        
        ret

	

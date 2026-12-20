;
;       cputest.asm : runs every CP1610 instruction over a table of values, with interrupts
;       disabled, for traces of the registers to be compared (the flags are copied into R2 by
;       GSWD after each operation). It goes where the Exec does ($1000), so it starts at reset.
;
        ROMW    16
        ORG     $1000

start:  DIS
        MVII    #$02F0, R6              ; stack
        MVII    #values, R4             ; R4 : first value
outer:  MVI@    R4, R0
        MVO     R4, $0200               ; keep R4
        MVII    #values, R5             ; R5 : second value
inner:  MVI@    R5, R1
        MVO     R5, $0201
        MVI     $0200, R4
        DECR    R4
        MVI@    R4, R0                  ; R0 : first value again
        INCR    R4
        MVO     R0, $0202               ; the first value, kept
        JSR     R5, ops                 ; every operation, carry clear
        SETC
        JSR     R5, ops                 ; and set
        MVII    #$0030, R2              ; O and C set (for RLC/RRC ,2)
        RSWD    R2
        JSR     R5, ops
        JSR     R5, branches            ; every branch, flags from R1
        MVI     $0201, R5
        CMPI    #values_end, R5
        BNEQ    inner
        MVI     $0200, R4
        CMPI    #values_end, R4
        BNEQ    outer
        JSR     R5, memory              ; SDBD, address modes, J, stack
done:   B       done

;
;       ops : each operation of R1 on R0, the flags into R2, R0 restored ; carry in as on entry.
;
ops:    PSHR    R5
        GSWD    R3                      ; the flags on entry, for each op
        MACRO   op x
        MVI     $0202, R0
        RSWD    R3
        %x%
        GSWD    R2
        ENDM
        op      {ADDR R1, R0}
        op      {SUBR R1, R0}
        op      {CMPR R1, R0}
        op      {ANDR R1, R0}
        op      {XORR R1, R0}
        op      {MOVR R1, R0}
        op      {ADCR R0}
        op      {NEGR R0}
        op      {INCR R0}
        op      {DECR R0}
        op      {COMR R0}
        op      {TSTR R0}
        op      {SWAP R0}
        op      {SWAP R0, 2}
        op      {SLL R0}
        op      {SLL R0, 2}
        op      {RLC R0}
        op      {RLC R0, 2}
        op      {SLLC R0}
        op      {SLLC R0, 2}
        op      {SLR R0}
        op      {SLR R0, 2}
        op      {SAR R0}
        op      {SAR R0, 2}
        op      {RRC R0}
        op      {RRC R0, 2}
        op      {SARC R0}
        op      {SARC R0, 2}
        op      {ADDI #$1234, R0}
        op      {SUBI #$8001, R0}
        op      {CMPI #$7FFF, R0}
        op      {ANDI #$0FF0, R0}
        op      {XORI #$AAAA, R0}
        op      {ADD $0201, R0}
        op      {SUB $0201, R0}
        op      {CMP $0201, R0}
        op      {AND $0201, R0}
        op      {XOR $0201, R0}
        op      {RSWD R0}
        op      {CLRC}
        op      {SETC}
        PULR    R7

;
;       branches : the flags from R1 (and R0), then each condition.
;
branches:
        PSHR    R5
        MACRO   br x
        RSWD    R1
        %x%     @@taken
        MVII    #$0000, R3
        B       @@next
@@taken: MVII   #$0001, R3
@@next:
        RSWD    R0
        %x%     @@t2
        MVII    #$0000, R3
        B       @@n2
@@t2:   MVII    #$0001, R3
@@n2:
        ENDM
        br      B
        br      BC
        br      BOV
        br      BPL
        br      BEQ
        br      BLT
        br      BLE
        br      BUSC
        br      NOPP
        br      BNC
        br      BNOV
        br      BMI
        br      BNEQ
        br      BGE
        br      BGT
        br      BESC
        PULR    R7

;
;       memory : SDBD with each mode, MVO with each mode, the stack, J and JSR.
;
memory: PSHR    R5
        SDBD
        MVII    #$BEEF, R0
        MVII    #bytes, R4
        SDBD
        MVI@    R4, R1
        SDBD
        ADD@    R4, R1
        MVII    #bytes, R3
        SDBD
        MVI@    R3, R2
        MVII    #$0210, R4
        MVO@    R0, R4
        MVO@    R1, R4
        MVII    #$0210, R3
        MVI@    R3, R2
        MVII    #$0212, R5
        MVO@    R2, R5
        MVI     $0212, R0
        PSHR    R0
        PSHR    R1
        PULR    R2
        PULR    R3
        MVII    #$0300, R1
        MVO@    R1, R6
        MVI@    R6, R2
        J       jumped
        MVII    #$DEAD, R0
jumped: JSR     R4, sub4
        JSR     R5, sub5
        JSRD    R5, sub5
        PULR    R7
sub4:   MVII    #$0044, R0
        JR      R4
sub5:   MVII    #$0055, R0
        JR      R5

values: DECLE   $0000, $0001, $0002, $007F, $0080, $00FF, $0100, $1234
        DECLE   $5555, $7FFE, $7FFF, $8000, $8001, $AAAA, $FF00, $FFFE, $FFFF
values_end:
bytes:  DECLE   $00CD, $00AB, $0034, $0012

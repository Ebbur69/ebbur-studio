/* Written by hand in the processor's own language (assembler), where that is clearly faster than what the compiler makes. */
#define STR_(x) #x
#define XSTR(x) STR_(x)
#define ACTOR_SIZE 48

/* A figure larger than 32 pixels is several sprites. They are laid out column by column, and columns outside the screen are left out.
   In: a0 the sprite list, a1 x, d1 y, d2 and d3 width and height in tiles, d4 the picture with its flip bits, d5 the next link.
   Out: a0 and d5 moved on. */
asm(
"   .section .text.putBig,\"ax\"\n"
"   .even\n"
"putBig:\n"
"   btst    #11,%d4\n"
"   beq.s   1f\n"
"   move.w  %d2,%d6\n"                          /* mirrored: from the right to the left */
"   lsl.w   #3,%d6\n"
"   adda.w  %d6,%a1\n"
"1: moveq   #4,%d7\n"                           /* a column: four tiles wide, or what is left */
"   cmp.w   %d7,%d2\n"
"   bge.s   2f\n"
"   move.w  %d2,%d7\n"
"2: move.w  %d7,%d6\n"
"   lsl.w   #3,%d6\n"
"   btst    #11,%d4\n"
"   beq.s   3f\n"
"   suba.w  %d6,%a1\n"
"3: cmpa.w  #448,%a1\n"                         /* to the right of the screen? 128 + 320 */
"   bge     20f\n"
"   lea     (%a1,%d6.w),%a2\n"
"   cmpa.w  #128,%a2\n"                         /* to the left of it? */
"   ble     20f\n"
"   lsl.w   #2,%d7\n"
"   movea.w %d7,%a3\n"                          /* tiles in a whole sprite */
"   move.w  %d7,%d6\n"
"   subq.w  #1,%d6\n"                           /* its size: (wide - 1) * 4 + 3 */
"   move.w  %d1,%d0\n"
"   lea     32.w,%a2\n"
"   btst    #12,%d4\n"
"   beq.s   4f\n"
"   move.w  %d3,%d7\n"                          /* upside down: from the bottom up */
"   lsl.w   #3,%d7\n"
"   add.w   %d7,%d0\n"
"   sub.w   %a2,%d0\n"
"   lea     -32.w,%a2\n"
"4: move.w  %d3,%d7\n"
"   lsr.w   #2,%d7\n"
"   bra.s   6f\n"
"5: cmpi.b  #81,%d5\n"                          /* the video chip shows 80 */
"   bcc.s   30f\n"
"   move.w  %d0,(%a0)+\n"
"   move.b  %d6,(%a0)+\n"
"   move.b  %d5,(%a0)+\n"
"   move.w  %d4,(%a0)+\n"
"   move.w  %a1,(%a0)+\n"
"   addq.b  #1,%d5\n"
"   add.w   %a3,%d4\n"
"   add.w   %a2,%d0\n"
"6: dbra    %d7,5b\n"
"   moveq   #3,%d7\n"                           /* a lower one for the rest */
"   and.w   %d3,%d7\n"
"   beq.s   9f\n"
"   cmpi.b  #81,%d5\n"
"   bcc.s   30f\n"
"   btst    #12,%d4\n"
"   beq.s   7f\n"
"   move.w  %d1,%d0\n"
"7: subq.w  #4,%d6\n"
"   add.w   %d7,%d6\n"
"   move.w  %d0,(%a0)+\n"
"   move.b  %d6,(%a0)+\n"
"   move.b  %d5,(%a0)+\n"
"   move.w  %d4,(%a0)+\n"
"   move.w  %a1,(%a0)+\n"
"   addq.b  #1,%d5\n"
"   move.w  %a3,%d6\n"
"   lsr.w   #2,%d6\n"
"   subq.w  #1,%d7\n"
"8: add.w   %d6,%d4\n"
"   dbra    %d7,8b\n"
"9: btst    #11,%d4\n"
"   bne.s   10f\n"
"   lea     32(%a1),%a1\n"
"10:subq.w  #4,%d2\n"
"   bgt     1b\n"
"   rts\n"
"20:mulu.w  %d3,%d7\n"                          /* not seen: only past its picture */
"   add.w   %d7,%d4\n"
"   bra.s   9b\n"
"30:rts\n"
"   .text\n"
);

static inline u16 putBig(u16 n, u16 attr, s16 x, s16 y, u8 w, u8 h)
{
    register VDPSprite *p asm("a0") = sat;
    register s32 px asm("a1") = x;
    register s16 py asm("d1") = y;
    register u16 wide asm("d2") = w >> 3, high asm("d3") = h >> 3, pic asm("d4") = attr, link asm("d5") = n + 1;
    asm volatile("jsr putBig" : "+a"(p), "+a"(px), "+d"(wide), "+d"(pic), "+d"(link) : "d"(py), "d"(high)
                 : "d0", "d6", "d7", "a2", "a3", "cc", "memory");
    sat = p;
    return (u8)link - 1;
}

/* Where each actor is: looking it up takes half as long as multiplying by its size. */
asm(
"   .section .rodata.actorAt,\"a\"\n"
"   .even\n"
"actorAt:\n"
"   .set    k_, 0\n"
"   .rept   " XSTR(MAX_ACTORS) "\n"
"   .long   actors + k_\n"
"   .set    k_, k_ + " XSTR(ACTOR_SIZE) "\n"
"   .endr\n"
"   .text\n"
);
extern Actor *const actorAt[MAX_ACTORS];
_Static_assert(sizeof(Actor) == ACTOR_SIZE, "actorAt needs the right size");

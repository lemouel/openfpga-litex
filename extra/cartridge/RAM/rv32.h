/*
 * Copyright (c) 2025, Noel Lemouel
 */

#ifndef __RV32_H__
#define __RV32_H__

#define csrr(csr)\
   ({ unsigned int val;\
      __asm__ __volatile__ ( "csrr %0, " #csr" \n\t" \
                             "nop \n\t" \
                             : "=r" (val) \
                           ); \
    val;})

#define csrw(csr, rs1)\
   ({ __asm__ __volatile__ ( "csrrw x0, " #csr ", %0\n\t" \
                             "nop \n\t" \
                             : /* no output */ \
                             : "r" (rs1) \
                           ); \
   })

#endif   /* __RV32_H__ */

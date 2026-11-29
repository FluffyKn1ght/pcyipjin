/**
 * @file pce/cpu.h
 * @brief Emulates a HuC6280 CPU (MOS6502 variant)
 */

#ifndef _PCYIPJIN_PCE_CPU_H
#define _PCYIPJIN_PCE_CPU_H

#include "memory.h"
#include "stdbool.h"

typedef struct {
    bool c : 1; /**< Carry flag (unsigned overflow/underflow) */
    bool z : 1; /**< Zero flag (result == 0) */
    bool i : 1; /**< Interrupt Disable (no timer/IRQs if 1) */
    bool d : 1; /**< Decimal flag (ADC/SBC does decimal adjustment, +1 cycle) */
    bool b : 1; /**< Break flag (0 if IRQ2 occured, 1 if BRK occured) */
    bool t : 1; /**< Memory Operation flag (ADC/AND/OR/EOR write to zeropage offset X if 1, to A if
                   0) */
    bool v : 1; /**< Overflow flag (signed overflow/underflow) */
    bool n : 1; /**< Negative flag (set if bit 7 of ALU result is 1) */
} PCE_CPUStatus;

/**
 * @brief Represents a HuC6280 CPU (65C02 variant)
 */
typedef struct {
    union {
        struct {
            u8 acc; /**< Accumulator register (ACC) */
            u8 lh;  /**< Block transfer length high (LH). Paired with ACC to get a 16-bit value */

            u8 x;  /**< X register */
            u8 sh; /**< Block transfer source high (SH). Paired with X to get a 16-bit value */

            u8 y;  /**< Y register */
            u8 dh; /**< Block transfer destination high (DH). Paired with Y to get a 16-bit value */
        };

        u16 blt_length; /**< Block transfer length register pair (LH + ACC) */
        u16 blt_source; /**< Block transfer source register pair (SH + X) */
        u16 blt_dest;   /**< Block transfer destination register pair (DH + Y) */
    };

    u8 sp;  /**< Stack pointer */
    u16 pc; /**< Program counter */

    union {
        PCE_CPUStatus status; /**< Status register, as a CPUStatus bitfield */
        u8 p;                 /**< Status register, as a byte */
    };

    // TODO: Interrupt stuffs
    // TODO: Timer
    // TODO: I/O (K and O ports)

    u8 mpr[8]; /**< Mapping registers (MPR0-MPR7) */

    bool high_speed; /**< Whether the CPU is running at 7MHz high speed */

    bool _alu_discard;      /**< (internal) Whether the next ALU result should be discarded (i.e.
                               cmp/cpx/cpy) */
    bool _blt_alternate[2]; /**< (internal) Whether the alternating source/destination address will
                            be incremented or decremented */
    u8 _blt_alternate_idx : 1; /**< (internal) Which boolean to use in _blt_alternate */
} HuC6280;

/**
 * @brief Creates a new HuC6280 CPU instance
 *
 * @return The created HuC6280 instance
 */
HuC6280* pce_cpu_create();

/**
 * @brief Resets the CPU state.
 *
 * @param cpu The CPU to reset
 * @param mem The memory bus the CPU is connected to
 */
void pce_cpu_reset(HuC6280* cpu, PCEMemory* mem);

/**
 * @brief Destroys the provided CPU instance
 *
 * @param cpu The CPU to destroy
 */
void pce_cpu_destroy(HuC6280* cpu);

/**
 * @brief Advances the CPU by 1 instruction.
 *
 * @param cpu The CPU to step forward
 * @param mem The memory bus the CPU is connected to
 * @param sync_func The function to call to sync the system to the CPU
 * @param sync_arg The argument to pass to sync_func
 */
void pce_cpu_step(HuC6280* cpu, PCEMemory* mem, void (*sync_func)(void*), void* sync_arg);

#endif

#include "emulator.h"
#include "memory.h"
#include "pce/cpu.h"
#include "pce/vce.h"
#include "pce/vdc.h"
#include <stdio.h>
#include <stdlib.h>

static void _advance_emu(void* emuptr) {
    PCEEmulator* emu = (PCEEmulator*)emuptr;

    u16 clocks = emu->cpu->high_speed ? CPU_CLOCKDIV_HIGH : CPU_CLOCKDIV_LOW;

    // TODO: SuperGrafx support? (VPC)
    pce_vce_step(emu->vce, clocks, (PCE_DisplayChipOut (*)(void*))pce_vdc_step, emu->vdc);

    emu->cycles += clocks;
}

PCEEmulator* pce_emu_create(PCEConsoleFeatures features) {
    PCEEmulator* emu = calloc(1, sizeof(PCEEmulator));

    emu->features = features;

    emu->cpu = pce_cpu_create();
    emu->mem = pce_mem_create();

    emu->vce = pce_vce_create(PCE_VCE_OUTFMT_RGB888);
    emu->vdc = pce_vdc_create();

    pce_mem_attachdev(emu->mem, &(PCEBusDevice){.start_addr = MEM_HUC6260_START,
                                                .end_addr = MEM_HUC6260_END,
                                                .read = (BusReadFunc)pce_vce_read,
                                                .write = (BusWriteFunc)pce_vce_write,
                                                .free = (BusFreeFunc)NULL,
                                                .userdata = emu->vce});

    return emu;
}

void pce_emu_destroy(PCEEmulator* emu) {
    pce_vce_destroy(emu->vce);
    pce_vdc_destroy(emu->vdc);

    pce_mem_free(emu->mem);
    pce_cpu_destroy(emu->cpu);

    free(emu);
}

void pce_emu_reset(PCEEmulator* emu) {
    pce_vce_reset(emu->vce);
    pce_vdc_reset(emu->vdc);

    pce_cpu_reset(emu->cpu, emu->mem);

    emu->cycles = 0;
}

void pce_emu_step(PCEEmulator* emu) { pce_cpu_step(emu->cpu, emu->mem, _advance_emu, (void*)emu); }

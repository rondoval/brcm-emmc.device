#include <exec/types.h>
#include <exec/interrupts.h>
#include <proto/exec.h>
#include <proto/interrupt.h>
#include <libraries/interrupt.h>
#include <stdint.h>

#include "emmc.h"

/*
    Returns 1 if the interrupt was one that wait_for_interrupt() waits for, otherwise 0: on BCM2711 another SD
    controller shares the line.
*/
ULONG EMMC_InterruptHandler(REGARG(struct EMMCBase *EMMCBase, "a1"), REGARG(struct ExecBase *SysBase, "a6"))
{
    struct EMMCUnit *unit = EMMCBase->emmc_CurrentUnit;
    uint32_t irpts = rd32(EMMCBase->emmc_Regs, EMMC_INTERRUPT);

    if ((irpts & EMMCBase->emmc_IntMask) == 0)
        return 0;

    /* Mask interrupts again */
    wr32(EMMCBase->emmc_Regs, EMMC_IRPT_EN, 0);

    if (unit != NULL) {
        EMMCBase->emmc_LastInterrupt = irpts;
        Signal(unit->su_Unit.unit_MsgPort.mp_SigTask, 1 << unit->su_InterruptSignal);
    }

    return 1;
}

/*
    An interrupt server answers with the Z flag, clear if the interrupt was its own. The compiler may restore a
    register after it has set D0, which changes the flag, so it is set here.
*/
void EMMC_InterruptServer(void);

asm(
"       .text                       \n"
"       .even                       \n"
"       .globl _EMMC_InterruptServer\n"
"_EMMC_InterruptServer:             \n"
"       bsr.w _EMMC_InterruptHandler\n"
"       tst.l d0                    \n"
"       rts                         \n"
);

BOOL add_interrupt(struct EMMCBase *EMMCBase)
{
    struct ExecBase *SysBase = EMMCBase->emmc_SysBase;
    const struct DTInterrupt *interrupt = &EMMCBase->emmc_DTInterrupt;
    struct InterruptRoute route;
    LONG error;

    if (interrupt->controller == NULL)
        return FALSE;

    struct Library *InterruptBase = OpenLibrary(INTERRUPTNAME, INTERRUPT_VERSION);

    if (InterruptBase == NULL)
    {
        bug("[brcm-emmc] interrupt.library 2 not found\n");
        return FALSE;
    }

    EMMCBase->emmc_Interrupt.is_Node.ln_Type = NT_INTERRUPT;
    EMMCBase->emmc_Interrupt.is_Node.ln_Name = EMMCBase->emmc_Device.dd_Library.lib_Node.ln_Name;
    EMMCBase->emmc_Interrupt.is_Data = EMMCBase;
    EMMCBase->emmc_Interrupt.is_Code = (APTR)EMMC_InterruptServer;

    error = ResolveInterrupt(interrupt->controller, interrupt->specifier, interrupt->cells, &route);
    if (error == INTERR_OK)
        error = AddInterruptServer(route.ir_Number, route.ir_Flags, &EMMCBase->emmc_Interrupt);

    if (error != INTERR_OK)
    {
        bug("[brcm-emmc] No interrupt, error %ld\n", error);
        CloseLibrary(InterruptBase);
        return FALSE;
    }

    /* The library stays open, as the server stays */
    if (EMMCBase->emmc_Verbose > 0)
        bug("[brcm-emmc] Interrupt %ld flags %ld\n", route.ir_Number, route.ir_Flags);

    return TRUE;
}

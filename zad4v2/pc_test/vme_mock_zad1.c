/**************************************************************/
/* vme_mock_zad1.c                                            */
/* TYLKO do kompilacji na zwyklym PC (Linux) bez QNX.         */
/* Udaje funkcje z tsi148_api.c, ktore wymagaja serwera PCI   */
/* QNX. Na QNX tego pliku NIE uzywasz - wtedy kompiluje sie   */
/* Twoje prawdziwe tsi148_api.c.                              */
/**************************************************************/
#include <stdio.h>
#include <string.h>
#include "tsi148_api.h"

void Tsi148_Init(Tsi148_Device *d)
{
    if (d) memset(d, 0, sizeof(*d));
}

int32_t Tsi148_Find_Device(Tsi148_Device *d)
{
    if (d == NULL) return TSI148_ERROR_INVALID_PARAM;
    d->tsi148_vendor_id = TSI148_VENDOR_ID;
    d->tsi148_device_id = TSI148_DEVICE_ID;
    d->tsi148_qnx_irq   = 11;
    printf("[MOCK ZAD1] Tsi148_Find_Device: OK\n");
    return TSI148_SUCCESS;
}

int32_t Tsi148_Get_IRQ(Tsi148_Device *d, uint32_t *irq)
{
    if (d == NULL || irq == NULL) return TSI148_ERROR_INVALID_PARAM;
    *irq = d->tsi148_qnx_irq;
    return TSI148_SUCCESS;
}

int32_t Tsi148_Map(Tsi148_Device *d)
{
    if (d == NULL) return TSI148_ERROR_INVALID_PARAM;
    d->tsi148_mapped = 1;
    printf("[MOCK ZAD1] Tsi148_Map: OK\n");
    return TSI148_SUCCESS;
}

int32_t Tsi148_Close(Tsi148_Device *d)
{
    if (d == NULL) return TSI148_ERROR_INVALID_PARAM;
    d->tsi148_mapped = 0;
    printf("[MOCK ZAD1] Tsi148_Close\n");
    return TSI148_SUCCESS;
}

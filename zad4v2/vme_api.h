/**************************************************************/
/* vme_api.h                                                  */
/* Polaczenie zadania 4 z zadaniami 1-3.                      */
/*                                                            */
/* [ZAD1] - JEST: tsi148_api.h / tsi148_api.c (Twoje pliki,   */
/*          bez zmian). Zadanie 4 uzywa z nich:               */
/*            Tsi148_Device, Tsi148_Init, Tsi148_Find_Device, */
/*            Tsi148_Get_IRQ, Tsi148_Map, Tsi148_Close        */
/*          oraz kodow bledow TSI148_SUCCESS, TSI148_ERROR_*. */
/*                                                            */
/* [ZAD2], [ZAD3] - jeszcze ich nie ma, wiec ponizej sa       */
/*          proponowane deklaracje w tym samym stylu co ZAD1, */
/*          a ich MOCK jest w vme_mock_zad23.c. Kiedy napiszesz*/
/*          prawdziwe funkcje o tych nazwach, usun mock       */
/*          z Makefile.                                       */
/**************************************************************/
#ifndef VME_API_H
#define VME_API_H

#include <stdint.h>
#include "tsi148_api.h"       /* [ZAD1] */

/**************************************************************/
/* [ZAD2] int32_t Tsi148_Master_Window_A16(Tsi148_Device *,   */
/*              uint32_t, uint32_t, uint32_t,                 */
/*              volatile uint8_t **);                         */
/* Opis: ustawia okno wychodzace (OUTBOUND[nr]) PCI->VME      */
/*       w przestrzeni A16/D16 i mapuje je dla procesora.     */
/* Parametry wejsciowe:                                       */
/* - Tsi148_Device * - mostek zmapowany przez ZAD1;           */
/* - uint32_t - numer okna 0..7;                              */
/* - uint32_t - poczatkowy adres VME A16;                     */
/* - uint32_t - rozmiar okna w bajtach;                       */
/* Parametry wyjsciowe:                                       */
/* - volatile uint8_t ** - adres wirtualny poczatku okna;     */
/* Wartosc zwracana:                                          */
/* - int32_t - TSI148_SUCCESS lub kod bledu;                  */
/**************************************************************/
int32_t Tsi148_Master_Window_A16(Tsi148_Device *dev, uint32_t window,
                                 uint32_t vme_addr, uint32_t size,
                                 volatile uint8_t **virt);

/**************************************************************/
/* [ZAD2] int32_t Tsi148_Master_Window_Close(Tsi148_Device *, */
/*                                           uint32_t);       */
/* Opis: wylacza okno i usuwa jego mapowanie.                 */
/**************************************************************/
int32_t Tsi148_Master_Window_Close(Tsi148_Device *dev, uint32_t window);

/* funkcja wolana przez watek przerwan z ZAD3 po IACK */
typedef void (*vme_irq_handler_t)(void *arg);

/**************************************************************/
/* [ZAD3] int32_t Tsi148_IRQ_Connect(Tsi148_Device *, uint8_t,*/
/*                     uint8_t, vme_irq_handler_t, void *);   */
/* Opis: rejestruje funkcje obslugi dla pary (poziom, wektor).*/
/*       Watek przerwan z ZAD3 po odczycie wektora z VIACKx   */
/*       wola ja w kontekscie watku (nie w ISR).              */
/**************************************************************/
int32_t Tsi148_IRQ_Connect(Tsi148_Device *dev, uint8_t level, uint8_t vector,
                           vme_irq_handler_t handler, void *arg);

/**************************************************************/
/* [ZAD3] Tsi148_IRQ_Enable / Tsi148_IRQ_Disable              */
/* Opis: wlacza / wylacza linie IRQ1..7 (INTEN/INTEO).        */
/**************************************************************/
int32_t Tsi148_IRQ_Enable(Tsi148_Device *dev, uint8_t level);
int32_t Tsi148_IRQ_Disable(Tsi148_Device *dev, uint8_t level);

/**************************************************************/
/* [ZAD3] Tsi148_IRQ_Thread_Start / Tsi148_IRQ_Thread_Stop    */
/* Opis: start/stop watku obslugi przerwania sprzetowego      */
/*       (InterruptAttachEvent/InterruptWait na IRQ z         */
/*       Tsi148_Get_IRQ, odczyt VIACKx, wywolanie funkcji).   */
/**************************************************************/
int32_t Tsi148_IRQ_Thread_Start(Tsi148_Device *dev);
void    Tsi148_IRQ_Thread_Stop(Tsi148_Device *dev);

#endif

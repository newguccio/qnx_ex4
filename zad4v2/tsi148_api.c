#include "tsi148_api.h"

#include <string.h>
#include <sys/mman.h>
#include <stdint.h>
#include <errno.h>

/***************************************************************/
/* int Tsi148_Register_Address_Valid(const Tsi148_Device *,    */
/*                                  const volatile uint32_t *);*/
/* Opis: Sprawdza, czy podany adres rejestru znajduje siê      */
/*       w obszarze zmapowanej pamiêci mostka TSI148 oraz czy  */
/*       jest prawid³owo wyrównany.                            */
/* Parametry wejœciowe:                                        */
/* - const Tsi148_Device * – wskaŸnik do struktury urz¹dzenia; */
/* - const volatile uint32_t * – adres sprawdzanego rejestru;  */
/* Parametry wyjœciowe:                                        */
/* - brak.                                                     */
/* Wartoœæ zwracana:                                           */
/* - int – 1, jeœli adres jest prawid³owy;                     */
/*         0, jeœli adres jest nieprawid³owy.                  */
/***************************************************************/
static int Tsi148_Register_Address_Valid(
    const Tsi148_Device* device,
    const volatile uint32_t* register_address)
{
    uintptr_t base;
    uintptr_t address;
    uintptr_t end;

    if (device == NULL || register_address == NULL || device->tsi148_mapping_base == NULL)
        return 0;

    base = (uintptr_t)device->tsi148_mapping_base;
    address = (uintptr_t)register_address;
    if (base > UINTPTR_MAX - (uintptr_t)TSI148_CRG_SIZE)
        return 0;
    end = base + (uintptr_t)TSI148_CRG_SIZE;

    if ((address & (sizeof(uint32_t) - 1U)) != 0U)
        return 0;
    if (address < base || address > end - sizeof(uint32_t))
        return 0;

    return 1;
}

/**************************************************************/
/* void Tsi148_Init(Tsi148_Device *);                          */
/* Opis: Inicjalizuje strukturê urz¹dzenia TSI148 poprzez      */
/*       wyzerowanie wszystkich jej pól.                       */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia,       */
/*   która ma zostaæ zainicjalizowana.                         */
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – zainicjalizowana struktura urz¹dzenia.  */
/* Wartoœæ zwracana:                                           */
/* - void – funkcja nie zwraca ¿adnej wartoœci.                */
/**************************************************************/
void Tsi148_Init(Tsi148_Device* tsi148_device)
{
    if (tsi148_device != NULL)
        memset(tsi148_device, 0, sizeof(*tsi148_device));
}

/**************************************************************/
/* int32_t Tsi148_Find_Device(Tsi148_Device *);                */
/* Opis: Wyszukuje urz¹dzenie TSI148 na magistrali PCI na      */
/*       podstawie identyfikatorów producenta i urz¹dzenia.    */
/*       Nawi¹zuje po³¹czenie z serwerem PCI oraz urz¹dzeniem. */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do zainicjalizowanej struktury */
/*   urz¹dzenia, w której zostan¹ zapisane informacje o TSI148.*/
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – struktura zawieraj¹ca uchwyty PCI,      */
/*   identyfikatory urz¹dzenia, adresy bazowe oraz informacje  */
/*   o lokalizacji urz¹dzenia na magistrali PCI.               */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – operacja zakoñczona powodzeniem;         */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr lub   */
/*                                nieprawid³owy stan struktury;*/
/*   TSI148_ERROR_PCI – b³¹d po³¹czenia z serwerem PCI;        */
/*   TSI148_ERROR_NOT_FOUND – nie znaleziono urz¹dzenia TSI148.*/
/**************************************************************/
int32_t Tsi148_Find_Device(Tsi148_Device* tsi148_device)
{
    struct pci_dev_info pci_info;
    void* pci_device_handle;
    int pci_attach_result;

    if (tsi148_device == NULL)
        return TSI148_ERROR_INVALID_PARAM;

    /* The structure must be initialized and closed before a new search. */
    if (tsi148_device->tsi148_pci_handle != NULL ||
        tsi148_device->tsi148_pci_server_attached || tsi148_device->tsi148_mapped)
        return TSI148_ERROR_INVALID_PARAM;

    memset(&pci_info, 0, sizeof(pci_info));

    pci_attach_result = pci_attach(0);
    if (pci_attach_result < 0)
        return TSI148_ERROR_PCI;

    tsi148_device->tsi148_pci_server_handle = (unsigned)pci_attach_result;
    tsi148_device->tsi148_pci_server_attached = 1;

    pci_info.VendorId = TSI148_VENDOR_ID;
    pci_info.DeviceId = TSI148_DEVICE_ID;

    pci_device_handle = pci_attach_device(
        NULL,
        0,
        0,
        &pci_info);

    if (pci_device_handle == NULL) {
        pci_detach(tsi148_device->tsi148_pci_server_handle);
        tsi148_device->tsi148_pci_server_handle = 0U;
        tsi148_device->tsi148_pci_server_attached = 0;
        return TSI148_ERROR_NOT_FOUND;
    }

    tsi148_device->tsi148_pci_handle = pci_device_handle;
    tsi148_device->tsi148_vendor_id = pci_info.VendorId;
    tsi148_device->tsi148_device_id = pci_info.DeviceId;

    tsi148_device->tsi148_bar0_is_memory =
        PCI_IS_MEM(pci_info.PciBaseAddress[0]) ? 1 : 0;

    tsi148_device->tsi148_pci_base_address =
        (uint64_t)PCI_MEM_ADDR(pci_info.PciBaseAddress[0]);
    tsi148_device->tsi148_cpu_base_address =
        (uint64_t)PCI_MEM_ADDR(pci_info.CpuBaseAddress[0]);
    tsi148_device->tsi148_memory_size = 0x1000;

    tsi148_device->tsi148_qnx_irq = pci_info.Irq;
    tsi148_device->tsi148_bus_number = pci_info.BusNumber;
    tsi148_device->tsi148_dev_func = pci_info.DevFunc;

    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Read_PCI_Config32(Tsi148_Device *,           */
/*                                  uint32_t, uint32_t *);     */
/* Opis: Odczytuje 32-bitow¹ wartoœæ z wybranego rejestru      */
/*       przestrzeni konfiguracyjnej urz¹dzenia PCI.           */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* - uint32_t – przesuniêcie (offset) rejestru w przestrzeni   */
/*   konfiguracyjnej PCI;                                      */
/* Parametry wyjœciowe:                                        */
/* - uint32_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisana odczytana wartoœæ 32-bitowa.                     */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owe parametry lub  */
/*                                nieprawid³owy offset;        */
/*   TSI148_ERROR_PCI – urz¹dzenie nie jest dostêpne lub       */
/*                      wyst¹pi³ b³¹d odczytu PCI.             */
/**************************************************************/
int32_t Tsi148_Read_PCI_Config32(
    Tsi148_Device* tsi148_device,
    uint32_t config_offset,
    uint32_t* config_value)
{
    int pci_result;

    if (tsi148_device == NULL || config_value == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    if (tsi148_device->tsi148_pci_handle == NULL)
        return TSI148_ERROR_PCI;
    if ((config_offset & 0x03U) != 0U || config_offset > 0xFCU)
        return TSI148_ERROR_INVALID_PARAM;

    pci_result = pci_read_config(
        tsi148_device->tsi148_pci_handle,
        config_offset,
        1U,
        sizeof(uint32_t),
        config_value);

    if (pci_result != PCI_SUCCESS)
        return TSI148_ERROR_PCI;

    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Get_PCI_Base_Address(Tsi148_Device *,        */
/*                                     uint64_t *);            */
/* Opis: Odczytuje 64-bitowy adres bazowy PCI mostka TSI148    */
/*       z rejestrów konfiguracyjnych MBARL i MBARU.           */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* Parametry wyjœciowe:                                        */
/* - uint64_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisany odczytany adres bazowy PCI;                      */
/* - Tsi148_Device * – struktura urz¹dzenia z zaktualizowanym  */
/*   polem tsi148_pci_base_address.                            */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   pozosta³e kody – b³êdy przekazane z funkcji               */
/*   Tsi148_Read_PCI_Config32.                                 */
/**************************************************************/
int32_t Tsi148_Get_PCI_Base_Address(
    Tsi148_Device* tsi148_device,
    uint64_t* pci_base_address)
{
    uint32_t mbarl_value;
    uint32_t mbaru_value;
    int32_t result;

    if (tsi148_device == NULL || pci_base_address == NULL)
        return TSI148_ERROR_INVALID_PARAM;

    result = Tsi148_Read_PCI_Config32(tsi148_device, TSI148_PCI_MBARL, &mbarl_value);
    if (result != TSI148_SUCCESS)
        return result;

    result = Tsi148_Read_PCI_Config32(tsi148_device, TSI148_PCI_MBARU, &mbaru_value);
    if (result != TSI148_SUCCESS)
        return result;

    *pci_base_address = ((uint64_t)mbaru_value << 32) |
        (uint64_t)(mbarl_value & 0xFFFFF000U);
    tsi148_device->tsi148_pci_base_address = *pci_base_address;

    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Get_IRQ(Tsi148_Device *, uint32_t *);        */
/* Opis: Odczytuje informacje o przerwaniu przypisanym         */
/*       urz¹dzeniu TSI148 oraz zwraca numer przerwania        */
/*       przydzielony przez system QNX.                        */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* Parametry wyjœciowe:                                        */
/* - uint32_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisany numer przerwania;                                */
/* - Tsi148_Device * – aktualizowane informacje o konfiguracji */
/*   przerwañ PCI, linii przerwania i pinie przerwania.        */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   TSI148_ERROR_PCI – brak uchwytu urz¹dzenia PCI lub b³¹d   */
/*                      odczytu konfiguracji PCI;              */
/*   TSI148_ERROR_IRQ_UNAVAILABLE – brak dostêpnego przerwania.*/
/**************************************************************/
int32_t Tsi148_Get_IRQ(Tsi148_Device* tsi148_device, uint32_t* irq_value)
{
    uint32_t interrupt_config;
    int32_t result;

    if (tsi148_device == NULL || irq_value == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    if (tsi148_device->tsi148_pci_handle == NULL)
        return TSI148_ERROR_PCI;

    result = Tsi148_Read_PCI_Config32(
        tsi148_device, TSI148_PCI_INTERRUPT, &interrupt_config);
    if (result != TSI148_SUCCESS)
        return result;

    tsi148_device->tsi148_pci_config_interrupt = interrupt_config;
    tsi148_device->tsi148_pci_interrupt_line = (uint8_t)(interrupt_config & 0xFFU);
    tsi148_device->tsi148_interrupt_pin = (uint8_t)((interrupt_config >> 8) & 0xFFU);

    /* QNX uses 0xFF to report that no usable interrupt was assigned. */
    if (tsi148_device->tsi148_qnx_irq == 0xFFU ||
        tsi148_device->tsi148_qnx_irq == UINT32_MAX)
        return TSI148_ERROR_IRQ_UNAVAILABLE;

    *irq_value = tsi148_device->tsi148_qnx_irq;
    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Map(Tsi148_Device *);                        */
/* Opis: Mapuje obszar pamiêci rejestrów mostka TSI148 do      */
/*       przestrzeni adresowej procesu, umo¿liwiaj¹c dostêp    */
/*       do rejestrów urz¹dzenia.                              */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148,*/
/*   zawieraj¹cej adres bazowy CPU oraz rozmiar pamiêci.       */
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – struktura z zapisanym adresem mapowania,*/
/*   wskaŸnikiem do mapy rejestrów i informacj¹ o mapowaniu.   */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – mapowanie zakoñczone powodzeniem;        */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   TSI148_ERROR_ALREADY_MAPPED – pamiêæ jest ju¿ zmapowana;  */
/*   TSI148_ERROR_MAPPING – b³¹d mapowania pamiêci;            */
/*   TSI148_ERROR_WRONG_SIZE – nieprawid³owy rozmiar obszaru.  */
/**************************************************************/
int32_t Tsi148_Map(Tsi148_Device* tsi148_device)
{
    void* mapped_address;
    off_t map_offset;

    if (tsi148_device == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    tsi148_device->tsi148_last_errno = 0;
    if (tsi148_device->tsi148_mapped)
        return TSI148_ERROR_ALREADY_MAPPED;

    if (!tsi148_device->tsi148_bar0_is_memory)
        return TSI148_ERROR_MAPPING;
    if (tsi148_device->tsi148_memory_size < TSI148_CRG_SIZE)
        return TSI148_ERROR_WRONG_SIZE;

    map_offset = (off_t)tsi148_device->tsi148_cpu_base_address;
    if (map_offset < 0 || (uint64_t)map_offset != tsi148_device->tsi148_cpu_base_address)
        return TSI148_ERROR_MAPPING;

    mapped_address = mmap_device_memory(
        NULL,
        TSI148_CRG_SIZE,
        PROT_READ | PROT_WRITE | PROT_NOCACHE,
        0,
        map_offset);

    if (mapped_address == MAP_FAILED) {
        tsi148_device->tsi148_last_errno = errno;
        return TSI148_ERROR_MAPPING;
    }

    tsi148_device->tsi148_mapping_base = mapped_address;
    tsi148_device->tsi148_registers = (volatile Tsi148_Register_Map*)mapped_address;
    tsi148_device->tsi148_mapped = 1;

    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Unmap(Tsi148_Device *);                      */
/* Opis: Usuwa mapowanie obszaru pamiêci rejestrów mostka      */
/*       TSI148 z przestrzeni adresowej procesu.               */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148,*/
/*   której obszar pamiêci ma zostaæ odmapowany.               */
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – struktura z wyzerowanymi wskaŸnikami    */
/*   mapowania oraz informacj¹ o jego usuniêciu.               */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odmapowanie zakoñczone powodzeniem;      */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   TSI148_ERROR_NOT_MAPPED – obszar nie jest zmapowany;      */
/*   TSI148_ERROR_MAPPING – b³¹d usuwania mapowania pamiêci.   */
/**************************************************************/
int32_t Tsi148_Unmap(Tsi148_Device* tsi148_device)
{
    if (tsi148_device == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    if (!tsi148_device->tsi148_mapped || tsi148_device->tsi148_mapping_base == NULL)
        return TSI148_ERROR_NOT_MAPPED;

    if (munmap_device_memory(tsi148_device->tsi148_mapping_base, TSI148_CRG_SIZE) != 0)
    {
        tsi148_device->tsi148_last_errno = errno;
        return TSI148_ERROR_MAPPING;
    }

    tsi148_device->tsi148_last_errno = 0;
    tsi148_device->tsi148_mapping_base = NULL;
    tsi148_device->tsi148_registers = NULL;
    tsi148_device->tsi148_mapped = 0;
    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Read32(Tsi148_Device *,                      */
/*                       volatile uint32_t *, uint32_t *);     */
/* Opis: Odczytuje 32-bitow¹ wartoœæ z rejestru mostka TSI148. */
/*       Przed odczytem sprawdza poprawnoœæ adresu rejestru.   */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* - volatile uint32_t * – adres rejestru, z którego zostanie  */
/*   odczytana wartoœæ.                                        */
/* Parametry wyjœciowe:                                        */
/* - uint32_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisana odczytana wartoœæ rejestru.                      */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr lub   */
/*                                adres rejestru;              */
/*   TSI148_ERROR_NOT_MAPPED – pamiêæ rejestrów nie jest       */
/*                             zmapowana.                      */
/**************************************************************/
int32_t Tsi148_Read32(
    Tsi148_Device* tsi148_device,
    volatile uint32_t* register_address,
    uint32_t* register_value)
{
    if (tsi148_device == NULL || register_value == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    if (!tsi148_device->tsi148_mapped || tsi148_device->tsi148_registers == NULL)
        return TSI148_ERROR_NOT_MAPPED;
    if (!Tsi148_Register_Address_Valid(tsi148_device, register_address))
        return TSI148_ERROR_INVALID_PARAM;

    *register_value = *register_address;
    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Write32(Tsi148_Device *,                     */
/*                        volatile uint32_t *, uint32_t);      */
/* Opis: Zapisuje 32-bitow¹ wartoœæ do wskazanego rejestru     */
/*       mostka TSI148. Przed zapisem sprawdza poprawnoœæ      */
/*       adresu rejestru.                                      */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* - volatile uint32_t * – adres rejestru, do którego zostanie */
/*   zapisana wartoœæ;                                         */
/* - uint32_t – 32-bitowa wartoœæ przeznaczona do zapisu.      */
/* Parametry wyjœciowe:                                        */
/* - brak.                                                     */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – zapis zakoñczony powodzeniem;            */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr lub   */
/*                                adres rejestru;              */
/*   TSI148_ERROR_NOT_MAPPED – pamiêæ rejestrów nie jest       */
/*                             zmapowana.                      */
/**************************************************************/
int32_t Tsi148_Write32(
    Tsi148_Device* tsi148_device,
    volatile uint32_t* register_address,
    uint32_t register_value)
{
    if (tsi148_device == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    if (!tsi148_device->tsi148_mapped || tsi148_device->tsi148_registers == NULL)
        return TSI148_ERROR_NOT_MAPPED;
    if (!Tsi148_Register_Address_Valid(tsi148_device, register_address))
        return TSI148_ERROR_INVALID_PARAM;

    *register_address = register_value;
    return TSI148_SUCCESS;
}

/**************************************************************/
/* int32_t Tsi148_Close(Tsi148_Device *);                      */
/* Opis: Zamyka dostêp do urz¹dzenia TSI148. Usuwa mapowanie   */
/*       pamiêci rejestrów, od³¹cza urz¹dzenie PCI oraz        */
/*       od³¹cza serwer PCI.                                   */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148,*/
/*   której zasoby maj¹ zostaæ zwolnione.                      */
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – struktura z wyzerowanymi uchwytami      */
/*   i wskaŸnikami zwolnionych zasobów.                        */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – zamkniêcie zakoñczone powodzeniem;       */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   pozosta³e kody – b³êdy przekazane z funkcji Tsi148_Unmap. */
/**************************************************************/
int32_t Tsi148_Close(Tsi148_Device* tsi148_device)
{
    int32_t result;

    if (tsi148_device == NULL)
        return TSI148_ERROR_INVALID_PARAM;

    if (tsi148_device->tsi148_mapped) {
        result = Tsi148_Unmap(tsi148_device);
        if (result != TSI148_SUCCESS)
            return result;
    }

    if (tsi148_device->tsi148_pci_handle != NULL) {
        pci_detach_device(tsi148_device->tsi148_pci_handle);
        tsi148_device->tsi148_pci_handle = NULL;
    }

    if (tsi148_device->tsi148_pci_server_attached) {
        pci_detach(tsi148_device->tsi148_pci_server_handle);
        tsi148_device->tsi148_pci_server_handle = 0U;
        tsi148_device->tsi148_pci_server_attached = 0;
    }

    return TSI148_SUCCESS;
}
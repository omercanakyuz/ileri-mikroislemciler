
#include <stdint.h>
#include <stdbool.h>

#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

// Pin tanimlari
#define KIRMIZI_LED GPIO_PIN_1
#define SW1         GPIO_PIN_4
#define SW2         GPIO_PIN_0

// Sure sinirlari
#define ADIM_MS 100
#define MIN_MS  100
#define MAX_MS  2000

// Baslangic suresi
volatile uint32_t sure_ms = 500;

// Butonlarin onceki ve kararli durumlari
// 1 = birakilmis, 0 = basili
uint8_t sw1_son = 1;
uint8_t sw2_son = 1;

uint8_t sw1_kararli = 1;
uint8_t sw2_kararli = 1;

// Debounce sayaclari
uint8_t sw1_sayac = 0;
uint8_t sw2_sayac = 0;

// Milisaniye bekleme
void bekle_ms(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

// Butonlari kontrol etme
void Butonlari_Kontrol_Et(void)
{
    uint8_t sw1_durum;
    uint8_t sw2_durum;

    // Butonlari oku
    sw1_durum = (GPIOPinRead(GPIO_PORTF_BASE, SW1) != 0);
    sw2_durum = (GPIOPinRead(GPIO_PORTF_BASE, SW2) != 0);

    // SW1 kontrolu
    if (sw1_durum != sw1_son)
    {
        sw1_son = sw1_durum;
        sw1_sayac = 0;
    }
    else if (sw1_durum != sw1_kararli)
    {
        sw1_sayac++;

        // 20 ms kararli durum kontrolu
        if (sw1_sayac >= 2)
        {
            sw1_kararli = sw1_durum;

            // Yeni basisa tepki ver
            if (sw1_kararli == 0)
            {
                if (sure_ms < MAX_MS)
                {
                    sure_ms += ADIM_MS;
                }
            }
        }
    }

    // SW2 kontrolu
    if (sw2_durum != sw2_son)
    {
        sw2_son = sw2_durum;
        sw2_sayac = 0;
    }
    else if (sw2_durum != sw2_kararli)
    {
        sw2_sayac++;

        // 20 ms kararli durum kontrolu
        if (sw2_sayac >= 2)
        {
            sw2_kararli = sw2_durum;

            // Yeni basisa tepki ver
            if (sw2_kararli == 0)
            {
                if (sure_ms > MIN_MS)
                {
                    sure_ms -= ADIM_MS;
                }
            }
        }
    }
}

// Beklerken her 10 ms'de butonlari oku
void Bekle_ve_Dinle(uint32_t ms)
{
    uint32_t gecen = 0;
    uint32_t adim;

    while (gecen < ms)
    {
        adim = ms - gecen;

        if (adim > 10)
        {
            adim = 10;
        }

        bekle_ms(adim);

        Butonlari_Kontrol_Et();

        gecen += adim;
    }
}

int main(void)
{
    // Sistem saatini 40 MHz yap
    SysCtlClockSet(SYSCTL_SYSDIV_5 |
                   SYSCTL_USE_PLL |
                   SYSCTL_XTAL_16MHZ |
                   SYSCTL_OSC_MAIN);

    // GPIOF portunu aktif et
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF))
    {
    }

    // PF0 kilidini ac
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;

    HWREG(GPIO_PORTF_BASE + GPIO_O_CR) |= SW2;

    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = 0;

    // Kirmizi LED cikis
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, KIRMIZI_LED);

    // SW1 ve SW2 giris
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, SW1 | SW2);

    // Dahili pull-up direnclerini aktif et
    GPIOPadConfigSet(GPIO_PORTF_BASE,
                     SW1 | SW2,
                     GPIO_STRENGTH_2MA,
                     GPIO_PIN_TYPE_STD_WPU);

    // LED baslangicta sonuk
    GPIOPinWrite(GPIO_PORTF_BASE, KIRMIZI_LED, 0);

    // Ana program dongusu
    while (1)
    {
        // Kirmizi LED'i yak
        GPIOPinWrite(GPIO_PORTF_BASE,
                     KIRMIZI_LED,
                     KIRMIZI_LED);

        // Yanarken butonlari kontrol et
        Bekle_ve_Dinle(sure_ms);

        // Kirmizi LED'i sondur
        GPIOPinWrite(GPIO_PORTF_BASE,
                     KIRMIZI_LED,
                     0);

        // Sonukken butonlari kontrol et
        Bekle_ve_Dinle(sure_ms);
    }
}

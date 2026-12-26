#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"
#include "driverlib/uart.h"
#include "driverlib/pin_map.h"
#include "driverlib/adc.h"

// LCD Pinleri (Port B)
#define LCD_PORT   GPIO_PORTB_BASE
#define LCD_RS     GPIO_PIN_0
#define LCD_E      GPIO_PIN_1
#define LCD_D4_D7  (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

volatile uint8_t saat = 0, dakika = 0, saniye = 0;
volatile uint8_t tickSayac = 0;
volatile bool birSaniyeGecti = false;
volatile bool kaymaZamani = false;

char altSatirMetin[65] = "OMERCAN";
uint8_t kaymaIndeks = 0;

// --- Gecikmeler (40 MHz saat hızına göre) ---
void delayMs(uint32_t ms) {
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

void delayUs(uint32_t us) {
    SysCtlDelay((SysCtlClockGet() / 3000000) * us);
}

// --- 4-Bit LCD Fonksiyonları ---
void LCD_NibbleGonder(uint8_t nibble) {
    GPIOPinWrite(LCD_PORT, LCD_D4_D7, (nibble << 4) & 0xF0);
    GPIOPinWrite(LCD_PORT, LCD_E, LCD_E);
    delayUs(50);
    GPIOPinWrite(LCD_PORT, LCD_E, 0);
    delayUs(50);
}

void LCD_Komut(uint8_t komut) {
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_NibbleGonder(komut >> 4);
    LCD_NibbleGonder(komut & 0x0F);
    if (komut < 4) delayMs(2);
    else delayUs(100);
}

void LCD_Veri(uint8_t veri) {
    GPIOPinWrite(LCD_PORT, LCD_RS, LCD_RS);
    LCD_NibbleGonder(veri >> 4);
    LCD_NibbleGonder(veri & 0x0F);
    delayUs(100);
}

void LCD_Baslat(void) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB));
    GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_D4_D7);

    delayMs(20);
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_NibbleGonder(0x03); delayMs(5);
    LCD_NibbleGonder(0x03); delayUs(200);
    LCD_NibbleGonder(0x03); delayUs(200);
    LCD_NibbleGonder(0x02); // 4-bit mod

    LCD_Komut(0x28); // 4-bit, 2 satır
    LCD_Komut(0x0C); // Ekran açık, imleç kapalı
    LCD_Komut(0x06); // Sağa kaydır
    LCD_Komut(0x01); // Temizle
    delayMs(2);
}

void LCD_Git(uint8_t satir, uint8_t sutun) {
    uint8_t adres = (satir == 1) ? (0x80 + sutun - 1) : (0xC0 + sutun - 1);
    LCD_Komut(adres);
}

void LCD_Yaz(const char *str) {
    while (*str) {
        LCD_Veri(*str++);
    }
}

void LCD_AltSatirGuncelle(void) {
    char pencere[17];
    uint8_t uzunluk = strlen(altSatirMetin);

    if (uzunluk <= 16) {
        snprintf(pencere, sizeof(pencere), "%-16s", altSatirMetin);
    } else {
        // 16 karakterden uzunsa sonuna 3 boşluk ekleyip sola kaydır
        uint8_t toplam = uzunluk + 3;
        int i;
        for (i = 0; i < 16; i++) {
            uint8_t pos = (kaymaIndeks + i) % toplam;
            pencere[i] = (pos < uzunluk) ? altSatirMetin[pos] : ' ';
        }
        pencere[16] = '\0';
        kaymaIndeks = (kaymaIndeks + 1) % toplam;
    }

    LCD_Git(2, 1);
    LCD_Yaz(pencere);
}

// --- UART0 (PA0/PA1, 9600 Baud) ---
void UART0_Baslat(void) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0));

    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
                        (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE));
}

void UART0_MetinGonder(const char *str) {
    while (*str) {
        UARTCharPut(UART0_BASE, *str++);
    }
}

// --- ADC0 (Dahili Sıcaklık Sensörü + Donanımsal Ortalama) ---
void ADC0_Baslat(void) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0));

    ADCSequenceDisable(ADC0_BASE, 3);
    ADCSequenceConfigure(ADC0_BASE, 3, ADC_TRIGGER_PROCESSOR, 0);
    ADCSequenceStepConfigure(ADC0_BASE, 3, 0, ADC_CTL_TS | ADC_CTL_IE | ADC_CTL_END);
    ADCHardwareOversampleConfigure(ADC0_BASE, 64); // Titremeyi azaltır
    ADCSequenceEnable(ADC0_BASE, 3);
    ADCIntClear(ADC0_BASE, 3);
}

uint8_t ADC_4BitOku(void) {
    uint32_t adcHam = 0;
    ADCIntClear(ADC0_BASE, 3);
    ADCProcessorTrigger(ADC0_BASE, 3);
    while(!ADCIntStatus(ADC0_BASE, 3, false));
    ADCSequenceDataGet(ADC0_BASE, 3, &adcHam);

    // Dahili sensörde parmak ısısıyla 0..15 değişimi net görmek için ölçekleme
    int32_t olcekli = ((int32_t)adcHam - 1750) / 20;
    if (olcekli < 0) olcekli = 0;
    if (olcekli > 15) olcekli = 15;
    return (uint8_t)olcekli;
}

// --- 500 ms Timer0 Kesmesi (Kaydırma 500 ms, Saat 2x500 ms = 1 sn) ---
void Timer0IntHandler(void) {
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    kaymaZamani = true;

    tickSayac++;
    if (tickSayac >= 2) {
        tickSayac = 0;
        saniye++;
        if (saniye >= 60) {
            saniye = 0;
            dakika++;
            if (dakika >= 60) {
                dakika = 0;
                saat++;
                if (saat >= 24) saat = 0;
            }
        }
        birSaniyeGecti = true;
    }
}

void Timer0_Baslat(void) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0));

    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, (SysCtlClockGet() / 2) - 1); // 500 ms

    TimerIntRegister(TIMER0_BASE, TIMER_A, Timer0IntHandler);
    IntEnable(INT_TIMER0A);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    IntMasterEnable();
    TimerEnable(TIMER0_BASE, TIMER_A);
}

// --- PC'den Gelen Veriyi İşleme ---
void UART_VeriKontrol(void) {
    if (!UARTCharsAvail(UART0_BASE)) return;

    char ilk = UARTCharGet(UART0_BASE);

    if (ilk == '#') {
        char buf[9];
        int i;
        for (i = 0; i < 8; i++) {
            buf[i] = UARTCharGet(UART0_BASE);
        }
        buf[8] = '\0';

        saat   = (buf[0] - '0') * 10 + (buf[1] - '0');
        dakika = (buf[3] - '0') * 10 + (buf[4] - '0');
        saniye = (buf[6] - '0') * 10 + (buf[7] - '0');
        birSaniyeGecti = true;
    }
    else if (ilk == '*') {
        int i = 0;
        while (1) {
            char c = UARTCharGet(UART0_BASE);
            if (c == '\n' || c == '\r') break;
            if (i < 64) {
                altSatirMetin[i++] = c;
            }
        }
        altSatirMetin[i] = '\0';
        kaymaIndeks = 0;
        LCD_AltSatirGuncelle();
    }
}

int main(void) {
    // 40 MHz Sistem Saati
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);

    LCD_Baslat();
    UART0_Baslat();
    ADC0_Baslat();
    Timer0_Baslat();

    LCD_AltSatirGuncelle();

    char lcdSatir1[17];
    char uartPaket[24];

    while (1) {
        UART_VeriKontrol();

        if (kaymaZamani) {
            kaymaZamani = false;
            if (strlen(altSatirMetin) > 16) {
                LCD_AltSatirGuncelle();
            }
        }

        if (birSaniyeGecti) {
            birSaniyeGecti = false;

            uint8_t adcDeger = ADC_4BitOku();

            // 1. LCD üst satır: Saat + 4-bit ADC (Sabit)
            snprintf(lcdSatir1, sizeof(lcdSatir1), "%02d:%02d:%02d  ADC:%02d",
                     saat, dakika, saniye, adcDeger);
            LCD_Git(1, 1);
            LCD_Yaz(lcdSatir1);

            // 2. C# arayüzüne saat ve 4-bit ADC gönder
            snprintf(uartPaket, sizeof(uartPaket), "%02d:%02d:%02d;%02d\n",
                     saat, dakika, saniye, adcDeger);
            UART0_MetinGonder(uartPaket);
        }
    }
}

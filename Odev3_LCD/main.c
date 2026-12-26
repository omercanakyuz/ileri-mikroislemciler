#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/uart.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"

#ifndef PART_TM4C123GH6PM
#define PART_TM4C123GH6PM
#endif
#include "driverlib/pin_map.h"

// --- LCD PIN TANIMLARI (Odev 1 ile birebir ayni) ---
#define LCD_PORT GPIO_PORTB_BASE
#define LCD_RS   GPIO_PIN_0
#define LCD_E    GPIO_PIN_1
#define LCD_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

// --- GLOBAL DEGISKENLER ---
volatile int saat = 0, dakika = 0, saniye = 0;
volatile bool saatGuncelleFlag = true;
volatile bool isimGuncelleFlag = true;

char isimBuffer[17] = "OMERCAN";

// --- GECIKME FONKSIYONU ---
void bekle_ms(uint32_t ms) {
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

// --- LCD FONKSIYONLARI ---
void LCD_Yarim(uint8_t veri) {
    GPIOPinWrite(LCD_PORT, LCD_DATA, veri & 0xF0);
    GPIOPinWrite(LCD_PORT, LCD_E, LCD_E);
    bekle_ms(1);
    GPIOPinWrite(LCD_PORT, LCD_E, 0);
    bekle_ms(1);
}

void LCD_Komut(uint8_t komut) {
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_Yarim(komut & 0xF0);
    LCD_Yarim((komut << 4) & 0xF0);
    if (komut == 0x01 || komut == 0x02) {
        bekle_ms(2);
    } else {
        bekle_ms(1);
    }
}

void LCD_Veri(uint8_t veri) {
    GPIOPinWrite(LCD_PORT, LCD_RS, LCD_RS);
    LCD_Yarim(veri & 0xF0);
    LCD_Yarim((veri << 4) & 0xF0);
    bekle_ms(1);
}

void LCD_Temizle(void) {
    LCD_Komut(0x01);
    bekle_ms(2);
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

void LCD_Init(void) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB)) {}

    GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_DATA);
    GPIOPinWrite(LCD_PORT, LCD_RS | LCD_E | LCD_DATA, 0);

    bekle_ms(50);

    // 4-bit baslatma dizisi
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_Yarim(0x30);
    bekle_ms(5);
    LCD_Yarim(0x30);
    bekle_ms(1);
    LCD_Yarim(0x30);
    bekle_ms(1);
    LCD_Yarim(0x20); // 4-bit moda gec
    bekle_ms(1);

    LCD_Komut(0x28); // 4-bit, 2 satir, 5x8 font
    LCD_Komut(0x0C); // Ekran acik, imlec kapali
    LCD_Komut(0x06); // Saga kaydir
    LCD_Temizle();
}

// --- 1 SANIYELIK TIMER KESMESI ---
void Timer0IntHandler(void) {
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    saniye++;
    if (saniye >= 60) {
        saniye = 0;
        dakika++;
        if (dakika >= 60) {
            dakika = 0;
            saat++;
            if (saat >= 24) {
                saat = 0;
            }
        }
    }
    saatGuncelleFlag = true;
}

// --- UART VERI KONTROLU ---
void UART_VeriKontrol(void) {
    if (UARTCharsAvail(UART0_BASE)) {
        char ilkKarakter = UARTCharGet(UART0_BASE);

        // DURUM 1: SAAT GELDI (#14:35:09)
        if (ilkKarakter == '#') {
            char sBuf[8];
            int i;
            for (i = 0; i < 8; i++) {
                sBuf[i] = UARTCharGet(UART0_BASE);
            }
            saat   = (sBuf[0] - '0') * 10 + (sBuf[1] - '0');
            dakika = (sBuf[3] - '0') * 10 + (sBuf[4] - '0');
            saniye = (sBuf[6] - '0') * 10 + (sBuf[7] - '0');

            saatGuncelleFlag = true;
        }
        // DURUM 2: ISIM GELDI (*Ahmet\n)
        else if (ilkKarakter == '*') {
            int i = 0;
            char c;
            while (1) {
                c = UARTCharGet(UART0_BASE);
                if (c == '\n' || c == '\r' || i >= 16) {
                    break;
                }
                isimBuffer[i++] = c;
            }
            isimBuffer[i] = '\0';
            isimGuncelleFlag = true;
        }
    }
}

int main(void) {
    // 1. Sistem Saati: 40 MHz
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);

    // 2. LCD Baslat
    LCD_Init();

    // 3. UART0 Kurulumu (PA0: RX, PA1: TX - 9600 Baud)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0)) {}
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA)) {}

    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
                        (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE));

    // 4. Timer0 Kurulumu (1 Saniye Periyodik Kesme)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0)) {}

    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
    TimerIntRegister(TIMER0_BASE, TIMER_A, Timer0IntHandler);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    IntEnable(INT_TIMER0A);
    IntMasterEnable();
    TimerEnable(TIMER0_BASE, TIMER_A);

    char saatStr[9];

    while (1) {
        UART_VeriKontrol();

        // 1. Satir: Saat (HH:MM:SS)
        if (saatGuncelleFlag) {
            saatGuncelleFlag = false;
            saatStr[0] = (saat / 10) + '0';
            saatStr[1] = (saat % 10) + '0';
            saatStr[2] = ':';
            saatStr[3] = (dakika / 10) + '0';
            saatStr[4] = (dakika % 10) + '0';
            saatStr[5] = ':';
            saatStr[6] = (saniye / 10) + '0';
            saatStr[7] = (saniye % 10) + '0';
            saatStr[8] = '\0';

            LCD_Git(1, 1);
            LCD_Yaz(saatStr);
        }

        // 2. Satir: Isim
        if (isimGuncelleFlag) {
            isimGuncelleFlag = false;
            LCD_Git(2, 1);
            LCD_Yaz("                "); // Eski yaziyi temizle
            LCD_Git(2, 1);
            LCD_Yaz(isimBuffer);
        }
    }
}


#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

// LCD pin tanimlari
#define LCD_PORT    GPIO_PORTB_BASE
#define LCD_RS      GPIO_PIN_0
#define LCD_E       GPIO_PIN_1
#define LCD_DATA    (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

// Kisisel bilgiler
// LCD Turkce karakterleri desteklemedigi icin ASCII kullaniyoruz
#define AD_SOYAD    "OMER CAN AKYUZ"
#define OGRENCI_NO  "G210100038"

// Milisaniye cinsinden bekleme
void bekle_ms(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

// LCD'ye 4 bit veri gonderme
void LCD_Yarim(uint8_t veri)
{
    GPIOPinWrite(LCD_PORT, LCD_DATA, veri & 0xF0);

    GPIOPinWrite(LCD_PORT, LCD_E, LCD_E);
    bekle_ms(1);

    GPIOPinWrite(LCD_PORT, LCD_E, 0);
    bekle_ms(1);
}

// LCD'ye komut gonderme
void LCD_Komut(uint8_t komut)
{
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);

    LCD_Yarim(komut & 0xF0);
    LCD_Yarim((komut << 4) & 0xF0);

    if (komut == 0x01 || komut == 0x02)
    {
        bekle_ms(2);
    }
    else
    {
        bekle_ms(1);
    }
}

// LCD'ye karakter gonderme
void LCD_Karakter(char c)
{
    GPIOPinWrite(LCD_PORT, LCD_RS, LCD_RS);

    LCD_Yarim(((uint8_t)c) & 0xF0);
    LCD_Yarim((((uint8_t)c) << 4) & 0xF0);

    bekle_ms(1);
}

// LCD'yi baslatma
void LCD_Baslat(void)
{
    bekle_ms(20);

    GPIOPinWrite(LCD_PORT, LCD_RS | LCD_E, 0);

    // Baslangic senkronizasyonu
    LCD_Yarim(0x30);
    bekle_ms(5);

    LCD_Yarim(0x30);
    bekle_ms(5);

    LCD_Yarim(0x30);
    bekle_ms(5);

    // 4-bit moda gecis
    LCD_Yarim(0x20);
    bekle_ms(2);

    LCD_Komut(0x28); // 4-bit, 2 satir, 5x8
    LCD_Komut(0x0C); // Ekran acik, imlec kapali
    LCD_Komut(0x06); // Imlec saga ilerler
    LCD_Komut(0x01); // Ekrani temizle
}

// Ekrani temizleme
void LCD_Temizle(void)
{
    LCD_Komut(0x01);
}

// Satir ve sutun secme
// Satir ve sutun 1'den baslar
void LCD_Git(uint8_t satir, uint8_t sutun)
{
    if (sutun < 1 || sutun > 16)
    {
        return;
    }

    if (satir == 1)
    {
        LCD_Komut(0x80 + sutun - 1);
    }
    else if (satir == 2)
    {
        LCD_Komut(0xC0 + sutun - 1);
    }
}

// Metin yazdirma
void LCD_Yazi(const char *s)
{
    while (*s != '\0')
    {
        LCD_Karakter(*s);
        s++;
    }
}

// Metni satirda ortalama
void LCD_Ortala(uint8_t satir, const char *yazi)
{
    uint8_t uzunluk = (uint8_t)strlen(yazi);
    uint8_t sutun;
    uint8_t i;

    if (uzunluk > 16)
    {
        LCD_Git(satir, 1);

        for (i = 0; i < 16; i++)
        {
            LCD_Karakter(yazi[i]);
        }
        return;
    }

    sutun = (16 - uzunluk) / 2 + 1;

    LCD_Git(satir, sutun);
    LCD_Yazi(yazi);
}

// Ikinci satirda sagdan sola kayan yazi
void LCD_Kaydir(const char *mesaj)
{
    int uzunluk = (int)strlen(mesaj);
    int konum;
    int sutun;
    int indeks;

    char satir[17];

    for (konum = 16; konum >= -uzunluk; konum--)
    {
        // Satiri bosluklarla doldur
        for (sutun = 0; sutun < 16; sutun++)
        {
            satir[sutun] = ' ';
        }

        satir[16] = '\0';

        // Gorunen karakterleri yerlestir
        for (sutun = 0; sutun < 16; sutun++)
        {
            indeks = sutun - konum;

            if (indeks >= 0 && indeks < uzunluk)
            {
                satir[sutun] = mesaj[indeks];
            }
        }

        // Yalnizca ikinci satiri guncelle
        LCD_Git(2, 1);
        LCD_Yazi(satir);

        bekle_ms(200);
    }
}

// Isim ve numarayi gosteren fonksiyon
void LCD_Bilgileri_Goster(void)
{
    LCD_Temizle();

    // Birinci satir: Ad soyad
    LCD_Ortala(1, AD_SOYAD);

    // Ikinci satir: Ogrenci numarasi
    LCD_Ortala(2, OGRENCI_NO);

    // Isim ve numara ekranda kalir
    bekle_ms(2000);

    // Imleci ac
    LCD_Komut(0x0E);
    bekle_ms(250);

    // Imleci kapat
    LCD_Komut(0x0C);
    bekle_ms(250);

    // Ekrani sola kaydir
    LCD_Komut(0x18);
    bekle_ms(250);

    // Ekrani saga kaydir
    LCD_Komut(0x1C);
    bekle_ms(250);
}

int main(void)
{
    // Sistem saatini 40 MHz yap
    SysCtlClockSet(SYSCTL_SYSDIV_5 |
                   SYSCTL_USE_PLL |
                   SYSCTL_XTAL_16MHZ |
                   SYSCTL_OSC_MAIN);

    // GPIOB portunu aktif et
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB))
    {
    }

    // LCD pinlerini cikis yap
    GPIOPinTypeGPIOOutput(
        LCD_PORT,
        LCD_RS | LCD_E | LCD_DATA
    );

    // Pinleri sifirla
    GPIOPinWrite(
        LCD_PORT,
        LCD_RS | LCD_E | LCD_DATA,
        0
    );

    // LCD'yi baslat
    LCD_Baslat();

    // Ana program dongusu
    while (1)
    {
        // Ad soyad ve ogrenci numarasini goster
        LCD_Bilgileri_Goster();

        // 3 saniyelik gosterimden sonra temizle
        LCD_Temizle();

        // Ikinci satirda kayan yazi
        LCD_Kaydir("EN BUYUK FENER");
    }
}

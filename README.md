# İleri Mikroişlemciler Ödevleri

Tiva C Serisi TM4C123GH6PM mikrodenetleyicisi ile yapılan ders ödevleri.

| Klasör | Konu | Kullanılan program |
|---|---|---|
| `Odev1_LCD` | 16x2 LCD'ye ad soyad ve numara yazdırma, kayan yazı | Code Composer Studio |
| `Odev2_LED` | Kırmızı LED'i yakıp söndürme, süreyi SW1 ve SW2 ile değiştirme | Code Composer Studio |
| `Odev3_LCD` | Bilgisayardan UART ile gelen saat ve metni LCD'de gösterme | Code Composer Studio + Visual Studio |
| `Odev4_ADC` | Saat, kayan metin ve dahili sıcaklık sensöründen 4 bit ADC değeri; bilgisayara geri gönderme | Code Composer Studio + Visual Studio |
| `Odev3_TivaSaatKontrol` | Ödev 3'ün bilgisayar arayüzü: saat ve metin gönderir (C# Windows Forms) | Visual Studio |
| `Odev4_TivaSaatKontrol` | Ödev 4'ün bilgisayar arayüzü: saat ve metin gönderir, Tiva'dan gelen saati ve ADC değerini gösterir | Visual Studio |

## Bağlantılar

LCD (4 bit mod):

| LCD | Tiva |
|---|---|
| RS | PB0 |
| E | PB1 |
| D4 - D7 | PB4 - PB7 |

UART0 (PA0 RX, PA1 TX), 9600 baud.

## Haberleşme biçimi

| Yön | Biçim | Örnek |
|---|---|---|
| Bilgisayar → Tiva, saat | `#HH:mm:ss` | `#14:35:09` |
| Bilgisayar → Tiva, metin | `*metin` ve satır sonu | `*Merhaba` |
| Tiva → Bilgisayar (Ödev 4) | `HH:mm:ss;ADC` ve satır sonu | `14:35:09;07` |

## Çalıştırma

1. Code Composer Studio'da `File > Import > CCS Projects` ile ödev klasörünü açın.
2. TivaWare yolu projede `C:\ti\TivaWare_C_Series-2.2.0.295` olarak ayarlıdır. Sizde farklıysa proje ayarlarından değiştirin.
3. Projeyi derleyip karta yükleyin.
4. Ödev 3 ve 4 için ilgili `OdevX_TivaSaatKontrol` klasöründeki `TivaSaatKontrol.slnx` dosyasını Visual Studio'da açıp çalıştırın. Port `COM3` olarak ayarlıdır; gerekirse `serialPort1` özelliklerinden değiştirin.

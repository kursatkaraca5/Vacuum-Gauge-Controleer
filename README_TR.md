# Arduino UNO R4 WiFi Vakum Gauge Kontrolcüsü

Bu proje; Pfeiffer PKR251, Pfeiffer IKR251 ve Edwards WRG vakum gauge modellerinden gelen analog çıkış gerilimini ADS1115 ile ölçmek, basınca dönüştürmek ve sonucu iki OLED ekranda göstermek için geliştirilmiştir.

- SSD1306 küçük ekran: anlık basınç, gauge gerilimi ve sistem durumu
- SSD1309 büyük ekran: logaritmik basınç geçmişi grafiği
- Yeşil, sarı ve kırmızı LED'ler: normal, uyarı ve hata durumları
- Gauge seçim butonu: desteklenen gauge modelleri arasında geçiş
- Örnekleme butonu: 1 saniye, 10 saniye ve 2 dakika arasında geçiş
- Ölçüm anahtarı: ADC ölçümünü açar/kapatır; kapalıyken ekranlarda `ADC OFF` görünür
- Ana güç anahtarı: cihaz beslemesini donanımsal olarak keser ve Arduino pinine bağlanmaz
- Simülasyon modu: fiziksel gauge ve ADS1115 olmadan yazılım testi

## Hedef donanım

- Arduino UNO R4 WiFi
- ADS1115 16-bit ADC
- 0,96 inç SSD1306, 128x64, I2C OLED
- 2,42 inç SSD1309, 128x64, I2C OLED
- 3 durum LED'i
- 2 adet ON/OFF anahtarı
- 2 adet anlık basmalı buton
- Gauge çıkışı için gerilim bölücü devresi

## Gerekli Arduino kütüphaneleri

Arduino IDE Library Manager üzerinden aşağıdaki kütüphaneleri kurun:

- Adafruit GFX Library
- Adafruit SSD1306
- Adafruit ADS1X15
- U8g2

## Arduino IDE kart seçimi

Boards Manager üzerinden `Arduino UNO R4 Boards` paketini kurun ve aşağıdaki kartı seçin:

```text
Tools > Board > Arduino UNO R4 Boards > Arduino UNO R4 WiFi
```

## Varsayılan I2C adresleri

| Cihaz | Adres |
|---|---:|
| SSD1306 | `0x3C` |
| SSD1309 | `0x3D` |
| ADS1115 | `0x48` |

Adresler fiziksel kart bağlandığında bir I2C tarayıcı ile doğrulanmalıdır. İki ekran aynı adrese sahipse adres jumper'ı veya I2C multiplexer gerekir.

## Varsayılan Arduino pinleri

| İşlev | Pin |
|---|---:|
| Gauge seçim butonu | D2 |
| Örnekleme seçim butonu | D3 |
| Yeşil LED | D4 |
| Sarı LED | D5 |
| Kırmızı LED | D6 |
| ADC ölçüm etkinleştirme anahtarı | D7 |
| I2C SDA | SDA / A4 |
| I2C SCL | SCL / A5 |

Butonlar ve D7 ölçüm etkinleştirme girişi `INPUT_PULLUP` modunda çalışır. Butonlar basıldıklarında, ölçüm anahtarı ise ON konumundayken ilgili pini GND'ye bağlamalıdır.

Ana güç anahtarı Arduino girişine bağlanmaz; cihazın uygun gerilimdeki besleme hattını donanımsal olarak keser. D7 yalnızca yazılıma ölçüm durumunu bildirir. Gauge sinyalinin fiziksel olarak ayrılması gerekiyorsa uygun röle veya analog anahtar devresi kullanılmalıdır. Gauge gerilimini D7'ye bağlamayın. Seçilen IC113 tek kutuplu ışıklı anahtar, tek başına hem analog sinyali ayırıp hem de bağımsız Arduino geri bildirimi sağlamaz; bunun için ek sürücü/izolasyon devresi gerekir.

## Gerilim bölücü

Gauge çıkışı yaklaşık 0-10,5 V olabilir. ADC girişini korumak için sinyal gerilim bölücü üzerinden ADS1115'e uygulanır.

Kodun varsayılan değerleri:

```cpp
constexpr float DIVIDER_R_TOP_OHM = 10000.0f;
constexpr float DIVIDER_R_BOTTOM_OHM = 10000.0f;
```

Gerçek gauge gerilimi aşağıdaki bağıntıyla geri hesaplanır:

```text
U_gauge = U_ADC x (R_top + R_bottom) / R_bottom
```

PCB üzerindeki gerçek direnç değerleri farklıysa kodun başındaki değerler mutlaka güncellenmelidir.

## Gauge dönüşüm denklemleri

Program gauge türüne göre aşağıdaki denklemleri kullanır.

### Pfeiffer PKR251

```text
p[mbar] = 10^(1.667 x U - 11.33)
```

### Pfeiffer IKR251

```text
p[mbar] = 10^(U - 10.5)
```

### Edwards WRG

```text
p[mbar] = 10^(1.5 x U - 12)
```

Buradaki `U`, gerilim bölücüden önceki gerçek gauge çıkış gerilimidir.

## Hata ve uyarı durumları

Program her gauge modelinin kullanım kılavuzundaki gerilim aralıklarını ayrı değerlendirir.

| Durum | Ekran | LED |
|---|---|---|
| Normal ölçüm | `OK` | Yeşil |
| Ölçüm aralığının altı | `UNDER` | Sarı |
| Ölçüm aralığının üstü | `OVER` | Sarı |
| Düşük sensör sinyali | `ERR LOW` | Kırmızı |
| Yüksek sensör sinyali | `ERR HIGH` | Kırmızı |

Hatalı ölçümler grafik tamponuna gerçek basınç verisi olarak eklenmez.

## Simülasyon modu

Kart veya gauge olmadan test etmek için:

```cpp
constexpr bool SIMULATION_MODE = true;
```

Simülasyon yaklaşık 28 saniyelik tekrarlanan bir senaryo üretir:

- 0-18 saniye: normal basınç değişimi
- 18-21 saniye: underrange
- 21-24 saniye: overrange
- 24-28 saniye: sensör hatası

Gerçek sistemde:

```cpp
constexpr bool SIMULATION_MODE = false;
```

olarak değiştirilmelidir.

## Örnekleme aralıkları

```text
1 saniye
10 saniye
2 dakika
```

Program `delay()` yerine `millis()` tabanlı zamanlama kullanır. Bu nedenle butonlar ve ekranlar ölçüm beklenirken çalışmaya devam eder.

## Grafik

Son 126 geçerli ölçüm dairesel tamponda saklanır. Basınç çok geniş bir aralığa sahip olduğu için büyük ekranda `log10(p)` grafiği çizilir.

Yaklaşık grafik zaman kapsamı:

| Örnekleme | Kapsam |
|---|---:|
| 1 saniye | 126 saniye |
| 10 saniye | 21 dakika |
| 2 dakika | 4,2 saat |

## Seri port

Serial Monitor hızını `115200 baud` olarak ayarlayın. Örnek çıktı:

```text
gauge=PKR251, adc_V=2.5000, gauge_V=5.0000, pressure_mbar=0.00100000, state=OK
```

## Derleme ve yükleme

1. `VacuumGaugeControllerR4.ino` dosyasını Arduino IDE ile açın.
2. Gerekli kütüphaneleri kurun.
3. Arduino UNO R4 WiFi kartını seçin.
4. Önce Verify ile derleyin.
5. Kart bağlıysa doğru portu seçin ve Upload komutunu çalıştırın.

## İlk fiziksel test kontrol listesi

1. Güç kapalıyken tüm GND bağlantılarını kontrol edin.
2. Gerilim bölücü dirençlerini ölçün ve kodla karşılaştırın.
3. Gauge bağlamadan önce ADC girişine güvenli bir test gerilimi uygulayın.
4. I2C adreslerini tarayın.
5. Seri porttaki ADC ve gauge gerilimlerini multimetre ile karşılaştırın.
6. Gerekirse `VOLTAGE_GAIN` ve `VOLTAGE_OFFSET_V` değerlerini kalibre edin.
7. D7 açıkken ekranlarda `ADC OFF`, D7 GND'ye bağlandığında ölçüm değerleri göründüğünü kontrol edin.
8. Gauge bağlandıktan sonra simülasyon modunu kapatın.

## Güvenlik

- 10,5 V gauge çıkışını Arduino veya ADS1115 girişine doğrudan uygulamayın.
- ADS1115 giriş gerilimi, modül beslemesinin izin verdiği sınırları aşmamalıdır.
- Acil durdurma düğmesi yalnız yazılıma bağlı olmamalıdır; tehlikeli enerjiyi donanımsal olarak kesmelidir.
- Gauge üreticisinin topraklama ve sinyal ortak hattı önerilerine uyun.

## Bilinen varsayımlar

- I2C adresleri henüz fiziksel kart üzerinde doğrulanmamıştır.
- Gerilim bölücü dirençleri varsayılan olarak 10 kOhm / 10 kOhm kabul edilmiştir.
- Gauge seçim sırası Edwards WRG, PKR251 ve IKR251'dir.
- Örnekleme sırası 1 saniye, 10 saniye ve 2 dakikadır.

# Vakum Gauge Kontrolcüsü - Parametrik OpenSCAD Kutusu

Bu dosya, 168,5 x 87,5 mm ana PCB ve iki OLED ekran için hazırlanmış parametrik bir FDM kutu tasarımıdır.

Tasarım dört ayrı baskı parçasından oluşur:

- `base`: alt taban ile sağ/sol duvarları tek parçada birleştiren, PCB raylarını taşıyan U biçimli gövde
- `lid`: M3 vidalı üst kapak
- `front`: ekran, iki anahtar, iki buton ve üç LED açıklığını içeren ön panel
- `rear`: Hirschmann ve RJ45 açıklıklarını içeren sökülebilir arka panel

`assembly` seçeneği bütün parçaları ve referans PCB'yi birlikte gösterir.

## Gerekli yazılım

OpenSCAD'i aşağıdaki adresten indirip kurun:

https://openscad.org/downloads.html

## Tasarımı açma

1. OpenSCAD'i açın.
2. `File > Open` seçeneğini kullanın.
3. `vacuum-gauge-enclosure.scad` dosyasını açın.
4. F5 ile hızlı önizleme yapın.
5. F6 ile nihai geometrik hesaplamayı çalıştırın.

macOS üzerinde fonksiyon tuşları sistem işlevlerine atanmışsa `fn + F5` ve `fn + F6` kullanmanız gerekebilir.

## Parça seçimi

Dosyanın başında şu satır bulunur:

```scad
part = "assembly";
```

STL üretmek için sırayla değiştirin:

```scad
part = "base";
part = "lid";
part = "front";
part = "rear";
part = "pcb_insert";
```

`pcb_insert` yalnız görsel anlatım içindir. PCB'yi yarı takılmış durumda ve kırmızı takma yönü oku ile gösterir; bu görünümü baskı için STL olarak dışa aktarmayın.

## STL dışa aktarma

1. İstenen parçayı `part` değişkeninden seçin.
2. F6 ile render işlemini tamamlayın.
3. `File > Export > Export as STL` seçeneğini kullanın.
4. Her parçayı ayrı dosya olarak kaydedin.

Önerilen dosya adları:

```text
vacuum-gauge-base.stl
vacuum-gauge-lid.stl
vacuum-gauge-front.stl
vacuum-gauge-rear.stl
```

## Ana ölçüler

| Özellik | Ölçü |
|---|---:|
| Kutu dış genişliği | 180 mm |
| Kutu dış derinliği | 105 mm |
| Kutu dış yüksekliği | 75 mm |
| Duvar kalınlığı | 2,4 mm |
| Ön/arka panel kalınlığı | 3 mm |
| Genel geçme toleransı | 0,30 mm |

## Ana PCB ve raylar

| Özellik | Ölçü |
|---|---:|
| PCB genişliği | 168,5 mm |
| PCB derinliği | 87,5 mm |
| Varsayılan PCB kalınlığı | 1,6 mm |
| PCB ray yüksekliği | tabandan 30 mm |
| Ray kalınlığı | 2,2 mm |
| PCB toleransı | 0,25 mm |

PCB arka panel çıkarıldıktan sonra yan raylara sürülerek yerleştirilir. Alt raylar PCB'yi taşır, üst raylar yukarı hareketi sınırlar.

Takma yönünü görmek için `part = "pcb_insert";` seçip F5'e basın. Yeşil parça PCB, kırmızı ok ise arka taraftan kutunun önüne doğru sürme yönüdür. PCB tamamen takıldığında ön kenarı yaklaşık `rail_y0` konumuna gelir.

Kapak vidaları için tam boy silindir kuleler kullanılmaz. Dört vida yuvası yalnızca kutunun üstündeki son 12 mm'lik bölgede bulunur. PCB üst yüzeyi ile bu kısa yuvaların başlangıcı arasında yaklaşık 31,4 mm düşey açıklık vardır. Üretimden önce PCB üzerindeki en yüksek parçanın bu açıklıktan küçük olduğu doğrulanmalıdır.

## Ön panel açıklıkları

| Parça | Açıklık |
|---|---:|
| SSD1309 görünür pencere | 57 x 29,5 mm |
| SSD1306 görünür pencere | 23 x 13 mm |
| 2 adet Robotistan IC113 rocker | her biri 21,6 x 10,4 mm |
| 2 adet Robotistan IC191 push button | her biri 13,4 x 11,4 mm dikdörtgen |
| 3 adet 5 mm LED | her biri 5,2 mm çap |
| Panel vida delikleri | 3,2 mm çap |

IC113 çizimindeki yaklaşık 21,2 x 10 mm gövde ve IC191 çizimindeki 13 x 11 mm montaj açıklığına toplam 0,4 mm FDM geçme payı eklenmiştir. Baskı toleransı yazıcıya göre değiştiği için tam ön panelden önce kısa bir test parçası basılmalıdır.

## Arka panel

Arka panelde iki konektör açıklığı bulunur:

| Parça | Açıklık |
|---|---:|
| Hirschmann CA 6 GD panel soketi | 22 mm merkez deliği |
| CA 6 GD flanş vidaları | 3,6 mm çap, 29 mm merkez aralığı |
| Standart panel tipi RJ45 adaptörü | 22 x 16 mm |

CA 6 LS kabloya takılan erkek fiştir; kutuya sabitlenen eş parça CA 6 GD dişi flanşlı panel soketidir. RJ45 adaptörlerde standart bir panel kesimi bulunmadığından 22 x 16 mm başlangıç ölçüsüdür.

Arka panel ayrı basıldığı için konektör yerleri değiştiğinde bütün kutu yerine yalnız arka panel yeniden basılabilir.

## Mekanik montaj

- Alt taban, sağ duvar ve sol duvar `base` olarak tek parça basılır; birbirlerine vida veya yapıştırıcıyla bağlanmaz.
- Üst kapak dört adet M3 vida ile gövdenin üst köşelerindeki kısa vida yuvalarına bağlanır.
- Ön panel dört adet M3 vida ile ön köşelerdeki yatay vida yuvalarına bağlanır.
- Arka panel dört adet M3 vida ile arka köşelerdeki yatay vida yuvalarına bağlanır.
- Gövde pilot delikleri 2,7 mm, panel geçiş delikleri 3,2 mm'dir.

İlk prototipte M3 kendinden diş açan plastik vidalar kullanılabilir. Sık sökme yapılacaksa yuvalar, seçilecek M3 ısı ile gömülen pirinç insertin üretici ölçüsüne göre yeniden boyutlandırılmalıdır. Standart M3 makine vidasını 2,7 mm baskı deliğine zorlayarak takmayın.

## Parametreleri değiştirme

Kutu ölçüleri dosyanın başından değiştirilebilir:

```scad
outer_w = 180;
outer_d = 105;
outer_h = 75;
wall = 2.4;
panel_t = 3.0;
fit = 0.30;
```

Ekran ve butonların konumları `x` ve `z` değerleriyle değiştirilir:

```scad
ssd1309_x = 51;
ssd1309_z = 50;
```

- `x`: panel üzerindeki yatay konum
- `z`: panel üzerindeki dikey konum

## Önerilen baskı ayarları

Başlangıç için:

```text
Malzeme: PETG
Nozul: 0,4 mm
Katman yüksekliği: 0,20 mm
Duvar sayısı: en az 3
Üst/alt katman: en az 4
Doluluk: %20-30
```

Parçaları mümkün olduğunca geniş düz yüzeyleri baskı tablasına gelecek şekilde yerleştirin. Ön ve arka paneller düz basılabilir.

## İlk prototip önerisi

Doğrudan bütün kutuyu basmayın:

1. Önce ön paneli düşük kalite ayarında basın.
2. Ekran ve buton açıklıklarını kontrol edin.
3. PCB raylarından 15-20 mm uzunluğunda bir test kesiti basın.
4. PCB'nin raylara aşırı sıkı veya gevşek girip girmediğini kontrol edin.
5. Gerekirse `pcb_fit` değerini değiştirin.
6. Kontroller tamamlandıktan sonra tam gövdeyi basın.

## Güvenlik notu

Standart ON/OFF rocker anahtarı acil durdurma elemanı sayılmaz. Acil durdurma gerekiyorsa tehlikeli enerjiyi donanımsal olarak kesen, kilitlemeli ve uygulamaya uygun ayrı bir acil durdurma devresi kullanılmalıdır.

## Mevcut sınırlamalar

- Anahtar olarak Robotistan IC113, buton olarak Robotistan IC191 seçilmiştir.
- Anahtar ve buton açıklıkları, ürünler eldeyken test baskısıyla doğrulanmalıdır.
- RJ45 panel adaptörünün kesin modeli henüz belirlenmemiştir.
- Hirschmann ve RJ45 açıklıkları fiziksel parçalar kumpasla ölçüldükten sonra doğrulanmalıdır.
- Ekran montaj vida delikleri yerine yalnız görünür alan pencereleri modellenmiştir; ekranların panel arkasındaki tutucuları sonraki revizyonda eklenmelidir.
- Tasarım üretim öncesi fiziksel parçalarla test edilmesi gereken bir ilk prototiptir.

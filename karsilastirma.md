# Kenar Filtrelerinin Karşılaştırması

Bütün denemeler `brick_gray.jpg` (800x600) üzerinde yapıldı. Sayılar programın ekran çıktısından alındı.

## Sobel ve Prewitt (madde 4)

- İki filtre de aynı mantıkla çalışıyor: bir yönde türev alıyor, diğer yönde yumuşatıyor. Prewitt yumuşatmada `[1 1 1]`, Sobel `[1 2 1]` kullanıyor, yani Sobel ortadaki satıra daha fazla ağırlık veriyor.
- Tuğla resminde iki sonuç neredeyse aynı görünüyor ([Sobel](sonuclar/m3_sobel_buyukluk.png), [Prewitt](sonuclar/m4_prewitt_buyukluk.png)). Kenarların yeri değişmiyor, sadece Sobel'in değerleri daha büyük: ortalama kenar şiddeti Prewitt'te 47.1, Sobel'de 64.1 (oran 1.36). Bu fark katsayılardan geliyor (bir sütunun toplamı Prewitt'te 3, Sobel'de 4).
- Gürültü eklenince (σ = 20) ikisinde de tuğlaların yüzeyi kumlanıyor ([Prewitt](sonuclar/m4_gurultulu_prewitt.png), [Sobel](sonuclar/m4_gurultulu_sobel.png)). Ortalama şiddet Prewitt'te 47.1 → 52.3, Sobel'de 64.1 → 71.2 arttı. İkisi de yaklaşık %11 arttı, yani gürültüden aynı oranda etkilendiler.
- Sobel merkeze ağırlık verdiği için çapraz kenarlarda biraz daha düzgün sonuç veriyor, Prewitt'in hesabı biraz daha basit. Sonuçlar çok yakın olduğu için hangisinin kullanıldığı bu resimde fark etmiyor.

## Laplacian (madde 5)

- Laplacian ikinci türev alıyor. Kenarın üstünde tepe vermiyor; kenarın iki yanında zıt işaretli değerler veriyor ve kenarın tam üstünde işaret değiştiriyor. Bu yüzden kenarlar sıfır geçişlerinden bulundu ([sıfır geçişleri](sonuclar/m5_laplacian_sifir_gecis.png)).
- Tek çekirdekle bütün yönleri buluyor ama yön bilgisi vermiyor. Sobel ve Prewitt için x ve y olmak üzere iki çekirdek gerekiyor.
- Gürültüye çok daha duyarlı. Gauss olmadan uygulandığında ([Gauss'suz Laplacian](sonuclar/m6_gausssuz_laplacian.png)) tuğla yüzeyindeki pürüzler kenarlardan ayırt edilemiyor, bu yüzden önce Gauss uygulamak gerekiyor.
- `cv::Laplacian` (ksize = 1) ile sonuç birebir aynı çıktı (en büyük fark 0).

## LoG ve Gauss'lu / Gauss'suz filtreler (madde 6)

- 7x7 LoG, Gauss'u ve Laplacian'ı tek çekirdekte birleştiriyor. σ = 1 seçildi, çünkü 7x7 çekirdek merkezden ±3 piksel yani ±3σ'yı kapsıyor ve Gauss'un neredeyse tamamı içeride kalıyor. Çekirdeğin toplamı sıfır olacak şekilde ortalaması çıkarıldı (toplam 1.3·10⁻⁹).
- LoG sonucu Gauss'lu Laplacian'a çok benziyor; sıfır geçişleri tuğla kenarlarını kapalı çizgiler olarak veriyor ([LoG sıfır geçişleri](sonuclar/m6_log_sifir_gecis.png)).
- Gauss'suz Prewitt, Sobel ve Laplacian'da tuğla yüzeyindeki pürüzler de kenar gibi çıkıyor ([Prewitt](sonuclar/m6_gausssuz_prewitt.png), [Sobel](sonuclar/m6_gausssuz_sobel.png)). Gauss'lu sürümlerde yüzey daha temiz; kenarlar biraz kalınlaşıyor ama daha belirgin.

## Canny ve çalışma süreleri (madde 7)

- Canny tek piksel kalınlığında, birbirine bağlı kenarlar veriyor ([OpenCV Canny](sonuclar/m7_canny_opencv.png)). Diğer filtreler sadece kenar şiddeti haritası veriyor; onlardan kenar elde etmek için ayrıca eşik seçmek gerekiyor.
- Aynı eşiklerle (50 / 150) kendi Canny'miz, OpenCV Canny'nin bulduğu kenar piksellerinin %93.5'ini buldu. Fark, Gauss filtresinin bizde float, OpenCV'de 8 bit üzerinde yapılmasından ve küçük yuvarlama farklarından geliyor.
- Süreler (800x600):

| Yöntem | Süre (ms) |
|---|---|
| Prewitt (Gauss + x + y) | 8.8 |
| Sobel (Gauss + x + y) | 10.3 |
| Laplacian (Gauss + 3x3) | 6.8 |
| LoG 7x7 | 10.6 |
| OpenCV Canny | 0.8 |
| Kendi Canny | 16.1 |

OpenCV Canny en hızlısı, çünkü OpenCV'nin fonksiyonları optimize edilmiş; bizim filtreler basit iç içe döngüler. Kendi Canny'miz en yavaşı, çünkü Gauss, iki Sobel, NMS ve histerezisi sırayla yapıyor.

## Sayısal doğruluk (madde 7)

Gerçek kenarları bilinen bir test görüntüsü kullanıldı: 256x256 boyutunda, düz zemin (50) üzerinde dikdörtgen (200), daire (130) ve eğik kalın çizgi (220). Gerçek kenar haritası şekillerin sınır pikselleridir. Görüntünün bir temiz, bir de σ = 20 Gauss gürültülü sürümü denendi ([temiz](sonuclar/m7_sentetik_temiz.png), [gürültülü](sonuclar/m7_sentetik_gurultulu.png), [gerçek kenar](sonuclar/m7_gercek_kenar.png)).

- Eşleştirme toleransı 2 piksel: tahmin edilen bir kenar pikselinin 2 piksel yakınında gerçek kenar varsa doğru sayılır (precision); gerçek bir kenar pikselinin 2 piksel yakınında tahmin varsa bulunmuş sayılır (recall). F1 ikisinin harmonik ortalamasıdır.
- Eşikler: Prewitt ve Sobel için en büyük kenar şiddetinin 0.25 katı; Laplacian ve LoG için sıfır geçişi (en büyük |L| değerinin 0.08 katından büyük işaret değişimleri); OpenCV Canny ve kendi Canny için 50 / 150.

| Yöntem | Eşik | Temiz (P / R / F1) | Gürültülü (P / R / F1) |
|---|---|---|---|
| Prewitt | 0.25 x en büyük şiddet | 1.000 / 1.000 / 1.000 | 1.000 / 1.000 / 1.000 |
| Sobel | 0.25 x en büyük şiddet | 1.000 / 1.000 / 1.000 | 1.000 / 1.000 / 1.000 |
| Laplacian | sıfır geçişi, 0.08 | 1.000 / 1.000 / 1.000 | 0.068 / 1.000 / 0.127 |
| LoG 7x7 | sıfır geçişi, 0.08 | 0.878 / 1.000 / 0.935 | 0.073 / 1.000 / 0.136 |
| OpenCV Canny | 50 / 150 | 1.000 / 1.000 / 1.000 | 1.000 / 1.000 / 1.000 |
| Kendi Canny | 50 / 150 | 1.000 / 1.000 / 1.000 | 1.000 / 1.000 / 1.000 |

Yorum (yalnızca bu sentetik görüntüde ölçülen sayılara göre):

- Temiz görüntüde Prewitt, Sobel ve iki Canny'nin hepsi F1 = 1.000 verdi; Laplacian da 1.000, LoG ise 0.935 aldı (precision 0.878: fazladan kenar piksellerinin bir kısmı gerçek kenarın 2 pikselinden uzağa düştü). Temiz görüntüde yöntemler arasında belirgin bir fark çıkmadı.
- Gürültülü (σ = 20) görüntüde Prewitt, Sobel ve her iki Canny F1 = 1.000 ile bozulmadı. Bunların hepsi önce Gauss ile yumuşatıyor, sonra eşik uyguluyor; gürültünün gradyanı eşiğin altında kaldı. Bu görüntüde şekillerin kontrastı (80-170) gürültüden çok büyük olduğu için Canny'nin NMS ve histerezisinin ayrıca bir üstünlük sağladığı bu ölçümle gösterilemiyor.
- Laplacian ve LoG gürültüde çöktü (F1 0.127 ve 0.136): recall 1.000 kaldı ama precision 0.07 civarına düştü. İkinci türev gürültüyü büyüttüğü ve sıfır geçişi her yerde küçük işaret değişimleri bulduğu için düz bölgelerde çok sayıda sahte kenar çıktı ([Laplacian gürültülü](sonuclar/m7_dogruluk_laplacian_gurultulu.png)).
- Sonuç: gürültülü görüntüde birinci türev tabanlı yöntemler (Sobel, Prewitt, Canny) ikinci türev tabanlılardan çok daha güvenilir. Not: bu tek bir sentetik görüntü ve tek bir gürültü örneği, eşikler elle seçildi; farklı eşiklerle sayılar değişebilir.

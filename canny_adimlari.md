# Canny Kenar Bulma — Her Adım Neden Gerekli?

Canny'yi `main.cpp` içinde sıfırdan, her adımı ayrı bir fonksiyon olarak yazdım ve `brick_gray.jpg` üzerinde denedim. Gauss için σ = 1,4, eşikler için düşük 50 ve yüksek 150 kullandım. Aşağıdaki resimler her adımın çıktısı.

## 1. Gürültü Bastırma (5x5 Gauss)

![Gauss](sonuclar/canny_1_gauss.png)

Türev almak küçük parlaklık değişimlerini büyütür. Gauss olmadan Sobel'e girseydik tuğlanın yüzeyindeki her benek ve gürültü noktası kenar gibi görünürdü. 5x5 Gauss resmi biraz bulanıklaştırıp bu küçük değişimleri yumuşatıyor, harç çizgileri gibi büyük kenarlar ise kalıyor. Bu resimde tuğla yüzeyi çok pürüzlü olduğu için Gauss'tan sonra bile tuğlaların içinde bir miktar doku kalıyor; bunu son adımda eşikler temizliyor.

## 2. Sobel ile Gradyan Hesaplama

![Gradyan](sonuclar/canny_2_gradyan.png)

Sobel ile her pikselde yatay (Gx) ve dikey (Gy) türevi alıp gradyanın büyüklüğünü ve yönünü buldum:

- **Büyüklük, √(Gx² + Gy²):** O noktada parlaklığın ne kadar hızlı değiştiğini, yani kenarın ne kadar güçlü olduğunu gösteriyor. Resimde harç çizgileri en parlak yerler.
- **Yön, atan2(Gy, Gx):** Kenarın hangi yöne baktığını veriyor. Kendi başına kenar bulmuyor, ama bir sonraki adımda lazım.

Bu resimde kenarlar kalın, birkaç piksel genişliğinde bantlar halinde çıkıyor.

## 3. Non-maximum Suppression

![NMS](sonuclar/canny_3_nms.png)

Gradyanda kenarlar kalın olduğu için tek bir kenar birkaç piksel genişliğinde görünüyor. Bu adımda her piksel, gradyan yönündeki iki komşusuyla karşılaştırılıyor. Komşularından büyük değilse siliniyor, büyükse kalıyor. Yön 0, 45, 90 ve 135 dereceye yuvarlanıyor. Böylece her kenarın sadece en güçlü olduğu orta çizgisi kalıyor ve kenarlar 1 piksel inceliğe iniyor. 2. ve 3. resmi karşılaştırınca harç çizgilerinin ne kadar inceldiği açıkça görülüyor.

## 4. Hysteresis Thresholding

![Güçlü ve zayıf kenarlar](sonuclar/canny_4_guclu_zayif.png)

![Sonuç](sonuclar/canny_5_sonuc.png)

İnceltilmiş kenarların hepsi gerçek kenar değil; tuğla dokusundan gelen zayıf kenarlar da var. Tek bir eşik kullansaydık:

- **Eşik yüksek olsaydı:** Gürültü gider, ama gerçek kenarların zayıf kısımları da silinir ve çizgiler kesik kesik kalır.
- **Eşik düşük olsaydı:** Çizgiler tam kalır, ama dokudan gelen bir sürü yanlış kenar da gelir.

Bu yüzden iki eşik kullanılıyor. 150'nin üstündekiler kesin kenar (güçlü, resimde beyaz). 50 ile 150 arasındakiler (zayıf, resimde gri) ancak bir güçlü kenara bağlıysa tutuluyor. Mantığı şu: gerçek bir kenarın zayıf kalan parçası, güçlü kısmının devamıdır. Gürültüden gelen zayıf bir parça ise genelde tek başınadır, hiçbir güçlü kenara değmez. Sonuçta harç çizgileri kopmadan kalıyor, dokunun bir kısmı ise eleniyor.

## Kaynaklar

- Ders notları, EBLG351 Görüntü İşleme, Dr. Ulaş Vural
- J. Canny, "A Computational Approach to Edge Detection", IEEE PAMI, 1986
- OpenCV dokümantasyonu, Canny Edge Detection: https://docs.opencv.org/4.x/da/d22/tutorial_py_canny.html

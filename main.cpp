// Goruntu Isleme - Lab 4: Kenar Tespit Filtreleri
//
// Derleme:
//   g++ -O2 -std=c++17 main.cpp -o lab4 `pkg-config --cflags --libs opencv4`
// Calistirma: ./lab4   (sonuclar "sonuclar" klasorune kaydedilir)

#include <opencv2/opencv.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <iostream>
#include <random>
#include <stack>
#include <vector>

using namespace cv;
using namespace std;

// ---------------------------------------------------------------- cekirdekler

Mat cekirdek(int satir, int sutun, vector<float> degerler) {
    Mat k(satir, sutun, CV_32F);
    for (int i = 0; i < satir; i++)
        for (int j = 0; j < sutun; j++) k.at<float>(i, j) = degerler[i * sutun + j];
    return k;
}

Mat prewittX = cekirdek(3, 3, {-1, 0, 1, -1, 0, 1, -1, 0, 1});
Mat prewittY = cekirdek(3, 3, {-1, -1, -1, 0, 0, 0, 1, 1, 1});
Mat sobelX = cekirdek(3, 3, {-1, 0, 1, -2, 0, 2, -1, 0, 1});
Mat sobelY = cekirdek(3, 3, {-1, -2, -1, 0, 0, 0, 1, 2, 1});
Mat laplace3 = cekirdek(3, 3, {0, 1, 0, 1, -4, 1, 0, 1, 0});

Mat gaussCekirdek(int n, double sigma) {
    Mat k(n, n, CV_32F);
    double toplam = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            double x = j - n / 2, y = i - n / 2;
            double v = exp(-(x * x + y * y) / (2 * sigma * sigma));
            k.at<float>(i, j) = (float)v;
            toplam += v;
        }
    k /= toplam;
    return k;
}

// Laplacian of Gaussian: LoG(x,y) = -1/(pi*s^4) * (1 - r^2/(2s^2)) * exp(-r^2/(2s^2))
Mat logCekirdek(int n, double sigma) {
    Mat k(n, n, CV_32F);
    double toplam = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            double x = j - n / 2, y = i - n / 2;
            double r2 = (x * x + y * y) / (2 * sigma * sigma);
            double v = -1.0 / (CV_PI * pow(sigma, 4)) * (1 - r2) * exp(-r2);
            k.at<float>(i, j) = (float)v;
            toplam += v;
        }
    k -= toplam / (n * n);  // toplami sifir olsun diye ortalama cikarildi
    return k;
}

// ---------------------------------------------------------------- yardimci fonksiyonlar

// cekirdegi float resim uzerinde gezdirir (kenarlarda en yakin piksel kullanilir)
Mat filtreUygula(const Mat& img, const Mat& k) {
    Mat out(img.size(), CV_32F);
    int kh = k.rows, kw = k.cols;
    for (int y = 0; y < img.rows; y++)
        for (int x = 0; x < img.cols; x++) {
            float t = 0;
            for (int i = 0; i < kh; i++)
                for (int j = 0; j < kw; j++) {
                    int yy = min(max(y + i - kh / 2, 0), img.rows - 1);
                    int xx = min(max(x + j - kw / 2, 0), img.cols - 1);
                    t += img.at<float>(yy, xx) * k.at<float>(i, j);
                }
            out.at<float>(y, x) = t;
        }
    return out;
}

Mat gaussYumusat(const Mat& f, int n = 5, double sigma = 1.0) { return filtreUygula(f, gaussCekirdek(n, sigma)); }

Mat buyukluk(const Mat& gx, const Mat& gy) {
    Mat m;
    magnitude(gx, gy, m);
    return m;
}

// |deger| goruntusu: her resim kendi 99.5. persentiline gore 0-255'e olceklenir
Mat gosterim(const Mat& f) {
    Mat a = abs(f);
    vector<float> v(a.begin<float>(), a.end<float>());
    size_t k = (size_t)(v.size() * 0.995);
    nth_element(v.begin(), v.begin() + k, v.end());
    float p = max(v[k], 1e-6f);
    Mat out;
    a.convertTo(out, CV_8U, 255.0 / p);
    return out;
}

// Laplacian / LoG sonucunda isaret degisimi olan yerler kenar kabul edilir
Mat sifirGecis(const Mat& L, double oran = 0.08) {
    double mx;
    minMaxLoc(abs(L), nullptr, &mx);
    float esik = (float)(oran * mx);
    Mat out(L.size(), CV_8U, Scalar(0));
    for (int y = 1; y < L.rows - 1; y++)
        for (int x = 1; x < L.cols - 1; x++) {
            float l = L.at<float>(y, x - 1), r = L.at<float>(y, x + 1);
            float u = L.at<float>(y - 1, x), d = L.at<float>(y + 1, x);
            if ((l * r < 0 && fabs(l - r) > esik) || (u * d < 0 && fabs(u - d) > esik)) out.at<uchar>(y, x) = 255;
        }
    return out;
}

double sureOlc(function<void()> f) {
    auto t0 = chrono::high_resolution_clock::now();
    f();
    auto t1 = chrono::high_resolution_clock::now();
    return chrono::duration<double, milli>(t1 - t0).count();
}

double enBuyukFark(const Mat& a, const Mat& b) {
    double mx;
    minMaxLoc(abs(a - b), nullptr, &mx);
    return mx;
}

// ---------------------------------------------------------------- 1-3) Prewitt ve Sobel (Gauss on islemli)

void madde1_2_3(const Mat& f) {
    Mat g = gaussYumusat(f);

    Mat px = filtreUygula(g, prewittX);
    Mat py = filtreUygula(g, prewittY);
    imwrite("sonuclar/m1_prewitt_x.png", gosterim(px));
    imwrite("sonuclar/m2_prewitt_y.png", gosterim(py));

    Mat sx = filtreUygula(g, sobelX);
    Mat sy = filtreUygula(g, sobelY);
    imwrite("sonuclar/m3_sobel_x.png", gosterim(sx));
    imwrite("sonuclar/m3_sobel_y.png", gosterim(sy));
    imwrite("sonuclar/m3_sobel_buyukluk.png", gosterim(buyukluk(sx, sy)));

    // kontrol: OpenCV'nin Sobel fonksiyonu ile ayni mi
    Mat cvx;
    Sobel(g, cvx, CV_32F, 1, 0, 3, 1, 0, BORDER_REPLICATE);
    cout << "[1-3] Sobel-x ile cv::Sobel arasindaki en buyuk fark: " << enBuyukFark(sx, cvx) << endl;
}

// ---------------------------------------------------------------- 4) Sobel ve Prewitt karsilastirmasi

void madde4(const Mat& f) {
    Mat g = gaussYumusat(f);
    Mat mp = buyukluk(filtreUygula(g, prewittX), filtreUygula(g, prewittY));
    Mat ms = buyukluk(filtreUygula(g, sobelX), filtreUygula(g, sobelY));
    imwrite("sonuclar/m4_prewitt_buyukluk.png", gosterim(mp));

    // gurultulu resimde de deneyelim
    Mat gurultu(f.size(), CV_32F);
    randn(gurultu, 0, 20);
    Mat gg = gaussYumusat(f + gurultu);
    Mat mpg = buyukluk(filtreUygula(gg, prewittX), filtreUygula(gg, prewittY));
    Mat msg = buyukluk(filtreUygula(gg, sobelX), filtreUygula(gg, sobelY));
    imwrite("sonuclar/m4_gurultulu_prewitt.png", gosterim(mpg));
    imwrite("sonuclar/m4_gurultulu_sobel.png", gosterim(msg));

    printf("[4] ortalama kenar siddeti: Prewitt %.1f, Sobel %.1f (Sobel/Prewitt = %.2f)\n", mean(mp)[0], mean(ms)[0],
           mean(ms)[0] / mean(mp)[0]);
    printf("    gurultu (sigma=20) eklenince ortalama siddet: Prewitt %.1f -> %.1f, Sobel %.1f -> %.1f\n", mean(mp)[0],
           mean(mpg)[0], mean(ms)[0], mean(msg)[0]);
}

// ---------------------------------------------------------------- 5) Laplacian

void madde5(const Mat& f) {
    Mat g = gaussYumusat(f);
    Mat L = filtreUygula(g, laplace3);
    imwrite("sonuclar/m5_laplacian.png", gosterim(L));
    imwrite("sonuclar/m5_laplacian_sifir_gecis.png", sifirGecis(L));

    Mat cvL;
    Laplacian(g, cvL, CV_32F, 1, 1, 0, BORDER_REPLICATE);  // ksize=1 -> ayni 4 komsulu cekirdek
    cout << "[5] Laplacian ile cv::Laplacian arasindaki en buyuk fark: " << enBuyukFark(L, cvL) << endl;
}

// ---------------------------------------------------------------- 6) LoG ve Gauss'suz filtreler

void madde6(const Mat& f) {
    Mat log7 = logCekirdek(7, 1.0);
    cout << "[6] 7x7 LoG cekirdeginin toplami: " << sum(log7)[0] << endl;
    Mat L = filtreUygula(f, log7);
    imwrite("sonuclar/m6_log.png", gosterim(L));
    imwrite("sonuclar/m6_log_sifir_gecis.png", sifirGecis(L));

    // ayni filtreler Gauss olmadan
    imwrite("sonuclar/m6_gausssuz_prewitt.png", gosterim(buyukluk(filtreUygula(f, prewittX), filtreUygula(f, prewittY))));
    imwrite("sonuclar/m6_gausssuz_sobel.png", gosterim(buyukluk(filtreUygula(f, sobelX), filtreUygula(f, sobelY))));
    imwrite("sonuclar/m6_gausssuz_laplacian.png", gosterim(filtreUygula(f, laplace3)));
}

// ---------------------------------------------------------------- haftalik: sifirdan Canny

// 1) gurultu bastirma: 5x5 Gauss
Mat gaussFiltre5x5(const Mat& f, double sigma = 1.4) { return filtreUygula(f, gaussCekirdek(5, sigma)); }

// 2) Sobel ile gradyan buyuklugu ve yonu (derece, 0-180)
void sobelGradyan(const Mat& f, Mat& mag, Mat& aci) {
    Mat gx = filtreUygula(f, sobelX), gy = filtreUygula(f, sobelY);
    mag = Mat(f.size(), CV_32F);
    aci = Mat(f.size(), CV_32F);
    for (int y = 0; y < f.rows; y++)
        for (int x = 0; x < f.cols; x++) {
            float a = gx.at<float>(y, x), b = gy.at<float>(y, x);
            mag.at<float>(y, x) = sqrt(a * a + b * b);
            float d = (float)(atan2(b, a) * 180 / CV_PI);
            if (d < 0) d += 180;
            aci.at<float>(y, x) = d;
        }
}

// 3) non-maximum suppression: gradyan yonundeki iki komsudan buyuk degilse silinir
Mat nonMaxSuppression(const Mat& mag, const Mat& aci) {
    Mat out(mag.size(), CV_32F, Scalar(0));
    for (int y = 1; y < mag.rows - 1; y++)
        for (int x = 1; x < mag.cols - 1; x++) {
            float a = aci.at<float>(y, x), m = mag.at<float>(y, x), q, r;
            if (a < 22.5 || a >= 157.5) {  // yatay
                q = mag.at<float>(y, x + 1);
                r = mag.at<float>(y, x - 1);
            } else if (a < 67.5) {  // 45 derece
                q = mag.at<float>(y + 1, x + 1);
                r = mag.at<float>(y - 1, x - 1);
            } else if (a < 112.5) {  // dikey
                q = mag.at<float>(y + 1, x);
                r = mag.at<float>(y - 1, x);
            } else {  // 135 derece
                q = mag.at<float>(y + 1, x - 1);
                r = mag.at<float>(y - 1, x + 1);
            }
            if (m >= q && m >= r) out.at<float>(y, x) = m;
        }
    return out;
}

// 4) hysteresis: yuksek esigi gecenler guclu kenar; dusuk esigi gecip guclu kenara bagli olanlar da eklenir
Mat histerezis(const Mat& nms, float dusuk, float yuksek) {
    Mat out(nms.size(), CV_8U, Scalar(0));
    stack<Point> s;
    for (int y = 0; y < nms.rows; y++)
        for (int x = 0; x < nms.cols; x++)
            if (nms.at<float>(y, x) >= yuksek) {
                out.at<uchar>(y, x) = 255;
                s.push(Point(x, y));
            }
    while (!s.empty()) {
        Point p = s.top();
        s.pop();
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int xx = p.x + dx, yy = p.y + dy;
                if (xx < 0 || yy < 0 || xx >= nms.cols || yy >= nms.rows) continue;
                if (out.at<uchar>(yy, xx) == 0 && nms.at<float>(yy, xx) >= dusuk) {
                    out.at<uchar>(yy, xx) = 255;
                    s.push(Point(xx, yy));
                }
            }
    }
    return out;
}

Mat cannyKendi(const Mat& f, float dusuk, float yuksek, bool kaydet = false) {
    Mat g = gaussFiltre5x5(f);
    Mat mag, aci;
    sobelGradyan(g, mag, aci);
    Mat nms = nonMaxSuppression(mag, aci);
    Mat sonuc = histerezis(nms, dusuk, yuksek);
    if (kaydet) {
        Mat g8, aci8;
        g.convertTo(g8, CV_8U);
        aci.convertTo(aci8, CV_8U, 255.0 / 180.0);
        Mat aciRenkli;
        applyColorMap(aci8, aciRenkli, COLORMAP_HSV);
        Mat gucluZayif(nms.size(), CV_8U, Scalar(0));
        gucluZayif.setTo(128, nms >= dusuk);
        gucluZayif.setTo(255, nms >= yuksek);
        imwrite("sonuclar/canny_1_gauss.png", g8);
        imwrite("sonuclar/canny_2_gradyan.png", gosterim(mag));
        imwrite("sonuclar/canny_2_aci.png", aciRenkli);
        imwrite("sonuclar/canny_3_nms.png", gosterim(nms));
        imwrite("sonuclar/canny_4_guclu_zayif.png", gucluZayif);
        imwrite("sonuclar/canny_5_sonuc.png", sonuc);
    }
    return sonuc;
}

// ---------------------------------------------------------------- 7) OpenCV Canny ve karsilastirma

void madde7(const Mat& gri, const Mat& f) {
    Mat g8;
    GaussianBlur(gri, g8, Size(5, 5), 1.4);
    Mat cvCanny;
    Canny(g8, cvCanny, 50, 150, 3, true);
    imwrite("sonuclar/m7_canny_opencv.png", cvCanny);

    Mat kendi = cannyKendi(f, 50, 150, true);
    int ortak = countNonZero(kendi & cvCanny);
    printf("[7] kenar piksel sayisi: OpenCV Canny %d, kendi Canny %d, ortak %d (OpenCV'nin %%%.1f'i)\n",
           countNonZero(cvCanny), countNonZero(kendi), ortak, 100.0 * ortak / max(1, countNonZero(cvCanny)));

    // calisma sureleri (ayni resim)
    Mat t;
    printf("    sureler (%dx%d):\n", gri.cols, gri.rows);
    printf("      Prewitt (Gauss + x + y)  : %7.1f ms\n", sureOlc([&] {
               Mat g = gaussYumusat(f);
               t = buyukluk(filtreUygula(g, prewittX), filtreUygula(g, prewittY));
           }));
    printf("      Sobel (Gauss + x + y)    : %7.1f ms\n", sureOlc([&] {
               Mat g = gaussYumusat(f);
               t = buyukluk(filtreUygula(g, sobelX), filtreUygula(g, sobelY));
           }));
    printf("      Laplacian (Gauss + 3x3)  : %7.1f ms\n", sureOlc([&] { t = filtreUygula(gaussYumusat(f), laplace3); }));
    printf("      LoG 7x7                  : %7.1f ms\n", sureOlc([&] { t = filtreUygula(f, logCekirdek(7, 1.0)); }));
    printf("      OpenCV Canny             : %7.1f ms\n", sureOlc([&] {
               Mat a;
               GaussianBlur(gri, a, Size(5, 5), 1.4);
               Canny(a, t, 50, 150, 3, true);
           }));
    printf("      kendi Canny              : %7.1f ms\n", sureOlc([&] { t = cannyKendi(f, 50, 150); }));
}

// ---------------------------------------------------------------- 7b) sentetik resimde sayisal dogruluk

// kenar haritasini gercek kenarla karsilastirir: tolerans piksel icindeki eslesmeler dogru sayilir
//   precision = tahmin edilen kenarlarin kacinin yakininda gercek kenar var
//   recall    = gercek kenarlarin kacinin yakininda tahmin var
struct Skor {
    double precision, recall, f1;
};

Skor dogrulukOlc(const Mat& tahmin, const Mat& gercek, int tolerans) {
    Mat k = getStructuringElement(MORPH_RECT, Size(2 * tolerans + 1, 2 * tolerans + 1));
    Mat gercekGenis, tahminGenis;
    dilate(gercek, gercekGenis, k);
    dilate(tahmin, tahminGenis, k);
    int nTahmin = countNonZero(tahmin), nGercek = countNonZero(gercek);
    int dogruTahmin = countNonZero(tahmin & gercekGenis);
    int bulunanGercek = countNonZero(gercek & tahminGenis);
    Skor s;
    s.precision = nTahmin ? (double)dogruTahmin / nTahmin : 0.0;
    s.recall = nGercek ? (double)bulunanGercek / nGercek : 0.0;
    s.f1 = (s.precision + s.recall) > 0 ? 2 * s.precision * s.recall / (s.precision + s.recall) : 0.0;
    return s;
}

void madde7Dogruluk() {
    const int tolerans = 2;           // eslestirme toleransi (piksel)
    const double gradyanOran = 0.25;  // Prewitt/Sobel: esik = oran * en buyuk siddet
    const double sifirGecisOran = 0.08;  // Laplacian/LoG: sifirGecis varsayilan orani
    const float cannyDusuk = 50, cannyYuksek = 150;

    // sentetik resim: duz zemin (50) uzerinde dikdortgen (200), daire (130) ve egik kalin cizgi (220)
    Mat etiket(256, 256, CV_8U, Scalar(0));
    rectangle(etiket, Point(30, 40), Point(110, 120), Scalar(1), FILLED);
    circle(etiket, Point(180, 80), 38, Scalar(2), FILLED);
    line(etiket, Point(40, 220), Point(220, 160), Scalar(3), 5);
    Mat lut(1, 256, CV_8U, Scalar(0));
    lut.at<uchar>(0, 0) = 50;
    lut.at<uchar>(0, 1) = 200;
    lut.at<uchar>(0, 2) = 130;
    lut.at<uchar>(0, 3) = 220;
    Mat temiz8;
    LUT(etiket, lut, temiz8);

    // gercek kenar: sekillerin sinirindaki ic piksel
    Mat sekil = etiket > 0, ic, gercek;
    erode(sekil, ic, getStructuringElement(MORPH_CROSS, Size(3, 3)));
    gercek = sekil & ~ic;

    // gurultulu surum: sigma = 20 Gauss gurultusu (sabit tohum), 0-255'e kirpilir
    Mat gurultu(temiz8.size(), CV_32F), gurultulu8;
    RNG rng(12345);
    rng.fill(gurultu, RNG::NORMAL, 0, 20);
    Mat t32;
    temiz8.convertTo(t32, CV_32F);
    cv::Mat(t32 + gurultu).convertTo(gurultulu8, CV_8U);  // saturate_cast ile kirpar

    imwrite("sonuclar/m7_sentetik_temiz.png", temiz8);
    imwrite("sonuclar/m7_sentetik_gurultulu.png", gurultulu8);
    imwrite("sonuclar/m7_gercek_kenar.png", gercek);

    struct Yontem {
        string ad, dosya, esik;
        function<Mat(const Mat&)> uygula;  // 8 bit resim -> ikili kenar haritasi
    };
    auto gradyanYontemi = [&](const Mat& kx, const Mat& ky) {
        return [&, kx, ky](const Mat& r8) {
            Mat f, g;
            r8.convertTo(f, CV_32F);
            g = gaussYumusat(f);
            Mat m = buyukluk(filtreUygula(g, kx), filtreUygula(g, ky));
            double mx;
            minMaxLoc(m, nullptr, &mx);
            return Mat(m > gradyanOran * mx);
        };
    };
    vector<Yontem> yontemler = {
        {"Prewitt", "prewitt", "0.25 x en buyuk siddet", gradyanYontemi(prewittX, prewittY)},
        {"Sobel", "sobel", "0.25 x en buyuk siddet", gradyanYontemi(sobelX, sobelY)},
        {"Laplacian", "laplacian", "sifir gecis, 0.08 x en buyuk |L|",
         [&](const Mat& r8) {
             Mat f;
             r8.convertTo(f, CV_32F);
             return sifirGecis(filtreUygula(gaussYumusat(f), laplace3), sifirGecisOran);
         }},
        {"LoG 7x7", "log", "sifir gecis, 0.08 x en buyuk |L|",
         [&](const Mat& r8) {
             Mat f;
             r8.convertTo(f, CV_32F);
             return sifirGecis(filtreUygula(f, logCekirdek(7, 1.0)), sifirGecisOran);
         }},
        {"OpenCV Canny", "canny_opencv", "50 / 150",
         [&](const Mat& r8) {
             Mat g, c;
             GaussianBlur(r8, g, Size(5, 5), 1.4);
             Canny(g, c, cannyDusuk, cannyYuksek, 3, true);
             return c;
         }},
        {"Kendi Canny", "canny_kendi", "50 / 150",
         [&](const Mat& r8) {
             Mat f;
             r8.convertTo(f, CV_32F);
             return cannyKendi(f, cannyDusuk, cannyYuksek);
         }},
    };

    printf("[7] sentetik resim (256x256) dogruluk, tolerans = %d piksel, gercek kenar = %d piksel\n", tolerans,
           countNonZero(gercek));
    printf("    %-13s %-33s | %-26s | %-26s\n", "yontem", "esik", "temiz (P / R / F1)", "gurultulu (P / R / F1)");
    for (const Yontem& y : yontemler) {
        Mat kt = y.uygula(temiz8), kg = y.uygula(gurultulu8);
        imwrite("sonuclar/m7_dogruluk_" + y.dosya + "_temiz.png", kt);
        imwrite("sonuclar/m7_dogruluk_" + y.dosya + "_gurultulu.png", kg);
        Skor st = dogrulukOlc(kt, gercek, tolerans), sg = dogrulukOlc(kg, gercek, tolerans);
        printf("    %-13s %-33s | %.3f / %.3f / %.3f      | %.3f / %.3f / %.3f\n", y.ad.c_str(), y.esik.c_str(),
               st.precision, st.recall, st.f1, sg.precision, sg.recall, sg.f1);
    }
}

int main() {
    filesystem::create_directories("sonuclar");
    Mat gri = imread("brick_gray.jpg", IMREAD_GRAYSCALE);
    Mat turuncu = imread("brick_orange.jpg", IMREAD_GRAYSCALE);
    if (gri.empty() || turuncu.empty()) {
        cout << "resimler bulunamadi (brick_gray.jpg, brick_orange.jpg)" << endl;
        return 1;
    }
    Mat f;
    gri.convertTo(f, CV_32F);

    madde1_2_3(f);
    madde4(f);
    madde5(f);
    madde6(f);
    madde7(gri, f);
    madde7Dogruluk();

    // turuncu tugla icin de Canny sonucu
    Mat f2;
    turuncu.convertTo(f2, CV_32F);
    imwrite("sonuclar/canny_turuncu_tugla.png", cannyKendi(f2, 50, 150));
    return 0;
}

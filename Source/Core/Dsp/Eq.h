// EQ（3 章）: ローカット、低域、中域、高域、ハイカット。低域・中域・高域は、ベル・ローシェルフ・ハイシェルフから形を選ぶ
// （初期値は、低域がローシェルフ、中域がベル、高域がハイシェルフ）。
// 双二次 10 段（各帯域 2 段まで。ベルは 1 段）。使わない段は素通しの係数にする。
#pragma once

#include "../Params.h"
#include "Biquad.h"

#include <array>

namespace vcab::tone
{

class Eq
{
public:
    static constexpr int kSections = 10;
    using Chain = std::array<BiquadCoeffs, kSections>;

    // 帯域（段の組）。Band::all は全部
    enum Band : unsigned { lowCutBand = 1u, lowBand = 2u, midBand = 4u, highBand = 8u, highCutBand = 16u, allBands = 31u };

    // 設定から全段の係数を作る（音の処理と画面の曲線で同じものを使う）
    static Chain design (const EqSettings& s, double fs);
    // bands の帯域の段だけ作り直す（ほかの段はそのまま）
    static void designBands (Chain& c, unsigned bands, const EqSettings& s, double fs);
    // 周波数 f での増減（dB）
    static double responseDb (const Chain& chain, double f, double fs);

    void prepare (double fs);
    // ブロックごとに呼ぶ。連続の値（周波数、増減、幅）はなめらかに追い、
    // 段の数が変わる切り替え（形、傾き、オン/オフ）は、新旧の係数の出力をクロスフェードする
    void setTarget (const EqSettings& s);
    void process (float* data, int n);

private:
    // 連続の値（周波数と幅は対数、増減は dB）
    struct Continuous
    {
        std::array<double, 11> v {};
        static Continuous from (const EqSettings& s);
        void applyTo (EqSettings& s) const;
    };
    // 段の数を変える値
    struct Discrete
    {
        bool lowCutOn = true, highCutOn = true;
        Shape lowShape = Shape::lowShelf, midShape = Shape::bell, highShape = Shape::highShelf;
        Slope lowCutSlope = Slope::db24, lowSlope = Slope::db24, midSlope = Slope::db24, highSlope = Slope::db24, highCutSlope = Slope::db24;
        static Discrete from (const EqSettings& s);
        void applyTo (EqSettings& s) const;
        bool operator== (const Discrete& o) const;
        bool operator!= (const Discrete& o) const { return ! (*this == o); }
    };
    struct Path
    {
        Discrete discrete;
        std::array<Biquad, kSections> sections;
        Chain coeffs;  // いまの係数（帯域ごとに作り直すときの元）
        double process (double x);
        void setCoeffs (const Chain& c);
        void redesign (unsigned bands, const EqSettings& s, double fs);
    };

    double fs = 48000.0;
    Continuous current, target;
    Discrete targetDiscrete;
    std::array<Path, 2> paths;
    int active = 0;
    double fade = 1.0;     // 1 なら active だけ。0〜1 の間は、もう片方（古い方）から active へ移っている途中
    double fadeStep = 0.0;
    double smoothCoef = 0.0;
    int untilUpdate = 0;
    bool fresh = true;     // prepare の直後（最初の設定は、追わずにそのまま使う）

    void redesign (unsigned bands);
    unsigned stepContinuous(); // 連続の値を 1 歩追う。返り値は動いた値の帯域（Band の組み合わせ）
};

} // namespace vcab::tone

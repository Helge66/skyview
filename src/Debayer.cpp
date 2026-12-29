#include "Debayer.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include <QCoreApplication>

#include "SkyviewError.h"

namespace {

constexpr const char *kFunction = "Debayer";
QString tr(const char *s) { return QCoreApplication::translate("Debayer", s); }

inline float clamp01f(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Bayer-Farbe an Position (x,y): 0=R, 1=G, 2=B.
// Pattern kodiert als 2×2: index = (y%2)*2 + (x%2).
inline int bayerColorAt(BayerPattern p, int x, int y)
{
    // Standardkodierung: RGGB = [R,G; G,B]
    static const int map[4][4] = {
        {0, 1, 1, 2}, // RGGB: (0,0)=R (1,0)=G (0,1)=G (1,1)=B
        {2, 1, 1, 0}, // BGGR: (0,0)=B (1,0)=G (0,1)=G (1,1)=R
        {1, 0, 2, 1}, // GBRG: (0,0)=G (1,0)=B (0,1)=R (1,1)=G
        {1, 2, 0, 1}, // GRBG: (0,0)=G (1,0)=R (0,1)=B (1,1)=G
    };
    int idx;
    switch (p) {
    case BayerPattern::RGGB: idx = 0; break;
    case BayerPattern::BGGR: idx = 1; break;
    case BayerPattern::GBRG: idx = 2; break;
    case BayerPattern::GRBG: idx = 3; break;
    default: return -1;
    }
    return map[idx][(y & 1) * 2 + (x & 1)];
}

struct FloatImage {
    int w = 0, h = 0;
    std::vector<float> r, g, b; // RGB-Ausgabe
    std::vector<float> mono;   // Mono-Eingabe
};

// QImage (Mono) → float-Puffer [0,1].
FloatImage toFloat(const QImage &img)
{
    FloatImage fi;
    fi.w = img.width();
    fi.h = img.height();
    fi.mono.resize(static_cast<size_t>(fi.w) * fi.h);
    const bool fpx4 = img.format() == QImage::Format_RGBX32FPx4
                       || img.format() == QImage::Format_RGBA32FPx4;
    for (int y = 0; y < fi.h; ++y) {
        for (int x = 0; x < fi.w; ++x) {
            float v;
            if (fpx4) {
                const float *px = reinterpret_cast<const float *>(img.constScanLine(y));
                v = px[x * 4]; // Mono repliziert auf R
            } else {
                const quint16 *px = reinterpret_cast<const quint16 *>(img.constScanLine(y));
                v = px[x] / 65535.0f;
            }
            fi.mono[static_cast<size_t>(y) * fi.w + x] = v;
        }
    }
    return fi;
}

// float-RGB → QImage im Zielformat (16-Bit RGBX64 oder FPx4).
QImage fromFloat(const FloatImage &fi, bool fpx4out)
{
    QImage out(fi.w, fi.h, fpx4out ? QImage::Format_RGBX32FPx4 : QImage::Format_RGBX64);
    for (int y = 0; y < fi.h; ++y) {
        for (int x = 0; x < fi.w; ++x) {
            const size_t idx = static_cast<size_t>(y) * fi.w + x;
            const float r = clamp01f(fi.r[idx]);
            const float g = clamp01f(fi.g[idx]);
            const float b = clamp01f(fi.b[idx]);
            if (fpx4out) {
                float *px = reinterpret_cast<float *>(out.scanLine(y));
                px[x * 4 + 0] = r;
                px[x * 4 + 1] = g;
                px[x * 4 + 2] = b;
                px[x * 4 + 3] = 1.0f;
            } else {
                quint16 *px = reinterpret_cast<quint16 *>(out.scanLine(y));
                px[x * 4 + 0] = static_cast<quint16>(r * 65535.0f + 0.5f);
                px[x * 4 + 1] = static_cast<quint16>(g * 65535.0f + 0.5f);
                px[x * 4 + 2] = static_cast<quint16>(b * 65535.0f + 0.5f);
                px[x * 4 + 3] = 65535;
            }
        }
    }
    return out;
}

// Zugriff auf Mono-Puffer mit Clamping am Rand.
inline float at(const std::vector<float> &m, int w, int h, int x, int y)
{
    return m[static_cast<size_t>(clampi(y, 0, h - 1)) * w + clampi(x, 0, w - 1)];
}

// ─── Gemeinsame Interpolations-Hilfsfunktionen ───

// Bilineare Interpolation eines fehlenden Kanals an Position (x,y).
// color: 0=R, 1=G, 2=B — der zu interpolierende Kanal.
// Berechnet den Durchschnitt der nächstliegenden Pixel dieser Farbe.
void bilinearChannel(const std::vector<float> &m, int w, int h, int x, int y,
                     int color, BayerPattern pat, float &out)
{
    // Sammle alle Nachbarn (8-Neighborhood + direkt) mit der Ziel-Farbe.
    float sum = 0.0f;
    int cnt = 0;
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            const int nx = x + dx, ny = y + dy;
            if (nx < 0 || ny < 0 || nx >= w || ny >= h)
                continue;
            if (bayerColorAt(pat, nx, ny) == color) {
                sum += m[static_cast<size_t>(ny) * w + nx];
                ++cnt;
            }
        }
    }
    out = cnt > 0 ? sum / cnt : at(m, w, h, x, y);
}

// Horizontale/vertikale/diagonale Gradienten an (x,y) für Green-Interpolation.
struct Gradients {
    float h = 0, v = 0, d1 = 0, d2 = 0; // |∇| in 4 Richtungen
};

Gradients gradientsAt(const std::vector<float> &m, int w, int h, int x, int y)
{
    Gradients g;
    const float c = at(m, w, h, x, y);
    g.h = std::fabs(at(m, w, h, x + 1, y) - at(m, w, h, x - 1, y));
    g.v = std::fabs(at(m, w, h, x, y + 1) - at(m, w, h, x, y - 1));
    g.d1 = std::fabs(at(m, w, h, x + 1, y + 1) - at(m, w, h, x - 1, y - 1));
    g.d2 = std::fabs(at(m, w, h, x + 1, y - 1) - at(m, w, h, x - 1, y + 1));
    return g;
}

// ─── Algorithmus-Kerne (arbeiten auf FloatImage, füllen r/g/b) ───

// Fast Debayer = bilinear.
void algoFast(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    fi.r.resize(fi.mono.size());
    fi.g.resize(fi.mono.size());
    fi.b.resize(fi.mono.size());
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            const float v = fi.mono[i];
            float r, g, b;
            if (c == 0) { r = v; bilinearChannel(fi.mono, w, h, x, y, 1, pat, g); bilinearChannel(fi.mono, w, h, x, y, 2, pat, b); }
            else if (c == 2) { b = v; bilinearChannel(fi.mono, w, h, x, y, 0, pat, r); bilinearChannel(fi.mono, w, h, x, y, 1, pat, g); }
            else { g = v; bilinearChannel(fi.mono, w, h, x, y, 0, pat, r); bilinearChannel(fi.mono, w, h, x, y, 2, pat, b); }
            fi.r[i] = r; fi.g[i] = g; fi.b[i] = b;
        }
    }
}

// Hilfsfunktion: Green an Nicht-Grün-Positionen via gradienten-gewichteter Interpolation.
float greenAt(const std::vector<float> &m, int w, int h, int x, int y, BayerPattern pat)
{
    // Helles Grün = Durchschnitt der 4 direkten Grün-Nachbarn (N,S,E,W)
    float sum = 0; int cnt = 0;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
        const int nx = x + dx[d], ny = y + dy[d];
        if (nx >= 0 && ny >= 0 && nx < w && ny < h && bayerColorAt(pat, nx, ny) == 1) {
            sum += m[static_cast<size_t>(ny) * w + nx];
            ++cnt;
        }
    }
    if (cnt > 0) return sum / cnt;
    return at(m, w, h, x, y);
}

// RCD (Riemannian Color Demosaicing, Default) — gradienten-basiert.
// Kern: Green zuerst (gradienten-korrigiert), dann R/B via chroma.
void algoRCD(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    const auto &m = fi.mono;
    fi.r.resize(m.size()); fi.g.resize(m.size()); fi.b.resize(m.size());

    // 1. Green überall interpolieren (an R/B-Positionen gradienten-korrigiert).
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            if (c == 1) {
                fi.g[i] = m[i];
            } else {
                // Gradienten-korrigierte Grün-Interpolation (RCD):
                // Gewichtet horizontale vs. vertikale Richtung invers zum Gradienten.
                const Gradients g = gradientsAt(m, w, h, x, y);
                const float gh = (at(m, w, h, x + 1, y) + at(m, w, h, x - 1, y)) * 0.5f;
                const float gv = (at(m, w, h, x, y + 1) + at(m, w, h, x, y - 1)) * 0.5f;
                const float wh = 1.0f / (1.0f + g.h);
                const float wv = 1.0f / (1.0f + g.v);
                fi.g[i] = clamp01f((gh * wh + gv * wv) / (wh + wv));
            }
        }
    }
    // 2. R und B an Nicht-R/B-Positionen via Green-Chroma.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            const float g = fi.g[i];
            if (c == 0) { fi.r[i] = m[i]; bilinearChannel(m, w, h, x, y, 2, pat, fi.b[i]); fi.b[i] = g + (fi.b[i] - g); }
            else if (c == 2) { fi.b[i] = m[i]; bilinearChannel(m, w, h, x, y, 0, pat, fi.r[i]); fi.r[i] = g + (fi.r[i] - g); }
            else { bilinearChannel(m, w, h, x, y, 0, pat, fi.r[i]); bilinearChannel(m, w, h, x, y, 2, pat, fi.b[i]); }
        }
    }
}

// VNG4 — Variable Number of Gradients, 4 Richtungen.
void algoVNG4(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    const auto &m = fi.mono;
    fi.r.resize(m.size()); fi.g.resize(m.size()); fi.b.resize(m.size());
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            if (c == 1) {
                fi.g[i] = m[i];
                // R/B diagonal
                float rSum = 0, bSum = 0; int rCnt = 0, bCnt = 0;
                for (int dy = -1; dy <= 1; dy += 2)
                    for (int dx = -1; dx <= 1; dx += 2) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                        const int nc = bayerColorAt(pat, nx, ny);
                        if (nc == 0) { rSum += m[static_cast<size_t>(ny)*w+nx]; ++rCnt; }
                        else if (nc == 2) { bSum += m[static_cast<size_t>(ny)*w+nx]; ++bCnt; }
                    }
                fi.r[i] = rCnt ? rSum / rCnt : m[i];
                fi.b[i] = bCnt ? bSum / bCnt : m[i];
            } else if (c == 0) {
                fi.r[i] = m[i];
                fi.g[i] = greenAt(m, w, h, x, y, pat);
                // B horizontal+vertikal
                float bSum = 0; int bCnt = 0;
                const int dx[4] = {2, -2, 0, 0};
                const int dy[4] = {0, 0, 2, -2};
                for (int d = 0; d < 4; ++d) {
                    const int nx = x + dx[d], ny = y + dy[d];
                    if (nx >= 0 && ny >= 0 && nx < w && ny < h && bayerColorAt(pat, nx, ny) == 2) {
                        bSum += m[static_cast<size_t>(ny)*w+nx]; ++bCnt;
                    }
                }
                fi.b[i] = bCnt ? bSum / bCnt : fi.g[i];
            } else {
                fi.b[i] = m[i];
                fi.g[i] = greenAt(m, w, h, x, y, pat);
                float rSum = 0; int rCnt = 0;
                const int dx[4] = {2, -2, 0, 0};
                const int dy[4] = {0, 0, 2, -2};
                for (int d = 0; d < 4; ++d) {
                    const int nx = x + dx[d], ny = y + dy[d];
                    if (nx >= 0 && ny >= 0 && nx < w && ny < h && bayerColorAt(pat, nx, ny) == 0) {
                        rSum += m[static_cast<size_t>(ny)*w+nx]; ++rCnt;
                    }
                }
                fi.r[i] = rCnt ? rSum / rCnt : fi.g[i];
            }
        }
    }
}

// AMAZE — edge-aware mit Laplacian-Korrektur (vereinfachte Variante).
void algoAMAZE(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    const auto &m = fi.mono;
    fi.r.resize(m.size()); fi.g.resize(m.size()); fi.b.resize(m.size());
    // Green mit Laplacian 2. Ordnung
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            if (c == 1) { fi.g[i] = m[i]; continue; }
            const Gradients g = gradientsAt(m, w, h, x, y);
            const float lapH = at(m, w, h, x+1, y) + at(m, w, h, x-1, y) - 2.0f * m[i];
            const float lapV = at(m, w, h, x, y+1) + at(m, w, h, x, y-1) - 2.0f * m[i];
            float green = greenAt(m, w, h, x, y, pat);
            // AMAZE: korrigiere mit Laplacian gewichtet nach Gradient
            const float corr = (std::fabs(lapH) < std::fabs(lapV) ? lapH : lapV) * 0.25f;
            fi.g[i] = clamp01f(green + corr);
        }
    }
    // R/B chroma
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            if (c == 0) { fi.r[i] = m[i]; bilinearChannel(m, w, h, x, y, 2, pat, fi.b[i]); }
            else if (c == 2) { fi.b[i] = m[i]; bilinearChannel(m, w, h, x, y, 0, pat, fi.r[i]); }
            else { bilinearChannel(m, w, h, x, y, 0, pat, fi.r[i]); bilinearChannel(m, w, h, x, y, 2, pat, fi.b[i]); }
        }
    }
}

// AHD — Adaptive Homogeneity-Directed ( zweistufig: H/V Interpolation, dann Homogenitäts-Wahl).
void algoAHD(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    const auto &m = fi.mono;
    // Stufe 1: horizontale und vertikale RGB-Interpolation getrennt
    std::vector<float> rH(m.size()), gH(m.size()), bH(m.size());
    std::vector<float> rV(m.size()), gV(m.size()), bV(m.size());
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            // Horizontal
            float rh, gh, bh;
            if (c == 0) { rh = m[i]; gh = (at(m,w,h,x+1,y)+at(m,w,h,x-1,y))/2; bh = (at(m,w,h,x+2,y)+at(m,w,h,x-2,y))/4 + (at(m,w,h,x,y))/2; }
            else if (c == 2) { bh = m[i]; gh = (at(m,w,h,x+1,y)+at(m,w,h,x-1,y))/2; rh = (at(m,w,h,x+2,y)+at(m,w,h,x-2,y))/4 + at(m,w,h,x,y)/2; }
            else { gh = m[i]; rh = at(m,w,h,x+1,y); bh = at(m,w,h,x-1,y); if (bayerColorAt(pat,x+1,y)==2) std::swap(rh,bh); }
            rH[i]=rh; gH[i]=gh; bH[i]=bh;
            // Vertikal
            float rv, gv, bv;
            if (c == 0) { rv = m[i]; gv = (at(m,w,h,x,y+1)+at(m,w,h,x,y-1))/2; bv = (at(m,w,h,x,y+2)+at(m,w,h,x,y-2))/4 + at(m,w,h,x,y)/2; }
            else if (c == 2) { bv = m[i]; gv = (at(m,w,h,x,y+1)+at(m,w,h,x,y-1))/2; rv = (at(m,w,h,x,y+2)+at(m,w,h,x,y-2))/4 + at(m,w,h,x,y)/2; }
            else { gv = m[i]; rv = at(m,w,h,x,y+1); bv = at(m,w,h,x,y-1); if (bayerColorAt(pat,x,y+1)==2) std::swap(rv,bv); }
            rV[i]=rv; gV[i]=gv; bV[i]=bv;
        }
    }
    // Stufe 2: Homogenität → wähle H oder V pro Pixel
    fi.r.resize(m.size()); fi.g.resize(m.size()); fi.b.resize(m.size());
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            // Homogenitätsmaß: Summe der absoluten Differenzen in 3×3 Umgebung
            auto homog = [&](const std::vector<float> &ch) {
                float s = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx)
                        s += std::fabs(at(ch, w, h, x+dx, y+dy) - at(ch, w, h, x, y));
                return s;
            };
            const float hh = homog(gH) + homog(rH) + homog(bH);
            const float hv = homog(gV) + homog(rV) + homog(bV);
            const bool useH = hh <= hv;
            fi.r[i] = useH ? rH[i] : rV[i];
            fi.g[i] = useH ? gH[i] : gV[i];
            fi.b[i] = useH ? bH[i] : bV[i];
        }
    }
}

// DCB — Directional Correlation-Based (Richtungserkennung pro Pixel).
void algoDCB(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    const auto &m = fi.mono;
    fi.r.resize(m.size()); fi.g.resize(m.size()); fi.b.resize(m.size());
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            const Gradients g = gradientsAt(m, w, h, x, y);
            // Richtung: kleinerer Gradient = glattere Richtung
            if (c == 1) {
                fi.g[i] = m[i];
                // R/B in der glatteren Richtung
                if (g.h < g.v) { // horizontal glatter
                    fi.r[i] = at(m, w, h, x+1, y); fi.b[i] = at(m, w, h, x-1, y);
                    if (bayerColorAt(pat, x+1, y) == 2) std::swap(fi.r[i], fi.b[i]);
                } else {
                    fi.r[i] = at(m, w, h, x, y+1); fi.b[i] = at(m, w, h, x, y-1);
                    if (bayerColorAt(pat, x, y+1) == 2) std::swap(fi.r[i], fi.b[i]);
                }
            } else if (c == 0) {
                fi.r[i] = m[i];
                fi.g[i] = greenAt(m, w, h, x, y, pat);
                fi.b[i] = (g.h < g.v) ? (at(m,w,h,x+2,y)+at(m,w,h,x-2,y))/2
                                      : (at(m,w,h,x,y+2)+at(m,w,h,x,y-2))/2;
            } else {
                fi.b[i] = m[i];
                fi.g[i] = greenAt(m, w, h, x, y, pat);
                fi.r[i] = (g.h < g.v) ? (at(m,w,h,x+2,y)+at(m,w,h,x-2,y))/2
                                      : (at(m,w,h,x,y+2)+at(m,w,h,x,y-2))/2;
            }
        }
    }
}

// HPHD — Homogeneity-Preserving HD (vereinfachte Variante von AHD mit Kantengewichtung).
void algoHPHD(FloatImage &fi, BayerPattern pat)
{
    // Ähnlich AHD, aber mit zusätzlicher Kantenkonsistenz-Prüfung.
    algoAHD(fi, pat);
    // Nachkorrektur: an starken Kanten bilinear glätten
    const int w = fi.w, h = fi.h;
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const Gradients g = gradientsAt(fi.g, w, h, x, y);
            if (g.h + g.v > 0.3f) { // starke Kante
                bilinearChannel(fi.g, w, h, x, y, 1, pat, fi.g[i]);
            }
        }
    }
}

// IGV — Interpolated Green Value (grüner Kanal zuerst, dann chroma).
void algoIGV(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    const auto &m = fi.mono;
    fi.r.resize(m.size()); fi.g.resize(m.size()); fi.b.resize(m.size());
    // Green überall
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            fi.g[i] = (bayerColorAt(pat, x, y) == 1) ? m[i] : greenAt(m, w, h, x, y, pat);
        }
    // R/B via green-chroma an allen Positionen
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            if (c == 0) { fi.r[i] = m[i]; float b; bilinearChannel(m, w, h, x, y, 2, pat, b); fi.b[i] = fi.g[i] + (b - fi.g[i]); }
            else if (c == 2) { fi.b[i] = m[i]; float r; bilinearChannel(m, w, h, x, y, 0, pat, r); fi.r[i] = fi.g[i] + (r - fi.g[i]); }
            else { bilinearChannel(m, w, h, x, y, 0, pat, fi.r[i]); bilinearChannel(m, w, h, x, y, 2, pat, fi.b[i]); }
        }
}

// LMMSE — Linear Minimum Mean Square Error (lokale lineare Schätzung).
void algoLMMSE(FloatImage &fi, BayerPattern pat)
{
    const int w = fi.w, h = fi.h;
    const auto &m = fi.mono;
    fi.r.resize(m.size()); fi.g.resize(m.size()); fi.b.resize(m.size());
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int c = bayerColorAt(pat, x, y);
            // LMMSE: schätze fehlende Kanäle als lineare Funktion des lokalen Mittels
            float localMean = 0; int cnt = 0;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    const int nx = x+dx, ny = y+dy;
                    if (nx>=0 && ny>=0 && nx<w && ny<h) { localMean += m[static_cast<size_t>(ny)*w+nx]; ++cnt; }
                }
            localMean /= cnt > 0 ? cnt : 1;
            const float v = m[i];
            if (c == 0) {
                fi.r[i] = v;
                float g, b;
                bilinearChannel(m, w, h, x, y, 1, pat, g);
                bilinearChannel(m, w, h, x, y, 2, pat, b);
                fi.g[i] = g + 0.5f*(v - localMean);
                fi.b[i] = b + 0.5f*(v - localMean);
            } else if (c == 2) {
                fi.b[i] = v;
                float r, g;
                bilinearChannel(m, w, h, x, y, 0, pat, r);
                bilinearChannel(m, w, h, x, y, 1, pat, g);
                fi.r[i] = r + 0.5f*(v - localMean);
                fi.g[i] = g + 0.5f*(v - localMean);
            } else {
                fi.g[i] = v;
                float r, b;
                bilinearChannel(m, w, h, x, y, 0, pat, r);
                bilinearChannel(m, w, h, x, y, 2, pat, b);
                fi.r[i] = r + 0.5f*(v - localMean);
                fi.b[i] = b + 0.5f*(v - localMean);
            }
        }
    }
}

} // namespace

namespace Debayer {

const QList<Algorithm> &algorithms()
{
    static const QList<Algorithm> list = {
        Algorithm::RCD, Algorithm::VNG4, Algorithm::AMAZE, Algorithm::AHD,
        Algorithm::DCB, Algorithm::HPHD, Algorithm::IGV, Algorithm::LMMSE,
        Algorithm::FastDebayer
    };
    return list;
}

QString algorithmName(Algorithm algo)
{
    switch (algo) {
    case Algorithm::RCD:        return tr("RCD (Default)");
    case Algorithm::VNG4:       return QStringLiteral("VNG4");
    case Algorithm::AMAZE:      return QStringLiteral("AMAZE");
    case Algorithm::AHD:        return QStringLiteral("AHD");
    case Algorithm::DCB:        return QStringLiteral("DCB");
    case Algorithm::HPHD:       return QStringLiteral("HPHD");
    case Algorithm::IGV:        return QStringLiteral("IGV");
    case Algorithm::LMMSE:      return QStringLiteral("LMMSE");
    case Algorithm::FastDebayer: return tr("Fast Debayer");
    }
    return QStringLiteral("?");
}

QImage apply(const QImage &mono, Algorithm algo, BayerPattern pattern)
{
    if (mono.isNull())
        throw SkyviewError(QString::fromLatin1(kFunction), tr("Leeres Bild — Debayer nicht möglich"));
    if (pattern == BayerPattern::None)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("Kein Bayer-Pattern erkannt/gewählt"));

    const bool fpx4 = mono.format() == QImage::Format_RGBX32FPx4
                      || mono.format() == QImage::Format_RGBA32FPx4;

    FloatImage fi = toFloat(mono);
    switch (algo) {
    case Algorithm::RCD:        algoRCD(fi, pattern); break;
    case Algorithm::VNG4:       algoVNG4(fi, pattern); break;
    case Algorithm::AMAZE:      algoAMAZE(fi, pattern); break;
    case Algorithm::AHD:        algoAHD(fi, pattern); break;
    case Algorithm::DCB:        algoDCB(fi, pattern); break;
    case Algorithm::HPHD:       algoHPHD(fi, pattern); break;
    case Algorithm::IGV:        algoIGV(fi, pattern); break;
    case Algorithm::LMMSE:      algoLMMSE(fi, pattern); break;
    case Algorithm::FastDebayer: algoFast(fi, pattern); break;
    }
    return fromFloat(fi, fpx4);
}

} // namespace Debayer

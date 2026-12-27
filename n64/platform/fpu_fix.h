/* Risultato "da PC" per le istruzioni FPU che il VR4300 rifiuta (NOTIMPL):
 * conversioni a intero di NaN/inf/fuori scala e operazioni su NaN o denormali.
 * Logica pura (lavora sui bit), verificabile fuori dalla console. */
#include <stdint.h>
#include <string.h>

static inline double fx_get(const uint64_t *fpr, int r, int dbl){
    if(dbl){
        uint64_t u = fpr[r];
        if(!(u & 0x7FF0000000000000ull)) u &= 0x8000000000000000ull;   /* denormale -> 0 */
        double d; memcpy(&d, &u, 8); return d;
    }
    uint32_t u = (uint32_t)fpr[r];
    if(!(u & 0x7F800000u)) u &= 0x80000000u;
    float f; memcpy(&f, &u, 4); return f;
}
static inline int fx_isnan(const uint64_t *fpr, int r, int dbl){
    if(dbl) return (fpr[r] & 0x7FFFFFFFFFFFFFFFull) > 0x7FF0000000000000ull;
    return ((uint32_t)fpr[r] & 0x7FFFFFFFu) > 0x7F800000u;
}
static inline uint64_t fx_put(double v, int nan, int dbl){
    if(dbl){ uint64_t u; memcpy(&u, &v, 8); return nan ? 0x7FF7FFFFFFFFFFFFull : u; }
    float f = (float)v; uint32_t u; memcpy(&u, &f, 4); return nan ? 0x7FBFFFFFu : u;
}
/* Ritorna il registro di destinazione, o -1 se l'istruzione non e' gestita. */
static inline int fx_emulate(uint32_t insn, const uint64_t *fpr, uint64_t *out){
    int op = insn >> 26, fmt = (insn >> 21) & 31, ft = (insn >> 16) & 31;
    int fs = (insn >> 11) & 31, fd = (insn >> 6) & 31, fn = insn & 63;
    if(op != 0x11 || (fmt != 16 && fmt != 17)) return -1;
    int dbl = fmt == 17;
    if((fn >= 8 && fn <= 15) || fn == 36 || fn == 37){          /* verso intero */
        int wide = (fn >= 8 && fn <= 11) || fn == 37;
        double a = fx_get(fpr, fs, dbl);
        /* solo i casi impossibili: il PC restituisce il minimo intero */
        if(!fx_isnan(fpr, fs, dbl) && a > -1.0 && a < 1.0) *out = 0;
        else *out = wide ? 0x8000000000000000ull : 0x80000000ull;
        return fd;
    }
    if(fn <= 7){                                                /* aritmetica */
        int two = fn <= 3;
        int nan = fx_isnan(fpr, fs, dbl) || (two && fx_isnan(fpr, ft, dbl));
        double a = nan ? 0 : fx_get(fpr, fs, dbl), b = (nan || !two) ? 0 : fx_get(fpr, ft, dbl), r;
        switch(fn){
        case 0: r = a + b; break;
        case 1: r = a - b; break;
        case 2: r = a * b; break;
        case 3: r = a / b; break;
        case 4: r = __builtin_sqrt(a); break;
        case 5: r = __builtin_fabs(a); break;
        case 7: r = -a; break;
        default: r = a; break;
        }
        *out = fx_put(r, nan, dbl);
        return fd;
    }
    if(fn == 32 || fn == 33){                                   /* cvt.s / cvt.d */
        int nan = fx_isnan(fpr, fs, dbl);
        *out = fx_put(nan ? 0 : fx_get(fpr, fs, dbl), nan, fn == 33);
        return fd;
    }
    return -1;
}

/* Accesso little-endian, anche non allineato, ai dati di Death Rally.
 * Sui target big-endian richiede GCC (non clang, non C++).
 * Sono lvalue: D(p) = x, D(p) += x, D(p)++ funzionano; &D(p) non e' ammesso. */
#ifndef ENDIAN_LE_H
#define ENDIAN_LE_H
#include <stdint.h>
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
/* PC e Mac (anche con clang, che non ha scalar_storage_order). */
#define DR_LE __attribute__((packed, may_alias))
#else
#define DR_LE __attribute__((packed, may_alias, scalar_storage_order("little-endian")))
#endif
typedef struct DR_LE { uint16_t v; } dr_le16;
typedef struct DR_LE { uint32_t v; } dr_le32;
typedef struct DR_LE { uint64_t v; } dr_le64;
typedef struct DR_LE { float v; } dr_lef32;
typedef struct DR_LE { double v; } dr_lef64;
#define W(p) (((dr_le16 *)(p))->v)
#define D(p) (((dr_le32 *)(p))->v)
#define Q(p) (((dr_le64 *)(p))->v)
#endif

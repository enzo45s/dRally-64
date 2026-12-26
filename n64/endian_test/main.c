/* Verifica su hardware le macro di endian_le.h contro letture byte per byte. */
#include <libdragon.h>
#include <string.h>
#include "../../endian_le.h"

static uint64_t ref(const uint8_t *p, int n){ uint64_t r=0; while(n--) r=r<<8|p[n]; return r; }

int main(void){
    static uint8_t b[64] __attribute__((aligned(16))), e[64];
    unsigned checks=0, fails=0; uint32_t s=1;
    console_init(); console_set_render_mode(RENDER_MANUAL);
#define CHK(c) do{ checks++; if(!(c)) fails++; }while(0)
#define EXPECT(n,val) do{ uint64_t x=(val); memcpy(e,b,64); for(int i=0;i<n;i++) e[o+i]=x>>(8*i); }while(0)
    for(int it=0; it<20000; it++){
        for(int i=0;i<64;i++){ s=s*1103515245+12345; b[i]=s>>16; }
        int o=8+it%8; uint32_t k=s;
        CHK(W(b+o)==ref(b+o,2)); CHK(D(b+o)==ref(b+o,4)); CHK(Q(b+o)==ref(b+o,8));
        CHK((int16_t)W(b+o)==(int16_t)ref(b+o,2));
        EXPECT(2,(uint16_t)(ref(b+o,2)+k)); W(b+o)+=k; CHK(!memcmp(b,e,64));
        EXPECT(4,(uint32_t)(ref(b+o,4)-k)); D(b+o)-=k; CHK(!memcmp(b,e,64));
        EXPECT(4,(uint32_t)(ref(b+o,4)+1)); D(b+o)++;  CHK(!memcmp(b,e,64));
        EXPECT(8,k); Q(b+o)=k; CHK(!memcmp(b,e,64));
    }
    console_clear();
    printf("TEST ENDIAN dRally\n\ncontrolli: %u\nerrori:    %u\n\n%s\n",
           checks, fails, fails ? "FALLITO" : "OK");
    console_render();
    while(1){}
}

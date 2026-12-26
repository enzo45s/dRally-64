#!/bin/sh
# Compila per N64 (senza linkare) gli oggetti del gioco elencati nel Makefile.
# Uso, dalla radice: N64_INST=... sh n64/check.sh
: "${N64_INST:?impostare N64_INST}"
: "${N64_GCCPREFIX:=$N64_INST}"
out=$(mktemp -d); ok=0; ko=0
for o in $(grep -E '^([A-Z_]*OBJS) :=' Makefile | cut -d= -f2); do
  c=${o%.o}.c
  case $c in drally_linux_c.c|system_linux_c.c|events.c|draudio.c|sound_thread.c|db_ipx.c|network.c|keyboard.c|sound.c|sound_api.c|__mp_*) continue;; esac
  if "$N64_GCCPREFIX/bin/mips64-elf-gcc" -march=vr4300 -mtune=vr4300 -mabi=o64 -O2 -std=gnu11 -Wno-error=incompatible-pointer-types \
       -DDR_LETTERBOX -In64/compat -I"$N64_INST/mips64-elf/include" -c "$c" -o "$out/$o" 2>"$out/$o.log"
  then ok=$((ok+1)); else ko=$((ko+1)); echo "== $c"; grep -m3 'error' "$out/$o.log"; fi
done
echo "compilati: $ok  falliti: $ko"
cat "$out"/*.log | grep -oE '\[-W[a-z0-9-]+\]' | sort | uniq -c | sort -rn
echo "log: $out"

#!/bin/sh
# Pacote: escolhe a versão certa para a área de trabalho em uso
if [ -n "$MANGO_INSTANCE_SIGNATURE" ]; then exec @LIB@/mango "$@"; fi
exec @LIB@/desktop "$@"

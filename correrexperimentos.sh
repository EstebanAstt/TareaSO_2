#!/bin/bash

#ruta al ejecutable compilado sin tsan
EXEC="./build/TareaSO_2"

if [ ! -x "$EXEC" ]; then
    echo "Error: no se encontro el ejecutable en $EXEC. Compila primero en build/."
    exit 1
fi

echo "======================================================"
echo " EXPERIMENTOS E1: Correccion y prioridades"
echo "======================================================"
#configuraciones: L E K dur_lec dur_esc
configs=(
    "1 1 20 500 500"
    "2 6 100 200 500"
    "6 2 100 500 200"
    "8 8 100 0 0"
    "1 8 200 1000 100"
)

for config in "${configs[@]}"; do
    echo "------------------------------------------------------"
    echo ">>> Probando configuracion: $config"

    echo "[Monitor - Politica Lectores]"
    $EXEC cond lectores $config

    echo "[Monitor - Politica Escritores]"
    $EXEC cond escritores $config

    echo "[Monitor - Politica FIFO]"
    $EXEC cond fifo $config
done

echo ""
echo "======================================================"
echo " EXPERIMENTOS E2: Costo de sincronizacion (cond vs atomic)"
echo "======================================================"
#cargas sin traza: corta (estres), media y larga para comparar cpu y fallos
configs_e2=(
    "8 8 10000 0 0 notraza"
    "4 4 100 50 50 notraza"
    "4 4 50 200 200 notraza"
)

for config in "${configs_e2[@]}"; do
    echo "------------------------------------------------------"
    echo ">>> Probando carga E2: $config"

    echo "[Monitor (cond) - Politica Escritores]"
    $EXEC cond escritores $config

    echo "[Atomico (atomic) - Politica Escritores]"
    $EXEC atomic escritores $config
done
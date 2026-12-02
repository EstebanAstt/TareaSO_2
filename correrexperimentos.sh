#!/bin/bash

# busca ./rw (generado por make) o ./build/TareaSO_2 como respaldo
if [ -x "./rw" ]; then
    EXEC="./rw"
elif [ -x "./build/TareaSO_2" ]; then
    EXEC="./build/TareaSO_2"
else
    echo "Error: no se encontro ./rw ni ./build/TareaSO_2. Compila primero con make."
    exit 1
fi

REPS=5

echo "Usando ejecutable: $EXEC (repeticiones por caso: $REPS)"
echo ""
echo "======================================================"
echo " EXPERIMENTOS E1: Correccion y prioridades"
echo "======================================================"
# configuraciones exactas de la pauta: L E K dur_lec_us dur_esc_us
configs_e1=(
    "1 1 20 500 500"
    "6 2 100 200 500"
    "2 6 100 500 200"
    "8 8 100 0 0"
    "8 1 200 1000 100"
)

for config in "${configs_e1[@]}"; do
    echo "------------------------------------------------------"
    echo ">>> E1 Configuracion: $config"

    for modo_pol in "cond lectores" "cond escritores" "cond fifo" "atomic escritores"; do
        echo ""
        echo "[$modo_pol]"
        for ((r=1; r<=REPS; r++)); do
            echo "--- Ejecucion $r/$REPS ---"
            $EXEC $modo_pol $config
        done
    done
done

echo ""
echo "======================================================"
echo " EXPERIMENTOS E2: Costo de sincronizacion (cond vs atomic)"
echo "======================================================"
# mismas configuraciones de E1 con notraza y K=10000 en (8, 8, 0, 0)
configs_e2=(
    "1 1 20 500 500 notraza"
    "6 2 100 200 500 notraza"
    "2 6 100 500 200 notraza"
    "8 8 10000 0 0 notraza"
    "8 1 200 1000 100 notraza"
)

for config in "${configs_e2[@]}"; do
    echo "------------------------------------------------------"
    echo ">>> E2 Carga: $config"

    for modo in cond atomic; do
        echo ""
        echo "[$modo escritores]"
        for ((r=1; r<=REPS; r++)); do
            echo "--- Ejecucion $r/$REPS ---"
            $EXEC $modo escritores $config
        done
    done
done
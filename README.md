# Tarea 2 Sistemas Operativos:
# Problema de Lectores y Escritores (C++17)

Implementación concurrente del problema clásico de **Lectores y Escritores** en C++17 sobre Linux, comparando dos mecanismos de sincronización sobre un registro compartido: un monitor basado en bloqueo (`MonitorRW` con `std::mutex` y `std::condition_variable`, soportando políticas de prioridad de lectores, prioridad de escritores y FIFO con turnos) frente a una solución sin candados de exclusión mutua (`ControlAtomicoRW` mediante una palabra atómica de 64 bits y operaciones CAS).

---
## Autores

- ### Josefa Arriagada (N° 2025423812)
- ### Esteban Astete (N° 2025446162)
- ### Vicente Carrasco (N° 2025451514)
- ### Tomás Pizarro (N° 2025435799)

---

## Requisitos del Sistema

- **Sistema Operativo:** Linux (Ubuntu / Linux Mint / Debian recomendado)
- **Compilador:** GCC (`g++` con soporte para el estándar C++17)
- **Herramientas de Construcción:** Make y soporte POSIX Threads (`-pthread`)

Para instalar las dependencias básicas en Debian/Ubuntu/Linux Mint:
```bash
sudo apt update && sudo apt install build-essential
```

---
## Link del repositorio en GitHub
https://github.com/EstebanAstt/TareaSO_2

---

## Compilación y Ejecución

El proyecto incluye un `Makefile` que compila todos los módulos en `src/` enlazando las cabeceras de `include/` y genera el ejecutable `./rw` en la raíz:

- **Compilar el programa**
```bash
make
```

- **Recompilar desde cero**
```bash
make clean && make
```

- **Ejecutar el programa (sintaxis general)**
```bash
./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
```

- **Limpiar archivos objeto y ejecutables**
```bash
make clean
```

- **Compilar binario instrumentado con ThreadSanitizer (opcional)**
```bash
g++ -std=c++17 -O1 -g -fsanitize=thread -pthread -Iinclude \
    src/rw.cpp src/monitor_rw.cpp src/control_atomico_rw.cpp src/verificador.cpp \
    -o rw_tsan
```

---

## Estructura del proyecto

```text
TareaSO_2/
├── include/                    # Archivos de cabecera (.hpp)
│   ├── control_rw.hpp          # Interfaz abstracta ControlRW, Registro y estructuras de traza
│   ├── monitor_rw.hpp          # Declaración de MonitorRW (Parte I)
│   ├── control_atomico_rw.hpp  # Declaración de ControlAtomicoRW (Parte II)
│   └── verificador.hpp         # Declaración del verificador automático de trazas (R6)
├── src/                        # Archivos de código fuente (.cpp)
│   ├── rw.cpp                  # Programa principal, validación, hebras, invariantes y métricas
│   ├── monitor_rw.cpp          # Implementación de políticas lectores, escritores y fifo
│   ├── control_atomico_rw.cpp  # Implementación atómica con palabra de 64 bits y CAS
│   └── verificador.cpp         # Auditoría lineal de la traza e indicadores de evidencia
├── Makefile                    # Script de compilación del ejecutable ./rw
├── CMakeLists.txt              # Configuración del proyecto para CLion
├── correrexperimentos.sh       # Script de automatización de baterías experimentales
├── .gitignore                  # Exclusión de binarios y archivos temporales de IDE
├── Informe_TareaSO_2.pdf       # Informe técnico y análisis experimental
└── README.md                   # Documentación y guía de reproducción
```

---
## Funcionalidades Implementadas

| Componente | Requerimiento | Descripción | Encargado |
| :--- | :--- | :--- | :--- |
| **Interfaz y Hebras** | R1 | Interfaz polimórfica `ControlRW`, validación de argumentos, prevención de *overflow* en `long` para `2*E*K` y `(L+E)*K`, y creación segura de `L+E` hebras `std::thread`. | Esteban Astete |
| **Registro e Invariantes** | R2 | Acceso al `Registro` (`version` y `doble_version`) y pausas `sleep_for` fuera del control; auditoría con contadores `std::atomic` independientes (`diag_*`). | Esteban Astete |
| **Prioridad de Lectores** | R3 | Admisión inmediata de lectoras si `!escritora_activa` y despertar grupal mediante `cv_lectoras.notify_all()` en `MonitorRW`. | Esteban Astete |
| **Prioridad de Escritores** | R4 | Bloqueo preventivo a nuevas lectoras si `escritoras_esperando > 0` y prioridad de despertar escritoras con `cv_escritoras.notify_one()`. | Esteban Astete |
| **Política FIFO con Turnos** | R5 | Asignación correlativa de turnos (`siguiente_turno` / `turno_actual`), admisión en lote de lectoras contiguas y prevención de inanición. | Vicente Carrasco |
| **Traza y Verificador** | R6 | Registro de eventos (`Pide`, `Entra`, `Sale`) en `MonitorRW` y validación lineal en `verificar_traza()` con cálculo de `indicador_evidencia`. | Tomás Pizarro |
| **Reglas del Monitor** | R7 | Exclusión mutua con `std::unique_lock<std::mutex>`, dos `std::condition_variable` separadas y ciclos `while` contra despertares espurios. | Esteban Astete / Vicente Carrasco |
| **Palabra Atómica 64 bits** | R8 | Empaquetamiento de lectoras activas (bits 0–15), escritora activa (bit 16) y escritoras esperando (bits 32–47) en `std::atomic<std::uint64_t>`. | Josefa Arriagada |
| **Admisión CAS** | R9 | Sincronización sin `mutex` mediante `compare_exchange_weak()` y `fetch_add`/`fetch_sub` respetando prioridad de escritores. | Josefa Arriagada |
| **Contadores de Contención** | R10 | Contadores `thread_local` por hebra de intentos fallidos clasificados por causa (`ocupado`, `escritores_esperando`, `cas`). | Josefa Arriagada |
| **Evaluación y TSan** | E1, E2 | Ejecución de cargas de corrección, contraste de costo `cond` vs `atomic` (`notraza`) y verificación dinámica con ThreadSanitizer. | Tomás Pizarro |

---

## Parámetros y Restricciones

| Parámetro | Valores válidos | Descripción |
| :--- | :--- | :--- |
| `<modo>` | `cond` \| `atomic` | `cond` usa `MonitorRW`; `atomic` usa `ControlAtomicoRW`. |
| `<politica>` | `lectores` \| `escritores` \| `fifo` | Política de planificación (`atomic` solo admite `escritores`). |
| `<L>` | Entero ≥ 1 | Cantidad de hebras lectoras. |
| `<E>` | Entero ≥ 1 | Cantidad de hebras escritoras (debe cumplir `L + E ≤ 1000`). |
| `<K>` | Entero ≥ 1 | Cantidad de operaciones por cada hebra. |
| `<dur_lec_us>` | Entero ≥ 0 | Duración simulada de lectura en microsegundos. |
| `<dur_esc_us>` | Entero ≥ 0 | Duración simulada de escritura en microsegundos. |
| `[notraza]` | Opcional (`notraza`) | Desactiva el registro de traza R6 para medir rendimiento puro en E2. |

---

## Ejemplos de uso y Reproducción de Experimentos

### Ejecución básica y validación de errores (R1)
```bash
# Ejecución estándar con verificación de invariantes (R2) y política (R6)
./rw cond escritores 6 2 100 200 500

# Casos inválidos (el programa los rechaza con mensaje de error y código de salida 1)
./rw atomic lectores 4 2 100 10 10
./rw cond escritores 0 2 100 10 10
./rw cond escritores 4 2 3000000000000000000 10 10
```

### Experimento E1: Corrección, verificador de políticas y prioridades
```bash
# Caso 1: (L=1, E=1, K=20, lec=500, esc=500)
./rw cond lectores 1 1 20 500 500
./rw cond escritores 1 1 20 500 500
./rw cond fifo 1 1 20 500 500
./rw atomic escritores 1 1 20 500 500

# Caso 2: (L=6, E=2, K=100, lec=200, esc=500)
./rw cond lectores 6 2 100 200 500
./rw cond escritores 6 2 100 200 500
./rw cond fifo 6 2 100 200 500
./rw atomic escritores 6 2 100 200 500

# Caso 3: (L=2, E=6, K=100, lec=500, esc=200)
./rw cond lectores 2 6 100 500 200
./rw cond escritores 2 6 100 500 200
./rw cond fifo 2 6 100 500 200
./rw atomic escritores 2 6 100 500 200

# Caso 4: (L=8, E=8, K=100, lec=0, esc=0)
./rw cond lectores 8 8 100 0 0
./rw cond escritores 8 8 100 0 0
./rw cond fifo 8 8 100 0 0
./rw atomic escritores 8 8 100 0 0

# Caso 5: (L=8, E=1, K=200, lec=1000, esc=100)
./rw cond lectores 8 1 200 1000 100
./rw cond escritores 8 1 200 1000 100
./rw cond fifo 8 1 200 1000 100
./rw atomic escritores 8 1 200 1000 100
```

### Experimento E2: Costo de sincronización `cond` vs `atomic` (`notraza`)
```bash
# Caso 1
./rw cond escritores 1 1 20 500 500 notraza
./rw atomic escritores 1 1 20 500 500 notraza

# Caso 2
./rw cond escritores 6 2 100 200 500 notraza
./rw atomic escritores 6 2 100 200 500 notraza

# Caso 3
./rw cond escritores 2 6 100 500 200 notraza
./rw atomic escritores 2 6 100 500 200 notraza

# Caso 4 (K=10.000 para evitar dominio por creación de hebras)
./rw cond escritores 8 8 10000 0 0 notraza
./rw atomic escritores 8 8 10000 0 0 notraza

# Caso 5
./rw cond escritores 8 1 200 1000 100 notraza
./rw atomic escritores 8 1 200 1000 100 notraza
```

### Verificación de carreras de datos con ThreadSanitizer
```bash
# Se desactiva ASLR mediante setarch por compatibilidad de TSan en kernels recientes
setarch $(uname -m) -R ./rw_tsan cond lectores 6 3 100 50 50
setarch $(uname -m) -R ./rw_tsan cond escritores 6 3 100 50 50
setarch $(uname -m) -R ./rw_tsan cond fifo 6 3 100 50 50
setarch $(uname -m) -R ./rw_tsan cond fifo 6 3 100 50 50 notraza
setarch $(uname -m) -R ./rw_tsan atomic escritores 4 2 50 10 10 notraza
```

### Fragmentos de traza del Anexo
```bash
./rw cond lectores 6 2 5 200 500
./rw cond escritores 2 6 5 500 200
./rw cond fifo 6 2 100 200 500
```

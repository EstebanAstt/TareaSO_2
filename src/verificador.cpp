#include "../include/verificador.hpp"

#include <cstddef>
#include <iostream>

//verifica que la traza cumpla exclusion mutua y la politica elegida
ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza, Politica politica) {
    ResultadoVerificacion res;
    res.politica_ok = true;
    res.indicador_evidencia = 0;

    auto reportar_violacion = [&](std::size_t idx, const char* regla) {
        res.politica_ok = false;
        std::cerr << "[Verificador] Violacion en anotacion " << idx
                  << ": " << regla << "\n";
    };

    //contadores de estado simulado a partir de la traza
    int lectoras_activas = 0;
    int lectoras_esperando = 0;
    bool escritora_activa = false;
    int escritoras_esperando = 0;

    // ontadores de turno para validar orden estricto en fifo
    long turno_esperado_pide = 0;
    long turno_esperado_entra = 0;

    // recorre cada evento registrado en la traza
    for (std::size_t i = 0; i < traza.size(); ++i) {
        const auto& ev = traza[i];

        if (ev.tipo == Tipo::Lectora) {
            if (ev.accion == Accion::Pide) {
                // valida orden de llegada en fifo
                if (politica == Politica::Fifo) {
                    if (ev.turno != turno_esperado_pide) {
                        reportar_violacion(i, "FIFO: turno de Pide fuera de orden");
                    }
                    turno_esperado_pide++;
                }

                //R6 lectores: si una lectora pide sin escritora activa, la anotacion siguiente debe ser su Entra
                if (politica == Politica::Lectores && !escritora_activa) {
                    if (i + 1 >= traza.size() ||
                        traza[i + 1].tipo != Tipo::Lectora ||
                        traza[i + 1].accion != Accion::Entra ||
                        traza[i + 1].hebra != ev.hebra) {
                        reportar_violacion(i, "Lectores: lectora pidio sin escritora activa pero la siguiente anotacion no fue su Entra");
                    }
                }

                // R6 escritores (evidencia): lectoras que pidieron mientras habia escritoras pendientes
                if (politica == Politica::Escritores && escritoras_esperando > 0) {
                    res.indicador_evidencia++;
                }

                lectoras_esperando++;
            } else if (ev.accion == Accion::Entra) {
                lectoras_esperando--;
                if (lectoras_esperando < 0) {
                    reportar_violacion(i, "Lectora entro sin un Pide previo");
                }

                //verifica exclusion mutua para lectora
                if (escritora_activa) {
                    reportar_violacion(i, "Exclusion mutua: lectora entro con escritora activa");
                }

                //verifica reglas y evidencia segun la politica
                if (politica == Politica::Lectores) {
                    // R6 lectores (evidencia): lectoras que entraron mientras habia escritoras pendientes
                    if (escritoras_esperando > 0) {
                        res.indicador_evidencia++;
                    }
                } else if (politica == Politica::Escritores) {
                    // R6 escritores: una lectora entra sin escritoras pendientes
                    if (escritoras_esperando > 0) {
                        reportar_violacion(i, "Escritores: lectora entro con escritoras pendientes");
                    }
                } else if (politica == Politica::Fifo) {
                    // R6 fifo: el k-esimo Entra corresponde al turno k
                    if (ev.turno != turno_esperado_entra) {
                        reportar_violacion(i, "FIFO: lectora entro con turno distinto al esperado");
                    }
                    turno_esperado_entra++;

                    //R6 fifo (evidencia): lectoras que entraron mientras otra lectora estaba activa
                    if (lectoras_activas > 0) {
                        res.indicador_evidencia++;
                    }
                }

                lectoras_activas++;
            } else if (ev.accion == Accion::Sale) {
                //verifica que no queden lectoras negativas
                lectoras_activas--;
                if (lectoras_activas < 0) {
                    reportar_violacion(i, "Lectora salio sin estar activa");
                }
            }
        } else if (ev.tipo == Tipo::Escritora) {
            if (ev.accion == Accion::Pide) {
                // valida orden de llegada en fifo
                if (politica == Politica::Fifo) {
                    if (ev.turno != turno_esperado_pide) {
                        reportar_violacion(i, "FIFO: turno de Pide fuera de orden");
                    }
                    turno_esperado_pide++;
                }
                escritoras_esperando++;
            } else if (ev.accion == Accion::Entra) {
                escritoras_esperando--;
                if (escritoras_esperando < 0) {
                    reportar_violacion(i, "Escritora entro sin un Pide previo");
                }

                //verifica exclusion mutua para escritora
                if (escritora_activa || lectoras_activas > 0) {
                    reportar_violacion(i, "Exclusion mutua: escritora entro con hebras activas");
                }

                //verifica reglas segun la politica
                if (politica == Politica::Lectores) {
                    // R6 lectores: una escritora entra sin lectoras pendientes
                    if (lectoras_esperando > 0) {
                        reportar_violacion(i, "Lectores: escritora entro con lectoras pendientes");
                    }
                } else if (politica == Politica::Fifo) {
                    //R6 fifo: el k-esimo Entra corresponde al turno k
                    if (ev.turno != turno_esperado_entra) {
                        reportar_violacion(i, "FIFO: escritora entro con turno distinto al esperado");
                    }
                    turno_esperado_entra++;
                }

                escritora_activa = true;
            } else if (ev.accion == Accion::Sale) {
                //verifica que la escritora estuviera activa al salir
                if (!escritora_activa) {
                    reportar_violacion(i, "Escritora salio sin estar activa");
                }
                escritora_activa = false;
            }
        }
    }

    //chequeo final: no deben quedar hebras activas ni esperando al terminar
    if (lectoras_activas != 0 || escritora_activa ||
        lectoras_esperando != 0 || escritoras_esperando != 0) {
        reportar_violacion(traza.size(), "Estado final invalido: quedaron hebras activas o pendientes");
    }

    //chequeo final en fifo: todos los turnos pedidos deben haber entrado
    if (politica == Politica::Fifo && turno_esperado_pide != turno_esperado_entra) {
        reportar_violacion(traza.size(), "FIFO: cantidad de Pide distinta a cantidad de Entra");
    }

    return res;
}
#include "../include/verificador.hpp"

//verifica que la traza cumpla exclusion mutua y la politica elegida
ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza, Politica politica) {
    ResultadoVerificacion res;
    res.politica_ok = true;
    res.indicador_evidencia = 0;

    //contadores de estado simulado a partir de la traza
    int lectoras_activas = 0;
    int lectoras_esperando = 0;
    bool escritora_activa = false;
    int escritoras_esperando = 0;

    //contadores de turno para validar orden estricto en fifo
    long turno_esperado_pide = 0;
    long turno_esperado_entra = 0;

    //recorre cada evento registrado en la traza
    for (const auto& ev : traza) {
        if (ev.tipo == Tipo::Lectora) {
            if (ev.accion == Accion::Pide) {
                //valida orden de llegada en fifo
                if (politica == Politica::Fifo) {
                    if (ev.turno != turno_esperado_pide) {
                        res.politica_ok = false;
                    }
                    turno_esperado_pide++;
                }
                lectoras_esperando++;
            } else if (ev.accion == Accion::Entra) {
                lectoras_esperando--;
                if (lectoras_esperando < 0) {
                    res.politica_ok = false;
                }

                //verifica exclusion mutua para lectora
                if (escritora_activa) {
                    res.politica_ok = false;
                }

                //verifica reglas y evidencia segun la politica
                if (politica == Politica::Lectores) {
                    //evidencia: lectora entro habiendo escritoras esperando
                    if (escritoras_esperando > 0) {
                        res.indicador_evidencia++;
                    }
                } else if (politica == Politica::Escritores) {
                    //fallo: lectora entro con escritoras esperando
                    if (escritoras_esperando > 0) {
                        res.politica_ok = false;
                    }
                } else if (politica == Politica::Fifo) {
                    //valida orden de entrada estricto en fifo
                    if (ev.turno != turno_esperado_entra) {
                        res.politica_ok = false;
                    }
                    turno_esperado_entra++;
                    res.indicador_evidencia++;
                }

                lectoras_activas++;
            } else if (ev.accion == Accion::Sale) {
                //verifica que no queden lectoras negativas
                lectoras_activas--;
                if (lectoras_activas < 0) {
                    res.politica_ok = false;
                }
            }
        } else if (ev.tipo == Tipo::Escritora) {
            if (ev.accion == Accion::Pide) {
                //valida orden de llegada en fifo
                if (politica == Politica::Fifo) {
                    if (ev.turno != turno_esperado_pide) {
                        res.politica_ok = false;
                    }
                    turno_esperado_pide++;
                }
                escritoras_esperando++;
            } else if (ev.accion == Accion::Entra) {
                escritoras_esperando--;
                if (escritoras_esperando < 0) {
                    res.politica_ok = false;
                }

                //verifica exclusion mutua para escritora
                if (escritora_activa || lectoras_activas > 0) {
                    res.politica_ok = false;
                }

                //verifica reglas y evidencia segun la politica
                if (politica == Politica::Lectores) {
                    //fallo: escritora entro con lectoras esperando
                    if (lectoras_esperando > 0) {
                        res.politica_ok = false;
                    }
                } else if (politica == Politica::Escritores) {
                    //evidencia: escritora entro habiendo lectoras esperando
                    if (lectoras_esperando > 0) {
                        res.indicador_evidencia++;
                    }
                } else if (politica == Politica::Fifo) {
                    //valida orden de entrada estricto en fifo
                    if (ev.turno != turno_esperado_entra) {
                        res.politica_ok = false;
                    }
                    turno_esperado_entra++;
                    res.indicador_evidencia++;
                }

                escritora_activa = true;
            } else if (ev.accion == Accion::Sale) {
                //verifica que la escritora estuviera activa al salir
                if (!escritora_activa) {
                    res.politica_ok = false;
                }
                escritora_activa = false;
            }
        }
    }

    //chequeo final: no deben quedar hebras activas ni esperando al terminar
    if (lectoras_activas != 0 || escritora_activa ||
        lectoras_esperando != 0 || escritoras_esperando != 0) {
        res.politica_ok = false;
    }

    //chequeo final en fifo: todos los turnos pedidos deben haber entrado
    if (politica == Politica::Fifo && turno_esperado_pide != turno_esperado_entra) {
        res.politica_ok = false;
    }

    return res;
}
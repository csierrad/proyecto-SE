/**
 * @file srv_ruido.c
 * @brief Implementacion del servicio de muestreo y clasificacion de ruido ambiental (AN0).
 * @layer Servicios / Sensores (Capa 2)
 * @reqs MO-10, MO-20, PC-30
 */

#include <stdint.h>
#include "config/config_sistema.h"
#include "config/tipos_sistema.h"
#include "drivers/drv_adc.h"
#include "servicios/sensores/srv_ruido.h"

/** Umbrales de clasificacion sobre ADC de 10 bits (0..1023 cuentas) */
#define RUIDO_UMBRAL_BAJO       400U
#define RUIDO_UMBRAL_INTERMEDIO 900U

/** Nivel maximo de ruido acumulado durante la ventana actual de 1 segundo */
static NivelRuido_t ruido_maximo = RUIDO_BAJO;

void srv_ruido_inicializar(void)
{
    ruido_maximo = RUIDO_BAJO;
}

NivelRuido_t srv_ruido_clasificar(uint16_t adc)
{
    /* [0, 400] -> bajo; [401, 900] -> intermedio; > 900 -> alto */
    if (adc <= RUIDO_UMBRAL_BAJO)
    {
        return RUIDO_BAJO;
    }

    if (adc <= RUIDO_UMBRAL_INTERMEDIO)
    {
        return RUIDO_INTERMEDIO;
    }

    return RUIDO_ALTO;
}

void srv_ruido_muestrearRuido(void)
{
    uint16_t     adc   = drv_adc_leerCanal(ADC_CANAL_RUIDO);
    NivelRuido_t nivel = srv_ruido_clasificar(adc);

    /* Retencion de pico (peak-hold) aprovechando el orden RUIDO_BAJO < INTERMEDIO < ALTO */
    if (nivel > ruido_maximo)
    {
        ruido_maximo = nivel;
    }
}

NivelRuido_t srv_ruido_obtenerYResetearMaximo(void)
{
    NivelRuido_t pico = ruido_maximo;

    /* Reiniciar el acumulador para la siguiente ventana de 100 muestras (1 s) */
    ruido_maximo = RUIDO_BAJO;

    return pico;
}

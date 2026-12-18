#include "flight_sm.h"
#include "estimador.h"
#include <math.h>
#include "../Drivers_AD/drv_pyro.h"


#define DURACION_PULSO_PYRO_MS 1000U // Pulso de 1 segundo (1000 ms)
#define MUESTRAS_ANTIRREBOTE 3 // 3 muestras consecutivas para despegue / apogeo / main
#define ALTITUD_MINIMA_APOGEO 100.0f // Umbral de altitud minima para permitir disparo de apogeo

static EstadoVuelo_t s_estado_actual = ESTADO_RAMPA;
static uint16_t s_status_bits = 0;
static uint32_t s_tiempo_disparo_pyro1 = 0;
static uint32_t s_tiempo_disparo_pyro2 = 0;
static bool s_pyro1_activo = false;
static bool s_pyro2_activo = false;
static int s_contador_despegue = 0;
static int s_contador_apogeo = 0;
static int s_contador_main = 0;

void FlightSM_Init(void)
{
    s_estado_actual = ESTADO_RAMPA;
    s_status_bits = 0;
    s_tiempo_disparo_pyro1 = 0;
    s_tiempo_disparo_pyro2 = 0;
    s_pyro1_activo = false;
    s_pyro2_activo = false;
    s_contador_despegue = 0;
    s_contador_apogeo = 0;
    s_contador_main = 0;
}

void FlightSM_Update(uint32_t tiempo_ms, float dt)
{
    (void)dt;

    float altitud = Estimador_GetAltitude();
    float velocidad = Estimador_GetVerticalVelocity();
    float accel_z = Estimador_GetAccelZ();

    switch (s_estado_actual)
    {
        case ESTADO_RAMPA:
            // ANTIRREBOTE DESPEGUE: Exigir 3 muestras seguidas de aceleración alta para ignorar picos aislados
            if (accel_z >= LAUNCH_ACCEL_THRESHOLD || (velocidad > 5.0f && altitud > 10.0f))
            {
                s_contador_despegue++;
                if (s_contador_despegue >= MUESTRAS_ANTIRREBOTE)
                {
                    s_estado_actual = ESTADO_PROPULSADO;
                    s_status_bits |= BIT_LAUNCH_DETECTED;
                }
            }
            else
            {
                s_contador_despegue = 0; // Se reinicia si es solo un pico de ruido de 1 muestra
            }
            break;

        case ESTADO_PROPULSADO:
            if (altitud >= MIN_ALTITUDE_THRESHOLD)
            {
                s_status_bits |= BIT_MIN_ALT_EXCEEDED;
            }

            // Transición a Coasting cuando acaba el motor y se ha ganado suficiente altura (>30m)
            if ((velocidad <= 0.0f || accel_z < 0.0f) && altitud > 30.0f)
            {
                s_estado_actual = ESTADO_COASTING;
                s_status_bits |= BIT_BURNOUT_EXPIRED;
            }
            break;

        case ESTADO_COASTING:
            // FILTRO APOGEO: Exigir velocidad <= 0 Y altitud >= 100m para evitar el falso apogeo cerca del suelo
            if (velocidad <= 0.0f && altitud >= ALTITUD_MINIMA_APOGEO)
            {
                s_status_bits |= BIT_ALTITUDE_DECREASING;
                s_contador_apogeo++;
                if (s_contador_apogeo >= MUESTRAS_ANTIRREBOTE)
                {
                    s_estado_actual = ESTADO_APOGEO_DROGUE;
                    s_status_bits |= BIT_DROGUE_COMMANDED;
                    DRV_PYRO_TriggerDrogue(true);
                    s_tiempo_disparo_pyro1 = tiempo_ms;
                    s_pyro1_activo = true;
                }
            }
            else
            {
                s_contador_apogeo = 0;
            }
            break;

        case ESTADO_APOGEO_DROGUE:
            if (altitud <= MAIN_CHUTE_ALT_HIGH)
            {
                s_status_bits |= BIT_BELOW_MAIN_ALT;
                s_contador_main++;
                if (s_contador_main >= MUESTRAS_ANTIRREBOTE)
                {
                    s_estado_actual = ESTADO_DESCENSO_MAIN;
                    s_status_bits |= BIT_MAIN_COMMANDED;
                    DRV_PYRO_TriggerMain(true);
                    s_tiempo_disparo_pyro2 = tiempo_ms;
                    s_pyro2_activo = true;
                }
            }
            else
            {
                s_contador_main = 0;
            }
            break;

        case ESTADO_DESCENSO_MAIN:
            if (altitud < 5.0f && fabsf(velocidad) < 0.5f)
            {
                s_estado_actual = ESTADO_ATERRIZADO;
            }
            break;

        case ESTADO_ATERRIZADO:
            break;
    }

    // Temporizador para apagar el pulso pirotécnico tras 1 segundo
    if (s_pyro1_activo && (tiempo_ms - s_tiempo_disparo_pyro1 >= DURACION_PULSO_PYRO_MS))
    {
        DRV_PYRO_TriggerDrogue(false);
        s_pyro1_activo = false;
    }

    if (s_pyro2_activo && (tiempo_ms - s_tiempo_disparo_pyro2 >= DURACION_PULSO_PYRO_MS))
    {
        DRV_PYRO_TriggerMain(false);
        s_pyro2_activo = false;
    }
}

EstadoVuelo_t FlightSM_GetEstado(void)
{
    return s_estado_actual;
}

uint16_t FlightSM_GetStatusBits(void)
{
    return s_status_bits;
}

bool FlightSM_IsPyro1Active(void)
{
    return s_pyro1_activo;
}

bool FlightSM_IsPyro2Active(void)
{
    return s_pyro2_activo;
}
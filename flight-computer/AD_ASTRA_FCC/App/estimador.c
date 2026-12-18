#include "estimador.h"
#include <stdbool.h>
#include <math.h>

/* ------------------------------------------------------------------ */
/* NOTAS A REVISAR                                                     */
/*                                                                     */
/* 1. EST_SIGNO_ACCEL_Z: poner -1 si el eje Z de la IMU apunta hacia   */
/*    abajo en la rampa.                                               */
/*                                                                     */
/* 2. Ajuste de ruidos: EST_SIGMA_BARO (0,5 m) y EST_SIGMA_ACC         */
/*    (2 m/s²) son valores de partida. Calcular la desviación típica   */
/*    del baro con datos reales en rampa y ajustar.                    */
/*                                                                     */
/* 3. Inclinación: se asume el cohete vertical, así que accel_z se     */
/*    toma como aceleración vertical. Con inclinación, el error en la  */
/*    aceleración crece con el ángulo. Para el apogeo suele bastar,    */
/*    porque el baro corrige.                                          */
/*                                                                     */
/* 4. Salida de Get* durante la calibración: devuelven 0 hasta que     */
/*    Estimador_IsReady() sea true. flight_sm no debe actuar hasta     */
/*    entonces.                                                        */
/*                                                                     */
/* 5. Transónico: el baro se vuelve poco fiable cerca de Mach 1 y la   */
/*    compuerta solo ayuda con saltos grandes. Si hay sesgos, subir    */
/*    EST_SIGMA_BARO mientras la velocidad sea alta.                   */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* Parámetros de ajuste                                                */
/* ------------------------------------------------------------------ */
#define EST_SIGNO_ACCEL_Z   1.0f     // +1 si el eje Z de la IMU apunta hacia arriba en la rampa, -1 si apunta hacia abajo
#define EST_G               9.80665f // [m/s²] solo se usa si no hubo muestras de accel en la calibración
#define EST_N_CAL           50       // muestras de baro (ya filtradas) para fijar el cero en rampa
#define EST_ALPHA_ACC       0.3f     // paso bajo de accel_z (a 100 Hz: constante de tiempo ~25 ms)
#define EST_SIGMA_ACC       2.0f     // [m/s²] ruido de proceso (desconfianza en la IMU)
#define EST_SIGMA_BARO      0.5f     // [m] ruido de medida del baro (ajustar con datos reales en rampa)
#define EST_GATE_M          30.0f    // [m] innovación máxima aceptada del baro
#define EST_MAX_RECHAZOS    5        // rechazos seguidos tras los que se acepta la medida igualmente

/* ------------------------------------------------------------------ */
/* Estado                                                              */
/* ------------------------------------------------------------------ */
// Referencia de suelo y calibración en rampa
static float s_altitud_suelo = 0.0f;
static bool  s_listo = false;
static float s_suma_baro = 0.0f;
static int   s_n_baro = 0;
static float s_suma_acc = 0.0f;
static int   s_n_acc = 0;
static float s_accel_reposo = EST_G;

// Mediana de 3 del baro
static float s_med_buf[3] = {0.0f, 0.0f, 0.0f};
static int   s_med_idx = 0;
static bool  s_med_iniciado = false;

// Paso bajo de accel_z
static float s_accel_z = 0.0f;
static bool  s_acc_iniciado = false;

// Kalman de 2 estados: x = [altitud, velocidad]
static float s_h = 0.0f;
static float s_v = 0.0f;
static float s_P00, s_P01, s_P10, s_P11;
static int   s_rechazos = 0;

/* ------------------------------------------------------------------ */
/* Auxiliares                                                          */
/* ------------------------------------------------------------------ */
static float Mediana3(float a, float b, float c)
{
    if (a > b) { float t = a; a = b; b = t; }  // a <= b
    if (b > c) { b = c; }                      // b = min(b, c)
    return (a > b) ? a : b;                    // max(a, min(b, c))
}

static float FiltroMediana(float muestra)
{
    if (!s_med_iniciado) {
        s_med_buf[0] = s_med_buf[1] = s_med_buf[2] = muestra;
        s_med_iniciado = true;
    } else {
        s_med_buf[s_med_idx] = muestra;
        s_med_idx = (s_med_idx + 1) % 3;
    }
    return Mediana3(s_med_buf[0], s_med_buf[1], s_med_buf[2]);
}

static void Kalman_Reset(void)
{
    s_h = 0.0f;
    s_v = 0.0f;
    s_P00 = 1.0f;  s_P01 = 0.0f;
    s_P10 = 0.0f;  s_P11 = 1.0f;
    s_rechazos = 0;
}

/* ------------------------------------------------------------------ */
/* API                                                                 */
/* ------------------------------------------------------------------ */
void Estimador_Init(void)
{
    s_altitud_suelo = 0.0f;
    s_listo = false;
    s_suma_baro = 0.0f;
    s_n_baro = 0;
    s_suma_acc = 0.0f;
    s_n_acc = 0;
    s_accel_reposo = EST_G;

    s_med_idx = 0;
    s_med_iniciado = false;

    s_accel_z = 0.0f;
    s_acc_iniciado = false;

    Kalman_Reset();
}

// Fuerza la referencia de suelo y da por terminada la calibración
void Estimador_SetGroundReference(float altitud_suelo)
{
    s_altitud_suelo = altitud_suelo;
    s_accel_reposo = (s_n_acc > 0) ? (s_suma_acc / (float)s_n_acc) : EST_G;
    Kalman_Reset();
    s_listo = true;
}

bool Estimador_IsReady(void)
{
    return s_listo;
}

// IMU (p. ej. 100 Hz): filtra accel_z y propaga el Kalman
void Estimador_Predict(float accel_z, float dt)
{
    if (!s_acc_iniciado) {
        s_accel_z = accel_z;
        s_acc_iniciado = true;
    } else {
        s_accel_z += EST_ALPHA_ACC * (accel_z - s_accel_z);
    }

    // En rampa: promediar accel para quitar gravedad y bias de una vez
    if (!s_listo) {
        s_suma_acc += accel_z;
        s_n_acc++;
        return;
    }

    if (dt <= 0.0001f || dt > 0.5f) return;  // dt inválido: no tocar nada

    // Aceleración vertical sin gravedad (la IMU mide fuerza específica)
    float a = EST_SIGNO_ACCEL_Z * (s_accel_z - s_accel_reposo);

    // Predicción del estado
    float dt2 = dt * dt;
    s_h += s_v * dt + 0.5f * a * dt2;
    s_v += a * dt;

    // Predicción de la covarianza: P = F P F' + Q, con F = [[1, dt], [0, 1]]
    float p00 = s_P00 + dt * (s_P10 + s_P01) + dt2 * s_P11;
    float p01 = s_P01 + dt * s_P11;
    float p10 = s_P10 + dt * s_P11;
    float p11 = s_P11;

    float q = EST_SIGMA_ACC * EST_SIGMA_ACC;
    s_P00 = p00 + q * dt2 * dt2 * 0.25f;
    s_P01 = p01 + q * dt2 * dt * 0.5f;
    s_P10 = p10 + q * dt2 * dt * 0.5f;
    s_P11 = p11 + q * dt2;
}

// Baro (p. ej. 25 Hz): mediana de 3, calibración de suelo y corrección del Kalman
void Estimador_UpdateBaro(float altitud_raw)
{
    float med = FiltroMediana(altitud_raw);

    // Cero de referencia: media de N muestras en rampa
    if (!s_listo) {
        s_suma_baro += med;
        s_n_baro++;
        if (s_n_baro >= EST_N_CAL) {
            Estimador_SetGroundReference(s_suma_baro / (float)s_n_baro);
        }
        return;
    }

    float z = med - s_altitud_suelo;
    float y = z - s_h;  // innovación

    // Rechazo de picos: si la medida salta demasiado se ignora, pero tras
    // varios rechazos seguidos se acepta para no quedarse enganchado
    if (fabsf(y) > EST_GATE_M && s_rechazos < EST_MAX_RECHAZOS) {
        s_rechazos++;
        return;
    }
    s_rechazos = 0;

    // Corrección
    float S  = s_P00 + EST_SIGMA_BARO * EST_SIGMA_BARO;
    float K0 = s_P00 / S;
    float K1 = s_P10 / S;

    s_h += K0 * y;
    s_v += K1 * y;

    float p00 = s_P00;
    float p01 = s_P01;
    s_P00 = (1.0f - K0) * p00;
    s_P01 = (1.0f - K0) * p01;
    s_P10 = s_P10 - K1 * p00;
    s_P11 = s_P11 - K1 * p01;
}

// Compatibilidad con la llamada antigua (baro e IMU a la misma frecuencia)
void Estimador_Update(float altitud_raw, float accel_z, float dt)
{
    Estimador_Predict(accel_z, dt);
    Estimador_UpdateBaro(altitud_raw);
}

float Estimador_GetAltitude(void)
{
    return s_h;
}

float Estimador_GetVerticalVelocity(void)
{
    return s_v;
}

float Estimador_GetAccelZ(void)
{
    return s_accel_z;  // ya filtrada
}

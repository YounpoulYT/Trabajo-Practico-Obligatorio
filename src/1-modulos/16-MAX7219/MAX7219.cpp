#include "MAX7219.h"

// Direcciones de los registros INTERNOS DEL MAX7219, segun su datasheet.
// No son direcciones de memoria del LPC845.
#define MAX_REG_DECODE       0x09
#define MAX_REG_INTENSIDAD   0x0A
#define MAX_REG_SCAN_LIMIT   0x0B
#define MAX_REG_SHUTDOWN     0x0C
#define MAX_REG_DISPLAY_TEST 0x0F

Max7219::Max7219(ComunicacionSincronica *comunicacion, Outputs *load)
{
    m_comunicacion = comunicacion;
    m_load = load;
    m_inicializado = false;
    Limpiar(); // Solo borra nuestra RAM. El constructor no transmite nada.
}

bool Max7219::Inicializar(uint8_t intensidad)
{
    m_inicializado = false;
    if (m_comunicacion == nullptr || m_load == nullptr || intensidad > 15)
        return false;

    // Con actividad LOW: ClrPin deja LOAD fisicamente en ALTO (reposo).
    m_load->ClrPin();

    // Desactivamos el modo de prueba, que podria forzar todos los LED encendidos.
    if (!EnviarATodos(MAX_REG_DISPLAY_TEST, 0))
        return false;

    // Mantenemos la pantalla apagada mientras la configuramos.
    if (!EnviarATodos(MAX_REG_SHUTDOWN, 0))
        return false;

    // Sin decodificacion BCD: cada bit controla un LED de la matriz.
    if (!EnviarATodos(MAX_REG_DECODE, 0))
        return false;

    // Se recorren los ocho digitos/filas: el registro lleva cantidad - 1.
    if (!EnviarATodos(MAX_REG_SCAN_LIMIT, 7))
        return false;

    if (!EnviarATodos(MAX_REG_INTENSIDAD, intensidad))
        return false;

    // Borramos tanto nuestra imagen como la memoria de los ocho MAX7219.
    Limpiar();
    for (uint8_t fila = 0; fila < 8; fila++)
    {
        // Las filas 0 a 7 se escriben en los registros 1 a 8.
        if (!EnviarATodos(fila + 1, 0))
            return false;
    }

    // Funcionamiento normal: el MAX7219 se ocupa del barrido de los LED.
    if (!EnviarATodos(MAX_REG_SHUTDOWN, 1))
        return false;

    m_inicializado = true;
    return true;
}

bool Max7219::SetIntensidad(uint8_t intensidad)
{
    if (!m_inicializado || intensidad > 15)
        return false;
    return EnviarATodos(MAX_REG_INTENSIDAD, intensidad);
}

bool Max7219::SetIntensidadModuloSuperior(uint8_t posicion, uint8_t intensidad)
{
    // Posiciones de izquierda a derecha: 0, 1, 2 y 3.
    if (!m_inicializado || posicion >= 4 || intensidad > 15)
        return false;

    // Mismo orden físico que usa SetPixel() para la tira superior.
    uint8_t modulo = posicion;

    if (MATRIZ_MODULOS_AL_REVES)
        modulo = 3 - modulo;

    if (MATRIZ_TIRAS_AL_REVES)
        modulo += 4;

    // Los demás chips reciben registro 0 (NO-OP) y conservan su brillo.
    uint8_t datos[2 * MATRIZ_MODULOS] = {};
    uint8_t indice = 2 * (MATRIZ_MODULOS - 1 - modulo);

    datos[indice]     = MAX_REG_INTENSIDAD;
    datos[indice + 1] = intensidad;

    return Enviar(datos);
}

void Max7219::Limpiar()
{
    for (uint8_t modulo = 0; modulo < MATRIZ_MODULOS; modulo++)
    {
        for (uint8_t fila = 0; fila < 8; fila++)
            m_imagen[modulo][fila] = 0;
    }
}

bool Max7219::SetPixel(uint8_t fila, uint8_t columna, bool encendido)
{
    if (fila >= MATRIZ_FILAS || columna >= MATRIZ_COLUMNAS)
        return false;

    // Filas 0..7: tira de ARRIBA. Filas 8..15: tira de ABAJO.
    bool tiraDeAbajo = (fila >= 8);
    fila = fila % 8; // Fila dentro de la tira: 0 a 7.

    // Modulos puestos al reves: la fila de arriba es la ultima del MAX7219.
    if (MATRIZ_FILAS_AL_REVES)
        fila = 7 - fila;

    if (tiraDeAbajo && MATRIZ_ABAJO_GIRADA)
    {
        // La tira esta dada vuelta: lo de arriba queda abajo y la izquierda a la derecha.
        fila = 7 - fila;
        columna = (MATRIZ_COLUMNAS - 1) - columna;
    }

    // La primera tira de la cadena usa los chips 0 a 3 y la segunda los chips 4 a 7.
    bool esLaSegunda = MATRIZ_TIRAS_AL_REVES ? !tiraDeAbajo : tiraDeAbajo;
    uint8_t primerModulo = esLaSegunda ? 4 : 0;

    // Cada modulo ocupa 8 columnas: posicion 0 = el de la izquierda, 3 = el de la derecha.
    uint8_t posicion = columna / 8;
    uint8_t columnaLocal = columna % 8;

    // Si el primer chip de la cadena esta a la derecha, el de la izquierda es el ultimo.
    if (MATRIZ_MODULOS_AL_REVES)
        posicion = 3 - posicion;

    uint8_t modulo = primerModulo + posicion;

    // Convencion: columna local 0 (la de la izquierda) corresponde al bit 7.
    uint8_t mascara = 1U << (7 - columnaLocal);
    if (MATRIZ_COLUMNAS_AL_REVES)
        mascara = 1U << columnaLocal;

    if (encendido)
        m_imagen[modulo][fila] |= mascara;
    else
        m_imagen[modulo][fila] &= ~mascara;

    return true;
}

bool Max7219::Actualizar()
{
    if (!m_inicializado)
        return false;

    for (uint8_t fila = 0; fila < 8; fila++)
    {
        uint8_t datos[2 * MATRIZ_MODULOS]; // Ocho chips por dos bytes (registro + dato).

        for (uint8_t posicion = 0; posicion < MATRIZ_MODULOS; posicion++)
        {
            // Los primeros bytes avanzan hasta el chip mas lejano.
            // Por eso transmitimos en el orden: modulo 7, 6, ... 1, 0.
            uint8_t modulo = (MATRIZ_MODULOS - 1) - posicion;
            datos[2 * posicion] = fila + 1;
            datos[2 * posicion + 1] = m_imagen[modulo][fila];
        }

        // Los ocho chips reciben su fila con un unico pulso de LOAD.
        if (!Enviar(datos))
            return false;
    }

    return true;
}

bool Max7219::EnviarATodos(uint8_t registro, uint8_t dato)
{
    uint8_t datos[2 * MATRIZ_MODULOS];
    for (uint8_t modulo = 0; modulo < MATRIZ_MODULOS; modulo++)
    {
        datos[2 * modulo] = registro;
        datos[2 * modulo + 1] = dato;
    }
    return Enviar(datos);
}

bool Max7219::Enviar(const uint8_t *datos)
{
    // Esta salida debe estar configurada con actividad LOW.
    m_load->SetPin(); // Activa LOAD: nivel fisico BAJO.

    // 16 bytes = ocho palabras de 16 bits = 128 pulsos de reloj.
    // Transmitir espera hasta que haya terminado de salir el ultimo bit.
    bool ok = m_comunicacion->Transmitir(datos, 2 * MATRIZ_MODULOS);

    // El flanco ascendente carga los registros de los ocho MAX7219.
    // Liberamos LOAD tambien cuando falla el bus; puede quedar una imagen parcial.
    m_load->ClrPin(); // Desactiva LOAD: nivel fisico ALTO.

    if (!ok)
        m_inicializado = false; // Habra que reinicializar el bus y la matriz.

    return ok;
}

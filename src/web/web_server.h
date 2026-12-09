#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>
#include "types.h"

/**
 * @brief Inicia el punto de acceso Wi-Fi (AP) y el servidor HTTP local.
 * @param stateRef Referencia al estado global del sistema.
 * @return true si el AP y el servidor arrancaron correctamente.
 */
bool initWebServer(SystemState& stateRef,
                   const char* apSsid,
                   const char* apPassword,
                   uint16_t port);

/**
 * @brief Atiende peticiones HTTP entrantes sin bloquear el ciclo principal.
 */
void handleWebServer();

/**
 * @brief Devuelve la direccion IP local del punto de acceso (ej. "192.168.4.1").
 */
const char* getWebServerIp();

#endif // WEB_SERVER_H

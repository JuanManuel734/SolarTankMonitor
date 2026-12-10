// =====================================================================
//  Dispositivo "Calentador" para Sinric Pro (plantilla personalizada)
// =====================================================================
//  Un solo dispositivo de Sinric Pro reúne todo lo que Alexa necesita:
//    - Temperature Sensor : temperatura del agua
//        "Alexa, ¿cuál es la temperatura del calentador?"
//    - Range "rangeInstance1" (Nivel, 0 a 100 %, solo consulta)
//        "Alexa, ¿cuál es el nivel del calentador?"
//    - Range "rangeInstance2" (Tiempo despierto, 0 a 60 min)
//        "Alexa, pon el tiempo despierto del calentador en 30"
//    - Power State : encender = despertar 15 min, apagar = reposo
//        "Alexa, enciende / apaga el calentador"
//    - Push Notification : aviso de nivel bajo en la app Sinric Pro
//
//  La plantilla se crea en portal.sinric.pro > Device Templates con las
//  capacidades EN ESTE ORDEN (Sinric numera los Range en el orden en que
//  se agregan): Power, Range (Nivel), Range (Tiempo despierto),
//  Temperature Sensor, Push Notification. Ver README, sección 8.
// =====================================================================
#pragma once

#include <SinricProDevice.h>
#include <Capabilities/PowerStateController.h>
#include <Capabilities/RangeController.h>
#include <Capabilities/TemperatureSensor.h>
#include <Capabilities/PushNotification.h>

#define RANGO_NIVEL   "rangeInstance1"
#define RANGO_TIEMPO  "rangeInstance2"

class Calentador : public SinricProDevice,
                   public PowerStateController<Calentador>,
                   public RangeController<Calentador>,
                   public TemperatureSensor<Calentador>,
                   public PushNotification<Calentador> {
  friend class PowerStateController<Calentador>;
  friend class RangeController<Calentador>;
  friend class TemperatureSensor<Calentador>;
  friend class PushNotification<Calentador>;
 public:
  Calentador(const String &deviceId) : SinricProDevice(deviceId, "Calentador") {}
};

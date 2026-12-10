// =====================================================================
//  Dispositivo "Calentador" para Sinric Pro (plantilla personalizada)
// =====================================================================
//  Un solo dispositivo de Sinric Pro reúne lo que Alexa necesita. El plan
//  gratuito permite 3 capacidades por plantilla:
//    - Range "rangeInstance1" (Nivel, 0 a 100 %, solo consulta)
//        "Alexa, ¿cuál es el nivel del calentador?"
//    - Range "rangeInstance2" (Tiempo despierto, 0 a 60 min)
//        "Alexa, pon el tiempo despierto del calentador en 30"  (0 = dormir)
//        "Alexa, ¿cuál es el tiempo despierto del calentador?"
//    - Temperature Sensor : temperatura del agua
//        "Alexa, ¿cuál es la temperatura del calentador?"
//
//  La plantilla se crea en portal.sinric.pro > Plantillas de dispositivos
//  con las capacidades EN ESTE ORDEN (Sinric numera los Range en el orden
//  en que se agregan): Range (Nivel), Range (Tiempo despierto),
//  Temperature Sensor. En el portal traducido, Range aparece como
//  "Abarcar". Ver README, sección 8.
// =====================================================================
#pragma once

#include <SinricProDevice.h>
#include <Capabilities/RangeController.h>
#include <Capabilities/TemperatureSensor.h>

#define RANGO_NIVEL   "rangeInstance1"
#define RANGO_TIEMPO  "rangeInstance2"

class Calentador : public SinricProDevice,
                   public RangeController<Calentador>,
                   public TemperatureSensor<Calentador> {
  friend class RangeController<Calentador>;
  friend class TemperatureSensor<Calentador>;
 public:
  Calentador(const String &deviceId) : SinricProDevice(deviceId, "Calentador") {}
};

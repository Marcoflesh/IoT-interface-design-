(function (raiz) {
  "use strict";

  var UMBRALES_DEFECTO = {
    ph:            { min: 6.5, max: 8.5,  critMin: 6.0, critMax: 9.0 },
    turbidez:      { min: 0,   max: 10,   critMin: null, critMax: 15 },
    conductividad: { min: 50,  max: 1500, critMin: null, critMax: 3000 },
    temperatura:   { min: 10,  max: 40,   critMin: 5,    critMax: 45 }
  };

  var VARIABLES = {
    ph:            { nombre: "pH",            unidad: "",      decimales: 2, escalaMin: 0, escalaMax: 14 },
    turbidez:      { nombre: "Turbidez",      unidad: "%",     decimales: 1, escalaMin: 0, escalaMax: 30 },
    conductividad: { nombre: "Conductividad", unidad: "µS/cm", decimales: 0, escalaMin: 0, escalaMax: 3000 },
    temperatura:   { nombre: "Temperatura",   unidad: "°C",    decimales: 1, escalaMin: 0, escalaMax: 50 }
  };

  var CLAVES = ["ph", "turbidez", "conductividad", "temperatura"];

  function esNumero(v) {
    return typeof v === "number" && isFinite(v);
  }

  function evaluarVariable(valor, u) {
    if (!esNumero(valor)) return "sin-dato";
    if ((esNumero(u.critMin) && valor < u.critMin) || (esNumero(u.critMax) && valor > u.critMax)) {
      return "critico";
    }
    if ((esNumero(u.min) && valor < u.min) || (esNumero(u.max) && valor > u.max)) {
      return "fuera";
    }
    return "ok";
  }

  function clasificar(lectura, umbrales, opciones) {
    umbrales = umbrales || UMBRALES_DEFECTO;
    opciones = opciones || {};
    var resultado = { estado: "gris", fuera: [], criticos: [], faltantes: [], detalle: {}, enRango: 0 };

    for (var i = 0; i < CLAVES.length; i++) {
      var k = CLAVES[i];
      var e = evaluarVariable(lectura ? lectura[k] : null, umbrales[k]);
      resultado.detalle[k] = e;
      if (e === "sin-dato") resultado.faltantes.push(k);
      else if (e === "ok") resultado.enRango++;
      else {
        resultado.fuera.push(k);
        if (e === "critico") resultado.criticos.push(k);
      }
    }

    if (resultado.faltantes.length > 0) {
      resultado.estado = "gris";
    } else if (opciones.criticoRojo && resultado.criticos.length > 0) {
      resultado.estado = "rojo";
    } else if (resultado.enRango === CLAVES.length) {
      resultado.estado = "verde";
    } else if (resultado.enRango >= 2) {
      resultado.estado = "amarillo";
    } else {
      resultado.estado = "rojo";
    }
    return resultado;
  }

  function estaVencida(fecha, ahora, minutos) {
    if (!(fecha instanceof Date) || isNaN(fecha.getTime())) return true;
    return (ahora.getTime() - fecha.getTime()) > minutos * 60 * 1000;
  }

  var Semaforo = {
    UMBRALES_DEFECTO: UMBRALES_DEFECTO,
    VARIABLES: VARIABLES,
    CLAVES: CLAVES,
    evaluarVariable: evaluarVariable,
    clasificar: clasificar,
    estaVencida: estaVencida
  };

  if (typeof module !== "undefined" && module.exports) {
    module.exports = Semaforo;
  } else {
    raiz.Semaforo = Semaforo;
  }
})(typeof window !== "undefined" ? window : this);

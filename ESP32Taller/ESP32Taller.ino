/**
 * @file
 * @brief ESP32 – AP + WebServer
 *
 * Este programa configura un ESP32 como punto de acceso (AP) abierto con nombre "ESP32-AP-Taller".
 * Permite controlar dos salidas digitales (GPIO26 y GPIO27) y una salida PWM (GPIO14) mediante una interfaz web.
 *
 * - GPIO26 y GPIO27 se pueden encender/apagar con botones.
 * - GPIO14 se controla con un slider que ajusta el PWM (0 a 255) mediante `analogWrite()`.
 *
 * @author Fabio Alejandro Ramirez Poloche
 * @date 2025
 */
#include <WiFi.h>
#include <WiFiAP.h>
#include <WebServer.h>

/// SSID del punto de acceso WiFi.
const char * ap_ssid     = "ESP32-AP-Taller";
/// Contraseña del punto de acceso (vacía = abierto).
const char * ap_password = "";
/// Puerto del servidor web.
const int    server_port = 80;

// Pines

/// GPIO26 - Salida digital 1 (ON/OFF).
const uint8_t PIN_A   = 26;   // Digital 1
/// GPIO27 - Salida digital 2 (ON/OFF).
const uint8_t PIN_B   = 27;   // Digital 2
/// GPIO14 - Salida PWM controlada por slider.
const uint8_t PIN_PWM = 14;   // PWM por slider

/// Objeto del servidor web.
WebServer myserver(server_port);
/// Valor actual de PWM para GPIO14 (0–255).
volatile uint8_t g_pwmDuty = 0; // 0..255

/**
 * @brief Genera un string JSON con el estado de los pines.
 * 
 * @return Estado de los GPIO26, GPIO27 y GPIO14 (PWM) en formato JSON.
 */
String stateJson() {
  String j = "{";
  j += "\"D26\":" + String(digitalRead(PIN_A)) + ",";
  j += "\"D27\":" + String(digitalRead(PIN_B)) + ",";
  j += "\"PWM14\":" + String(g_pwmDuty);
  j += "}";
  return j;
}

/**
 * @brief Manejador de la ruta raíz ("/").
 * 
 * Devuelve una página HTML con botones para controlar los pines digitales
 * y un slider para el PWM en GPIO14.
 */
void handleRoot() {
  String content =
  "<!DOCTYPE html><html><head><meta charset='utf-8'/>"
  "<meta name='viewport' content='width=device-width,initial-scale=1'/>"
  "<title>ESP32 Control</title>"
  "<style>"
  "body{font-family:system-ui,Arial;margin:20px}"
  ".card{max-width:640px;padding:16px;border:1px solid #ccc;border-radius:12px}"
  ".row{display:flex;gap:12px;align-items:center;margin:10px 0;flex-wrap:wrap}"
  "button{padding:10px 14px;border-radius:8px;border:1px solid #888;cursor:pointer}"
  ".tag{display:inline-block;min-width:64px;text-align:center;padding:6px 10px;border-radius:999px;border:1px solid #888}"
  ".on{background:#dfffe0}.off{background:#ffe0e0}"
  "input[type=range]{width:260px}"
  "</style></head><body>"
  "<div class='card'>"
  "<h2>ESP32 – Digital (26/27) + PWM (14)</h2>"
  "<p>AP: <b>ESP32-AP-Taller</b>. GPIO26 y GPIO27 con botones; GPIO14 por PWM (0–255).</p>"

  "<div class='row'><h3>GPIO26 (Digital)</h3></div>"
  "<div class='row'>"
  "<button onclick=\"setPin(26,1)\">ON</button>"
  "<button onclick=\"setPin(26,0)\">OFF</button>"
  "<span id='s26' class='tag'>...</span>"
  "</div>"

  "<div class='row'><h3>GPIO27 (Digital)</h3></div>"
  "<div class='row'>"
  "<button onclick=\"setPin(27,1)\">ON</button>"
  "<button onclick=\"setPin(27,0)\">OFF</button>"
  "<span id='s27' class='tag'>...</span>"
  "</div>"

  "<hr/>"

  "<div class='row'><h3>GPIO14 (PWM por slider)</h3></div>"
  "<div class='row'>"
  "<input id='pwm14' type='range' min='0' max='255' step='1' oninput='live14(this.value)'>"
  "<span>Valor: <b id='pwmv14'>0</b></span>"
  "<span id='s14' class='tag'>PWM:0</span>"
  "</div>"

  "<p><small>Conecta LEDs (con resistencia 220–330 Ω) a 26, 27 y 14 hacia GND. El slider regula el brillo en 14.</small></p>"
  "</div>"

  "<script>"
  "function updateTag(id,on){const el=document.getElementById(id);"
    "el.textContent=(on==1?'ON':'OFF');"
    "el.className='tag '+(on==1?'on':'off');}"
  "async function refresh(){"
    "try{let r=await fetch('/api/state');let j=await r.json();"
    "updateTag('s26',j.D26);"
    "updateTag('s27',j.D27);"
    "document.getElementById('pwm14').value=j.PWM14;"
    "document.getElementById('pwmv14').textContent=j.PWM14;"
    "document.getElementById('s14').textContent='PWM:'+j.PWM14;"
    "}catch(e){console.log(e);} }"

  "async function setPin(pin,val){try{await fetch('/api/set?pin='+pin+'&val='+val);refresh();}catch(e){console.log(e);}}"

  "let t14=null;"
  "function live14(v){document.getElementById('pwmv14').textContent=v;"
    "document.getElementById('s14').textContent='PWM:'+v;"
    "if(t14)clearTimeout(t14); t14=setTimeout(()=>setPWM14(v),120);} "
  "async function setPWM14(v){try{await fetch('/api/pwm?duty='+v);}catch(e){console.log(e);}}"

  "refresh();setInterval(refresh,1500);"
  "</script>"
  "</body></html>";

  myserver.send(200, "text/html", content);
}

/**
 * @brief Manejador de la API REST "/api/state".
 * 
 * Devuelve el estado actual de los pines en formato JSON.
 */
void handleApiState() {
  myserver.send(200, "application/json", stateJson());
}


/**
 * @brief Manejador de la API REST "/api/set".
 * 
 * Permite cambiar el estado de los pines digitales (GPIO26 o GPIO27).
 * Requiere los parámetros:
 * - `pin`: número del pin (26 o 27)
 * - `val`: valor (0 o 1)
 */
void handleApiSet() {
  if (!myserver.hasArg("pin") || !myserver.hasArg("val")) {
    myserver.send(400, "text/plain", "Faltan argumentos pin/val"); return;
  }
  int pin = myserver.arg("pin").toInt();
  int val = myserver.arg("val").toInt();
  if (!((pin==PIN_A)||(pin==PIN_B)) || !((val==0)||(val==1))) {
    myserver.send(400, "text/plain", "Argumentos invalidos"); return;
  }
  digitalWrite(pin, val ? HIGH : LOW);
  myserver.send(200, "application/json", stateJson());
}

/**
 * @brief Manejador de la API REST "/api/pwm".
 * 
 * Permite actualizar el valor de PWM en GPIO14.
 * Requiere el parámetro:
 * - `duty`: valor entre 0 y 255
 */
void handleApiPWM() {
  if (!myserver.hasArg("duty")) {
    myserver.send(400, "text/plain", "Falta duty (0..255)"); return;
  }
  int d = myserver.arg("duty").toInt();
  if (d < 0) d = 0; if (d > 255) d = 255;
  g_pwmDuty = (uint8_t)d;
  analogWrite(PIN_PWM, g_pwmDuty);   // PWM sin LEDC
  myserver.send(200, "application/json", stateJson());
}

/**
 * @brief Manejador para rutas no encontradas.
 * 
 * Devuelve una página simple con error 404.
 */
void handleNotFound() {
  myserver.send(404, "text/html",
    "<html><body><h3>404: Recurso no encontrado</h3><p><a href='/'>Inicio</a></p></body></html>");
}

/**
 * @brief Función de configuración inicial.
 * 
 * Inicializa los pines, el punto de acceso WiFi y las rutas del servidor web.d
 */
void setup() {
  Serial.begin(115200);
  pinMode(PIN_A, OUTPUT); digitalWrite(PIN_A, LOW);
  pinMode(PIN_B, OUTPUT); digitalWrite(PIN_B, LOW);
  pinMode(PIN_PWM, OUTPUT); analogWrite(PIN_PWM, 0);

  if (!WiFi.softAP(ap_ssid)) { Serial.println("Error creando AP"); while(true) delay(1000); }
  Serial.print("AP iniciado. IP: "); Serial.println(WiFi.softAPIP());

  myserver.on("/",           handleRoot);
  myserver.on("/api/state",  handleApiState);
  myserver.on("/api/set",    handleApiSet);
  myserver.on("/api/pwm",    handleApiPWM);
  myserver.onNotFound(handleNotFound);
  myserver.begin();
  Serial.println("Servidor HTTP iniciado");
}

/**
 * @brief Bucle principal del programa.
 * 
 * Atiende peticiones HTTP entrantes.
 */
void loop() {
  myserver.handleClient();
  delay(5);
}

/**
 * @file CalculadoraBasica.ino
 * @author Fabio Alejandro Ramirez Poloche
 * @brief Calculadora básica de enteros por Serial con señalización mediante LED.
 *
 * Funcionalidad:
 *  - Operaciones: suma (+), resta (-), multiplicación (*), división (/ con redondeo) y potenciación (^).
 *  - Entrada por consola serial: el usuario puede escribir el signo (+, -, *, /, ^) o el número (1..5).
 *  - Salida: el resultado se imprime en Serial y se indica con el LED integrado:
 *      • 1 parpadeo  -> resultado > 0
 *      • 2 parpadeos -> resultado < 0
 *      • 3 parpadeos -> resultado = 0
 *
 * @note La división redondea al entero más cercano (mitades fuera de cero, usando lround()).
 * @note La potenciación con exponente negativo calcula el valor fraccionario y luego redondea.
 */

#include <Arduino.h>
#include <math.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif

/// Pin del LED integrado (típicamente 13 en Arduino UNO).
const int LEDPIN = LED_BUILTIN;

/// Muestra el menú de opciones por Serial.
void mostrarMenu();

/// Lee la operación solicitada (+, -, *, /, ^) o su número (1..5). También acepta 'm' para mostrar el menú.
/**
 * @brief Lee una línea del Monitor Serial y determina la operación.
 * @return Caracter con la operación elegida ('+', '-', '*', '/', '^') o 'm' si se desea mostrar el menú.
 */
char leerOperacion();

/// Solicita y lee un número entero desde el Monitor Serial.
/**
 * @brief Pide un entero con un mensaje y devuelve el valor leído (con eco).
 * @param prompt Mensaje que se muestra antes de leer.
 * @return Valor entero ingresado por el usuario.
 */
long leerEntero(const char* prompt);

/// Indica con el LED el signo del resultado.
/**
 * @brief Parpadea el LED integrado según el signo del resultado.
 * @param r Resultado entero: >0 (1 parpadeo), <0 (2 parpadeos), =0 (3 parpadeos).
 */
void senalarResultado(long r);

/// Redondea al entero más cercano con la semántica de lround() (mitades fuera de cero).
/**
 * @brief Redondea un valor de punto flotante al entero más cercano.
 * @param x Valor double a redondear.
 * @return Entero redondeado (0.5 -> 1, -0.5 -> -1, etc.).
 */
static long redondearCercano(double x) {
  return lround(x);
}

/**
 * @brief Inicializa Serial, configura el pin del LED y muestra el menú.
 */
void setup() {
  pinMode(LEDPIN, OUTPUT);
  Serial.begin(9600);
  Serial.setTimeout(30000);
  mostrarMenu();
}

/**
 * @brief Bucle principal: lee operación y operandos, calcula y muestra el resultado.
 */
void loop() {
  if (!Serial.available()) return;

  // '+', '-', '*', '/', '^' o 'm'
  char op = leerOperacion();
  if (op == 'm') {
    mostrarMenu();
    return;
  }

  long a = leerEntero("Ingresa el primer entero: ");
  long b = leerEntero("Ingresa el segundo entero: ");

  long r = 0;
  bool ok = true;

  switch (op) {
    case '+': r = a + b; break;
    case '-': r = a - b; break;
    case '*': r = a * b; break;

    case '/': {
      if (b == 0) {
        ok = false;
        Serial.println("Error: división por cero.");
      } else {
        double q = (double)a / (double)b;
        r = redondearCercano(q);   // redondeo al entero más cercano
      }
      break;
    }

    case '^': {
      // Potencia entera; si exponente < 0, calcula fraccionario y redondea
      if (b < 0) {
        if (a == 0) {
          ok = false;
          Serial.println("Error: 0 elevado a exponente negativo es indefinido.");
        } else {
          double q = pow((double)a, (double)b);
          r = redondearCercano(q);
        }
      } else {
        long res = 1;
        for (long i = 0; i < b; ++i) {
          res *= a;
        }
        r = res;
      }
      break;
    }

    default:
      ok = false;
      Serial.println("Opcion inválida. Escribe 'm' para ver el menú.");
  }

  if (!ok) return;

  Serial.print("Resultado: ");
  Serial.println(r);
  senalarResultado(r);
}

/* ---------- Implementaciones de utilidades ---------- */

/**
 * @brief Muestra el menú con las operaciones disponibles y el modo de uso.
 */
void mostrarMenu() {
  Serial.println();
  Serial.println("=== CALCULADORA (enteros) ===");
  Serial.println("Operaciones (puedes escribir el número o el signo):");
  Serial.println("  1) +  Suma");
  Serial.println("  2) -  Resta");
  Serial.println("  3) *  Multiplicación");
  Serial.println("  4) /  División (redondeo al mas cercano)");
  Serial.println("  5) ^  Potenciacion (entera; si exponente < 0, redondea)");
  Serial.println();
  Serial.println("Uso:");
  Serial.println("  1) Escribe el operador (+, -, *, /, ^) o el numero que lo acompaña, luego presiona Enter");
  Serial.println("  2) Escribe el primer entero y presiona Enter");
  Serial.println("  3) Escribe el segundo entero y presiona Enter");
  Serial.println();
  Serial.println("Ejemplos:");
  Serial.println("  +   (suma)             o   1");
  Serial.println("  -   (resta)            o   2");
  Serial.println("  *   (multiplicación)   o   3");
  Serial.println("  /   (división)         o   4");
  Serial.println("  ^   (potencia)         o   5");
  Serial.println();
  Serial.println("Escribe 'm' y Enter para volver a ver este menú.");
  Serial.println();
}

/**
 * @brief Lee la operación (signo o número) elegida por el usuario.
 * @return '+', '-', '*', '/', '^' o 'm' (mostrar menú si la línea está vacía).
 */
char leerOperacion() {
  String linea = Serial.readStringUntil('\n');
  linea.trim();
  if (linea.length() == 0) return 'm';
  char c = linea.charAt(0);
  // Aceptar 1..5 como atajos
  if (c == '1') c = '+';
  if (c == '2') c = '-';
  if (c == '3') c = '*';
  if (c == '4') c = '/';
  if (c == '5') c = '^';
  Serial.println(c);   // eco para que el usuario vea lo que eligio
  return c;
}

/**
 * @brief Pide y lee un número entero desde Serial, mostrando el valor ingresado.
 * @param prompt Texto mostrado antes de leer el entero.
 * @return Entero leído (admite signo).
 */
long leerEntero(const char* prompt) {
  Serial.print(prompt);
  while (!Serial.available()) { /* espera */ }
  long v = Serial.parseInt();
  Serial.println(v);              // eco + salto de línea
  Serial.readStringUntil('\n');   // limpia resto de la línea
  return v;
}

/**
 * @brief Hace parpadear el LED integrado según el signo del resultado.
 * @param r Resultado entero para evaluar el patrón de parpadeo.
 */
void senalarResultado(long r) {
  int veces = (r > 0) ? 1 : (r < 0 ? 2 : 3);
  for (int i = 0; i < veces; i++) {
    digitalWrite(LEDPIN, HIGH);
    delay(500);
    digitalWrite(LEDPIN, LOW);
    delay(500);
  }
}
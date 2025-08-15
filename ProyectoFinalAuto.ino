#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>

// Configuración WiFi
const char* ssid = "tp_link BAC1";
const char* password = "Atisha98";

// Configuración del sensor (pines para NodeMCU)
const int trigPin = D5;  // GPIO14
const int echoPin = D6;  // GPIO12

// Variable para la distancia
float distance = 0;

// Crear servidor web en puerto 80
AsyncWebServer server(80);

// HTML y JavaScript para la interfaz web (se mantiene igual)
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <title>Sensor de Distancia ESP8266</title>
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <style>
    body { font-family: Arial; text-align: center; margin: 0 auto; padding: 20px; }
    .container { width: 80%; margin: 0 auto; }
    .distance-display { 
      font-size: 2em; 
      margin: 20px; 
      padding: 20px;
      border: 2px solid #3498db;
      border-radius: 10px;
      display: inline-block;
    }
  </style>
</head>
<body>
  <h1>Sistema de Detección de Distancia ESP8266</h1>
  <div class="container">
    <div class="distance-display">
      Distancia: <span id="distanceValue">0</span> cm
    </div>
    <canvas id="distanceChart"></canvas>
  </div>
  
  <script>
    const ctx = document.getElementById('distanceChart').getContext('2d');
    const distanceChart = new Chart(ctx, {
      type: 'line',
      data: {
        labels: [],
        datasets: [{
          label: 'Distancia (cm)',
          data: [],
          borderColor: 'rgba(54, 162, 235, 1)',
          backgroundColor: 'rgba(54, 162, 235, 0.1)',
          tension: 0.1,
          fill: true
        }]
      },
      options: {
        scales: {
          y: {
            beginAtZero: true,
            max: 50
          }
        }
      }
    });

    // Actualizar datos cada segundo
    setInterval(() => {
      fetch('/data')
        .then(response => response.json())
        .then(data => {
          document.getElementById('distanceValue').textContent = data.distance.toFixed(2);
          
          // Actualizar gráfico (mantener últimos 20 valores)
          const now = new Date();
          const time = now.getMinutes() + ':' + now.getSeconds();
          
          if(distanceChart.data.labels.length > 20) {
            distanceChart.data.labels.shift();
            distanceChart.data.datasets[0].data.shift();
          }
          
          distanceChart.data.labels.push(time);
          distanceChart.data.datasets[0].data.push(data.distance);
          distanceChart.update();
        });
    }, 1000);
  </script>
</body>
</html>
)rawliteral";

float getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH);
  float currentDistance = duration * 0.034 / 2;
  
  Serial.print("Medición cruda - Duración: ");
  Serial.print(duration);
  Serial.print("µs, Distancia: ");
  Serial.print(currentDistance);
  Serial.println(" cm");
  
  return currentDistance;
}

void setup() {
  Serial.begin(9600);
  delay(1000); // Espera crítica para inicialización
  
  Serial.println("\n\n--- INICIALIZANDO SISTEMA ---");
  Serial.println("Configurando pines del sensor...");
  
  // Configurar pines
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  
  digitalWrite(trigPin, LOW);
  digitalWrite(LED_BUILTIN, HIGH); // LED apagado (lógica inversa)
  
  Serial.println("Conectando a WiFi: " + String(ssid));
  
  WiFi.begin(ssid, password);
  
  unsigned long wifiStartTime = millis();
  bool ledState = false;
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    digitalWrite(LED_BUILTIN, ledState); // Parpadeo durante conexión
    ledState = !ledState;
    Serial.print(".");
    
    // Timeout después de 20 segundos
    if (millis() - wifiStartTime > 20000) {
      Serial.println("\nError: Timeout de conexión WiFi");
      Serial.println("Verifica:");
      Serial.println("1. Credenciales correctas");
      Serial.println("2. Que el WiFi está activo");
      Serial.println("3. Que el ESP está en rango");
      while(1) { // Bucle infinito con parpadeo rápido
        digitalWrite(LED_BUILTIN, LOW);
        delay(100);
        digitalWrite(LED_BUILTIN, HIGH);
        delay(100);
      }
    }
  }
  
  digitalWrite(LED_BUILTIN, HIGH); // LED off
  Serial.println("\nWiFi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Configurar rutas del servidor web
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    Serial.println("Cliente conectado a la interfaz web");
    request->send_P(200, "text/html", index_html);
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    distance = getDistance();
    String json = "{\"distance\":" + String(distance) + "}";
    Serial.println("Enviando datos: " + json);
    request->send(200, "application/json", json);
  });
  
  // Iniciar servidor
  server.begin();
  Serial.println("Servidor HTTP iniciado");
  Serial.println("Sistema listo");
  Serial.println("----------------------------");
}

void loop() {
  static unsigned long lastBlink = 0;
  static bool ledState = false;
  
  // Parpadeo cada 2 segundos indicando sistema activo
  if (millis() - lastBlink > 2000) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);
    Serial.println("Sistema activo - Uptime: " + String(millis()/1000) + "s");
  }
  
  delay(10);
}

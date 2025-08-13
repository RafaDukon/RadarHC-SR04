#include <WiFi.h>
#include <AsyncTCP.h> 
#include <ESPAsyncWebServer.h>

// Configuración WiFi
const char* ssid = "TECNO POVA 5";
const char* password = "Atisha98";

// Configuración del sensor
const int trigPin = 12;
const int echoPin = 14;

// Variable para la distancia
float distance = 0;

// Crear servidor web en puerto 80
AsyncWebServer server(80);

// HTML y JavaScript para la interfaz web
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <title>Sensor de Distancia ESP32</title>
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
  <h1>Sistema de Detección de Distancia ESP32</h1>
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
  return duration * 0.034 / 2; // Convertir a cm
}

void setup() {
  Serial.begin(115200);
  
  // Configurar pines
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  // Conectar a WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Conectando a WiFi...");
  }
  Serial.println("Conectado a WiFi");
  Serial.print("Dirección IP: ");
  Serial.println(WiFi.localIP());
  
  // Configurar rutas del servidor web
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    distance = getDistance();
    String json = "{\"distance\":" + String(distance) + "}";
    request->send(200, "application/json", json);
  });
  
  // Iniciar servidor
  server.begin();
}

void loop() {
  // Solo necesitamos el servidor web, las mediciones se hacen cuando se solicita /data
  delay(100);
}

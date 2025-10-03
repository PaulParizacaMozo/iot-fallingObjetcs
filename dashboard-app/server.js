// --- Importaciones de módulos ---
import express from "express";
import http from "http";
import { Server as SocketIOServer } from "socket.io";
import mqtt from "mqtt";
import path from "path";
import { fileURLToPath } from "url";

// --- Configuración inicial ---
const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);

const MQTT_URL = process.env.MQTT_URL;
const MQTT_TOPIC = process.env.MQTT_TOPIC || "dispositivo/telemetria"; // Tópico por defecto
const PORT = process.env.PORT || 3000;

// --- Memoria en vivo para el historial de lecturas ---
const MAX_READINGS = 100; // Guardaremos las últimas 100 lecturas
const readingsHistory = [];
const pushReading = (reading) => {
  readingsHistory.push(reading);
  if (readingsHistory.length > MAX_READINGS) {
    readingsHistory.shift(); // Elimina la lectura más antigua si superamos el límite
  }
};

// --- Inicialización de la App ---
const app = express();
const server = http.createServer(app);
const io = new SocketIOServer(server);

console.log("Iniciando servidor del dashboard...");
console.log(`Intentando conectar a MQTT broker en ${MQTT_URL}`);

// --- Conexión al Broker MQTT ---
const mqttClient = mqtt.connect(MQTT_URL);

mqttClient.on("connect", () => {
  console.log("[MQTT] Conectado exitosamente al broker.");
  mqttClient.subscribe(MQTT_TOPIC, (err) => {
    if (err) {
      console.error("[MQTT] Error al suscribirse al tópico:", err);
    } else {
      console.log(`[MQTT] Suscrito al tópico: ${MQTT_TOPIC}`);
    }
  });
});

mqttClient.on("error", (err) => console.error("[MQTT] No se pudo conectar:", err));

// --- Lógica de la aplicación ---
mqttClient.on("message", (topic, payload) => {
  const message = payload.toString();
  console.log(`[MQTT] Mensaje recibido en tópico '${topic}': ${message}`);

  try {
    const data = JSON.parse(message);

    // Normalizamos el mensaje recibido
    const newReading = {
      velocidad: typeof data.velocidad === 'number' ? data.velocidad : 0,
      aceleracion: typeof data.aceleracion === 'number' ? data.aceleracion : 0,
      estado: typeof data.estado === 'number' ? data.estado : 0, // Asumimos estado numérico (ej. 0=off, 1=on)
      timestamp: data.timestamp || Date.now()
    };

    // Guardamos en el historial y lo emitimos a los clientes
    pushReading(newReading);
    io.emit("telemetry", newReading);

  } catch (e) {
    console.warn("[MQTT] El mensaje recibido no es un JSON válido:", message);
  }
});

// --- Servidor Web y API ---
// Servimos los archivos estáticos de la carpeta 'public'
app.use(express.static(path.join(__dirname, "public")));

// Creamos una API para que los nuevos clientes obtengan el historial
app.get("/api/history", (req, res) => {
  res.json(readingsHistory);
});

// --- Inicio del Servidor ---
server.listen(PORT, () => {
  console.log(`Dashboard escuchando en http://localhost:${PORT}`);
});

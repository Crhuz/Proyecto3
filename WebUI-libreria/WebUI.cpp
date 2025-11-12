#include "WebUI.h"
#include <pgmspace.h>

static uint8_t* parkingPtr = nullptr;

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Monitor de Parqueos en Tiempo Real</title>
    <link rel="stylesheet" href="styles.css">
</head>
<body class="dark-mode">
    <main class="container">
        <!-- Header -->
        <div class="header">
            <h1 class="title">Monitor de Parqueos</h1>
            <p class="subtitle">Estado en tiempo real de los espacios de estacionamiento</p>
        </div>

        <!-- Stats Cards -->
        <div class="stats-grid">
            <div class="stat-card">
                <div class="stat-content">
                    <p class="stat-label">Total</p>
                    <p class="stat-value">8</p>
                </div>
                <div class="stat-icon stat-icon-primary">
                    <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                        <path d="M14 16H9m5 0h.01M9 16h.01M7 2h10a2 2 0 012 2v12a2 2 0 01-2 2H7a2 2 0 01-2-2V4a2 2 0 012-2z"></path>
                    </svg>
                </div>
            </div>

            <div class="stat-card">
                <div class="stat-content">
                    <p class="stat-label">Disponibles</p>
                    <p class="stat-value stat-value-available" id="availableCount">8</p>
                </div>
                <div class="stat-icon stat-icon-available">
                    <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                        <path d="M14 16H9m5 0h.01M9 16h.01M7 2h10a2 2 0 012 2v12a2 2 0 01-2 2H7a2 2 0 01-2-2V4a2 2 0 012-2z"></path>
                    </svg>
                </div>
            </div>

            <div class="stat-card">
                <div class="stat-content">
                    <p class="stat-label">Ocupados</p>
                    <p class="stat-value stat-value-occupied" id="occupiedCount">0</p>
                </div>
                <div class="stat-icon stat-icon-occupied">
                    <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                        <path d="M14 16H9m5 0h.01M9 16h.01M7 2h10a2 2 0 012 2v12a2 2 0 01-2 2H7a2 2 0 01-2-2V4a2 2 0 012-2z"></path>
                    </svg>
                </div>
            </div>
        </div>

        <!-- Time Display -->
        <div class="time-display">
            <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                <circle cx="12" cy="12" r="10"></circle>
                <polyline points="12 6 12 12 16 14"></polyline>
            </svg>
            <span id="currentTime">Última actualización: 00:00:00</span>
        </div>

        <!-- Parking Grid -->
        <div class="parking-grid" id="parkingGrid">
            <!-- Los parqueos se generarán con JavaScript -->
        </div>

        <!-- Legend -->
        <div class="legend">
            <div class="legend-item">
                <div class="legend-color available"></div>
                <span>Disponible</span>
            </div>
            <div class="legend-item">
                <div class="legend-color occupied"></div>
                <span>Ocupado</span>
            </div>
        </div>
    </main>

    <script src="script.js"></script>
</body>
</html>

)rawliteral";
const char STYLES_CSS[] PROGMEM = R"rawliteral(
/* CSS Variables - Paleta de colores oscura */
:root {
  --background: #1e1e1e;
  --foreground: #f2f2f2;
  --card: #2a2a2a;
  --card-border: #3a3a3a;
  --muted-foreground: #a0a0a0;
  --primary: #6366f1;
  --primary-light: #818cf8;
  --accent: #22c55e;
  --accent-dark: #16a34a;
  --destructive: #ef4444;
  --destructive-dark: #dc2626;
  --radius: 12px;
}

* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}

body {
  font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", "Roboto", "Helvetica", "Arial", sans-serif;
  background-color: var(--background);
  color: var(--foreground);
  line-height: 1.6;
  transition: background-color 0.3s ease, color 0.3s ease;
}

body.dark-mode {
  background-color: var(--background);
  color: var(--foreground);
}

.container {
  max-width: 1200px;
  margin: 0 auto;
  padding: 2rem 1rem;
  min-height: 100vh;
}

/* Header */
.header {
  margin-bottom: 3rem;
}

.title {
  font-size: 2.5rem;
  font-weight: 700;
  color: var(--foreground);
  margin-bottom: 0.75rem;
  line-height: 1.2;
}

.subtitle {
  font-size: 1.125rem;
  color: var(--muted-foreground);
}

/* Stats Grid */
.stats-grid {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
  gap: 1.5rem;
  margin-bottom: 3rem;
}

.stat-card {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 1.5rem;
  background-color: var(--card);
  border: 1px solid var(--card-border);
  border-radius: var(--radius);
  transition: all 0.3s ease;
}

.stat-card:hover {
  border-color: var(--primary);
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.3);
}

.stat-content {
  display: flex;
  flex-direction: column;
}

.stat-label {
  font-size: 0.875rem;
  color: var(--muted-foreground);
  margin-bottom: 0.25rem;
}

.stat-value {
  font-size: 1.875rem;
  font-weight: 700;
  color: var(--primary);
}

.stat-value-available {
  color: var(--accent);
}

.stat-value-occupied {
  color: var(--destructive);
}

.stat-icon {
  width: 48px;
  height: 48px;
  border-radius: 8px;
  display: flex;
  align-items: center;
  justify-content: center;
  color: white;
}

.stat-icon-primary {
  background-color: rgba(99, 102, 241, 0.1);
  color: var(--primary);
}

.stat-icon-available {
  background-color: rgba(34, 197, 94, 0.1);
  color: var(--accent);
}

.stat-icon-occupied {
  background-color: rgba(239, 68, 68, 0.1);
  color: var(--destructive);
}

/* Time Display */
.time-display {
  display: flex;
  align-items: center;
  gap: 0.5rem;
  margin-bottom: 1.5rem;
  color: var(--muted-foreground);
  font-size: 0.875rem;
}

.time-display svg {
  width: 16px;
  height: 16px;
}

/* Parking Grid */
.parking-grid {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(200px, 1fr));
  gap: 1.5rem;
  margin-bottom: 3rem;
}

@media (max-width: 768px) {
  .parking-grid {
    grid-template-columns: repeat(auto-fill, minmax(150px, 1fr));
    gap: 1rem;
  }
}

/* Parking Card */
.parking-card {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  padding: 1.5rem;
  background-color: var(--card);
  border: 2px solid var(--card-border);
  border-radius: var(--radius);
  transition: all 0.5s ease;
  cursor: pointer;
  gap: 1rem;
}

.parking-card.available {
  background-color: rgba(34, 197, 94, 0.05);
  border-color: var(--accent);
}

.parking-card.available:hover {
  border-color: var(--accent-dark);
}

.parking-card.occupied {
  background-color: rgba(239, 68, 68, 0.05);
  border-color: var(--destructive);
}

.parking-card.occupied:hover {
  border-color: var(--destructive-dark);
}

.parking-card.changing {
  animation: pulse 0.5s ease-in-out, scaleUp 0.5s ease-in-out;
  box-shadow: 0 0 20px rgba(99, 102, 241, 0.4);
}

/* Keyframes para animaciones */
@keyframes pulse {
  0%,
  100% {
    opacity: 1;
  }
  50% {
    opacity: 0.7;
  }
}

@keyframes scaleUp {
  0% {
    transform: scale(1);
  }
  50% {
    transform: scale(1.05);
  }
  100% {
    transform: scale(1);
  }
}

@keyframes carRotate {
  0% {
    transform: rotate(0deg) scale(1);
  }
  50% {
    transform: rotate(12deg) scale(1.25);
  }
  100% {
    transform: rotate(0deg) scale(1);
  }
}

.parking-icon-container {
  width: 80px;
  height: 80px;
  border-radius: 12px;
  display: flex;
  align-items: center;
  justify-content: center;
  transition: all 0.5s ease;
}

.parking-card.available .parking-icon-container {
  background-color: rgba(34, 197, 94, 0.2);
}

.parking-card.occupied .parking-icon-container {
  background-color: rgba(239, 68, 68, 0.2);
}

.parking-card.changing .parking-icon-container {
  transform: rotate(12deg);
}

.parking-icon {
  width: 40px;
  height: 40px;
  transition: all 0.5s ease;
  color: var(--accent);
}

.parking-card.occupied .parking-icon {
  color: var(--destructive);
}

.parking-card.changing .parking-icon {
  transform: scale(1.25);
  animation: carRotate 0.5s ease-in-out;
}

.parking-card.changing .parking-icon {
  animation: carRotate 0.5s ease-in-out;
}

.parking-id {
  font-size: 1.5rem;
  font-weight: 700;
  color: var(--foreground);
}

.parking-badge {
  display: inline-block;
  padding: 0.5rem 1rem;
  border-radius: 9999px;
  font-size: 0.875rem;
  font-weight: 600;
  transition: all 0.5s ease;
}

.parking-badge.available {
  background-color: var(--accent);
  color: #000;
}

.parking-badge.occupied {
  background-color: var(--destructive);
  color: #fff;
}

.parking-time {
  font-size: 0.75rem;
  color: var(--muted-foreground);
}

/* Legend */
.legend {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  justify-content: center;
  gap: 2rem;
  margin-top: 3rem;
  padding-top: 3rem;
  border-top: 1px solid var(--card-border);
}

.legend-item {
  display: flex;
  align-items: center;
  gap: 0.5rem;
  color: var(--muted-foreground);
  font-size: 0.875rem;
}

.legend-color {
  width: 16px;
  height: 16px;
  border-radius: 4px;
}

.legend-color.available {
  background-color: var(--accent);
}

.legend-color.occupied {
  background-color: var(--destructive);
}

/* Responsive */
@media (max-width: 768px) {
  .container {
    padding: 1rem;
  }

  .title {
    font-size: 1.875rem;
  }

  .subtitle {
    font-size: 1rem;
  }

  .stats-grid {
    grid-template-columns: 1fr;
    gap: 1rem;
    margin-bottom: 2rem;
  }

  .header {
    margin-bottom: 2rem;
  }
}

)rawliteral";
const char SCRIPT_JS[] PROGMEM = R"rawliteral(
// Estado global de los parqueos
const parkingSpots = [
  { id: 1, status: "available", lastUpdate: new Date() },
  { id: 2, status: "occupied", lastUpdate: new Date() },
  { id: 3, status: "available", lastUpdate: new Date() },
  { id: 4, status: "occupied", lastUpdate: new Date() },
  { id: 5, status: "available", lastUpdate: new Date() },
  { id: 6, status: "available", lastUpdate: new Date() },
  { id: 7, status: "occupied", lastUpdate: new Date() },
  { id: 8, status: "available", lastUpdate: new Date() },
]

// SVG para el icono de auto
const carSVG = `
  <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" class="parking-icon">
    <path d="M14 16H9m5 0h.01M9 16h.01M7 2h10a2 2 0 012 2v12a2 2 0 01-2 2H7a2 2 0 01-2-2V4a2 2 0 012-2z"></path>
  </svg>
`

// Función para formatear hora
function formatTime(date) {
  return date.toLocaleTimeString("es-ES")
}

// Función para actualizar la hora actual
function updateCurrentTime() {
  const now = new Date()
  document.getElementById("currentTime").textContent = `Última actualización: ${formatTime(now)}`
}

// Función para contar parqueos disponibles y ocupados
function updateStats() {
  const available = parkingSpots.filter((spot) => spot.status === "available").length
  const occupied = parkingSpots.filter((spot) => spot.status === "occupied").length

  document.getElementById("availableCount").textContent = available
  document.getElementById("occupiedCount").textContent = occupied
}

// Función para renderizar los parqueos
function renderParkingSpots() {
  const grid = document.getElementById("parkingGrid")
  grid.innerHTML = ""

  parkingSpots.forEach((spot) => {
    const card = document.createElement("div")
    card.className = `parking-card ${spot.status} ${spot.isChanging ? "changing" : ""}`

    card.innerHTML = `
      <div class="parking-icon-container">
        ${carSVG}
      </div>
      <div class="parking-id">P-${spot.id}</div>
      <div class="parking-badge ${spot.status}">
        ${spot.status === "available" ? "Disponible" : "Ocupado"}
      </div>
      <div class="parking-time">${formatTime(spot.lastUpdate)}</div>
    `

    grid.appendChild(card)
  })
}

// Función para simular cambios de estado
function simulateStatusChanges() {
  parkingSpots.forEach((spot) => {
    if (Math.random() > 0.95) {
      spot.isChanging = true
      spot.status = spot.status === "available" ? "occupied" : "available"
      spot.lastUpdate = new Date()

      // Remover la clase de cambio después de 600ms
      setTimeout(() => {
        spot.isChanging = false
        renderParkingSpots()
      }, 600)

      renderParkingSpots()
    }
  })
}

// Inicialización
let lastState = [];

// Nueva función: obtiene datos del ESP32 y aplica animación
async function fetchParkingStatus() {
  try {
    const response = await fetch('/status', { cache: 'no-store' });
    if (!response.ok) throw new Error('Error de red');
    const data = await response.json();

    data.parking.forEach((state, i) => {
      const newStatus = state ? "occupied" : "available";
      const prevStatus = parkingSpots[i].status;

      // Detectar cambio de estado
      if (newStatus !== prevStatus) {
        parkingSpots[i].isChanging = true;
        parkingSpots[i].status = newStatus;
        parkingSpots[i].lastUpdate = new Date();

        // Remover clase después de animación
        setTimeout(() => {
          parkingSpots[i].isChanging = false;
          renderParkingSpots();
        }, 600);
      } else {
        parkingSpots[i].status = newStatus;
      }
    });

    renderParkingSpots();
    updateStats();
    updateCurrentTime();
  } catch (err) {
    console.error('Error obteniendo estado:', err);
  }
}

// Inicialización
function init() {
  renderParkingSpots();
  updateStats();
  updateCurrentTime();
  setInterval(fetchParkingStatus, 2000);
}

document.addEventListener("DOMContentLoaded", init);
)rawliteral";

namespace WebUI {
  void begin(WebServer* server, uint8_t* parkingState) {
    parkingPtr = parkingState;

    server->on("/", [server]() {
      server->send_P(200, "text/html", INDEX_HTML);
    });
    server->on("/styles.css", [server]() {
      server->send_P(200, "text/css", STYLES_CSS);
    });
    server->on("/script.js", [server]() {
      server->send_P(200, "application/javascript", SCRIPT_JS);
    });
    server->on("/status", [server]() {
      String json = "{\"parking\":[";
      for (int i = 0; i < 8; ++i) {
        json += String(parkingPtr[i]);
        if (i < 7) json += ",";
      }
      json += "]}";
      server->sendHeader("Access-Control-Allow-Origin", "*");
      server->send(200, "application/json", json);
    });
  }
}

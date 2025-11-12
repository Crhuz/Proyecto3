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
function init() {
  // Renderizar parqueos iniciales
  renderParkingSpots()

  // Actualizar hora cada segundo
  updateCurrentTime()
  setInterval(updateCurrentTime, 1000)

  // Actualizar estadísticas
  updateStats()

  // Simular cambios cada 2 segundos
  setInterval(() => {
    simulateStatusChanges()
    updateStats()
  }, 2000)
}

// Ejecutar cuando el DOM esté listo
document.addEventListener("DOMContentLoaded", init)

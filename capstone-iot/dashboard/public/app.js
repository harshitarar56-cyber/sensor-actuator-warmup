const connection = document.querySelector('#connection');
const readingEl = document.querySelector('#reading');
const meta = document.querySelector('#meta');
const fill = document.querySelector('#meter-fill');
const rows = document.querySelector('#rows');
let readings = [];
let lastReceivedAt = null;

function setStatus(mqtt) {
  connection.textContent = mqtt === 'connected' ? 'Broker connected' : `Broker ${mqtt}`;
  connection.dataset.state = mqtt === 'connected' ? 'good' : 'bad';
}
function render() {
  if (!readings.length) return;
  const item = readings[readings.length - 1];
  readingEl.textContent = String(item.ldr_raw);
  fill.style.width = `${Math.max(0, Math.min(100, item.ldr_raw / 4095 * 100))}%`;
  lastReceivedAt = new Date(item.received_at);
  meta.textContent = `Sequence ${item.seq} · device uptime ${Math.round(item.uptime_ms / 1000)} s · received ${lastReceivedAt.toLocaleTimeString()}`;
  rows.replaceChildren(...readings.slice().reverse().map((entry) => {
    const tr = document.createElement('tr');
    for (const value of [new Date(entry.received_at).toLocaleTimeString(), entry.seq, entry.ldr_raw]) {
      const td = document.createElement('td');
      td.textContent = String(value);
      tr.appendChild(td);
    }
    return tr;
  }));
}
const events = new EventSource('/events');
events.onmessage = (event) => {
  const message = JSON.parse(event.data);
  if (message.type === 'status' || message.type === 'init') setStatus(message.mqtt);
  if (message.type === 'init') {
    readings = message.history || [];
    if (message.latest && readings.length === 0) readings.push(message.latest);
    render();
  }
  if (message.type === 'reading') {
    readings.push(message.reading);
    if (readings.length > 50) readings.shift();
    render();
  }
};
events.onerror = () => { connection.textContent = 'Dashboard reconnecting'; connection.dataset.state = 'bad'; };
setInterval(() => {
  if (!lastReceivedAt) return;
  const age = Math.floor((Date.now() - lastReceivedAt.getTime()) / 1000);
  if (age > 20) {
    meta.textContent = `No new reading for ${age} s · last sequence ${readings[readings.length - 1].seq}`;
    connection.textContent = 'Device stale';
    connection.dataset.state = 'bad';
  }
}, 2000);

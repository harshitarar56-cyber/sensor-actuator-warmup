const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const mqtt = require('mqtt');

const port = Number(process.env.PORT || 8080);
const topic = process.env.MQTT_TOPIC || 'home/sensor/ldr';
const history = [];
const clients = new Set();
let mqttState = 'connecting';
let latest = null;

const client = mqtt.connect(process.env.MQTT_URL || 'mqtt://localhost:1883', {
  username: process.env.MQTT_USER,
  password: process.env.MQTT_PASSWORD,
  reconnectPeriod: 3000,
  connectTimeout: 5000,
  clean: true
});

client.on('connect', () => {
  mqttState = 'connected';
  client.subscribe(topic, { qos: 0 }, (err) => {
    if (err) console.error('MQTT subscribe error:', err.message);
    broadcast({ type: 'status', mqtt: mqttState });
  });
  console.log(`MQTT connected; subscribed to ${topic}`);
});
client.on('reconnect', () => { mqttState = 'reconnecting'; broadcast({ type: 'status', mqtt: mqttState }); });
client.on('offline', () => { mqttState = 'offline'; broadcast({ type: 'status', mqtt: mqttState }); });
client.on('error', (err) => console.error('MQTT error:', err.message));
client.on('message', (receivedTopic, payload) => {
  if (receivedTopic !== topic) return;
  try {
    const parsed = JSON.parse(payload.toString());
    if (!Number.isFinite(parsed.seq) || !Number.isFinite(parsed.uptime_ms) || !Number.isFinite(parsed.ldr_raw)) return;
    const reading = { ...parsed, received_at: new Date().toISOString() };
    latest = reading;
    history.push(reading);
    if (history.length > 50) history.shift();
    broadcast({ type: 'reading', reading });
  } catch (err) {
    console.error('Invalid sensor payload:', err.message);
  }
});

function broadcast(event) {
  const line = `data: ${JSON.stringify(event)}\n\n`;
  for (const response of clients) response.write(line);
}

const publicDir = path.join(__dirname, 'public');
const server = http.createServer((req, res) => {
  if (req.url === '/events') {
    res.writeHead(200, { 'Content-Type': 'text/event-stream', 'Cache-Control': 'no-cache', 'Connection': 'keep-alive' });
    res.write(`data: ${JSON.stringify({ type: 'init', mqtt: mqttState, latest, history })}\n\n`);
    clients.add(res);
    req.on('close', () => clients.delete(res));
    return;
  }
  const pathname = req.url === '/' ? '/index.html' : decodeURIComponent((req.url || '/').split('?')[0]);
  const file = path.join(publicDir, pathname.replace(/^\/+/, ''));
  if (!file.startsWith(publicDir + path.sep)) {
    res.writeHead(403).end('Forbidden');
    return;
  }
  fs.readFile(file, (err, contents) => {
    if (err) { res.writeHead(404).end('Not found'); return; }
    const type = file.endsWith('.html') ? 'text/html; charset=utf-8' : file.endsWith('.css') ? 'text/css; charset=utf-8' : 'text/plain; charset=utf-8';
    res.writeHead(200, { 'Content-Type': type, 'X-Content-Type-Options': 'nosniff' });
    res.end(contents);
  });
});

server.listen(port, '0.0.0.0', () => console.log(`Dashboard listening on ${port}`));
for (const signal of ['SIGINT', 'SIGTERM']) {
  process.on(signal, () => { client.end(true); server.close(() => process.exit(0)); });
}

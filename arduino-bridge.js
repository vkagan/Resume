#!/usr/bin/env node
const { SerialPort } = require("serialport");

const POLL_URL    = "https://aqua-prompt.replit.app/api/poll";
const SENSOR_URL  = "https://aqua-prompt.replit.app/api/sensor";
const POLL_INTERVAL_MS = 100;

const portPath = process.argv[2];
if (!portPath) {
  console.error("Usage: node arduino-bridge.js <serial-port>");
  SerialPort.list().then((ports) => ports.forEach((p) => console.error(" ", p.path)));
  process.exit(1);
}

const serial = new SerialPort({ path: portPath, baudRate: 9600 });

let sessionCookie = "";

serial.on("open", () => {
  console.log(`Connected to Arduino on ${portPath}`);
  console.log(`Polling ${POLL_URL} every ${POLL_INTERVAL_MS}ms...`);
  setInterval(poll, POLL_INTERVAL_MS);
});

serial.on("data", (data) => {
  const msg = data.toString();
  process.stdout.write("[Arduino] " + msg);
  if (msg.includes("SENSOR:EMPTY"))  updateSensorState("empty");
  if (msg.includes("SENSOR:REFILL")) updateSensorState("refill");
});

serial.on("error", (err) => {
  console.error("Serial error:", err.message);
  process.exit(1);
});

async function poll() {
  try {
    const headers = { "Accept": "application/json" };
    if (sessionCookie) headers["Cookie"] = sessionCookie;

    const res = await fetch(POLL_URL, { headers });

    const setCookie = res.headers.get("set-cookie");
    if (setCookie) {
      const match = setCookie.match(/GAESA=[^;]+/);
      if (match) {
        if (!sessionCookie) console.log(`Pinned to backend instance (${match[0].slice(0, 20)}...)`);
        sessionCookie = match[0];
      }
    }

    const { triggered } = await res.json();
    if (triggered) {
      console.log("Trigger received — sending G to Arduino");
      serial.write("G");
    }
  } catch (err) {
    // network hiccup — ignore and retry
  }
}

async function updateSensorState(state) {
  try {
    const headers = { "Content-Type": "application/json" };
    if (sessionCookie) headers["Cookie"] = sessionCookie;
    await fetch(`${SENSOR_URL}/${state}`, { method: "POST", headers });
    console.log(`Sensor state updated: ${state}`);
  } catch (err) {
    // ignore network hiccups
  }
}

const $ = (id) => document.getElementById(id);
const response = $('response');
let mqttClient = null;
let mqttConnected = false;

function show(obj) {
  response.textContent = typeof obj === 'string' ? obj : JSON.stringify(obj, null, 2);
}

function getRequest() {
  try { return JSON.parse($('request').value); }
  catch (e) { throw new Error('Invalid JSON: ' + e.message); }
}

function setRequest(req) { $('request').value = JSON.stringify(req, null, 2); }

function baseReq(uri, payload = {}, context = {}) {
  setRequest({
    uri,
    payload,
    context: Object.assign({ approved: true, dry_run: true, environment: 'mock' }, context),
  });
}

$('httpPreset').addEventListener('change', () => { $('httpEndpoint').value = $('httpPreset').value; });

$('btnStatus').onclick = () => baseReq('stepper://tic-t249/axis/x/query/status', {}, { approved: false, dry_run: true, environment: 'mock' });
$('btnEnable').onclick = () => baseReq('stepper://tic-t249/axis/x/command/enable', {}, { approved: true, dry_run: false, environment: 'real' });
$('btnDryRun').onclick = () => baseReq('stepper://tic-t249/axis/x/command/move-relative', { steps: 100, speed_sps: 200 }, { approved: true, dry_run: true, environment: 'mock' });
$('btnRealMove').onclick = () => baseReq('stepper://tic-t249/axis/x/command/move-relative', { steps: 100, speed_sps: 200 }, { approved: true, dry_run: false, environment: 'real' });
$('btnStop').onclick = () => baseReq('stepper://tic-t249/axis/x/command/stop', {}, { approved: true, dry_run: false, environment: 'real' });

$('btnHttp').onclick = async () => {
  try {
    const req = getRequest();
    const res = await fetch($('httpEndpoint').value, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(req),
    });
    const txt = await res.text();
    try { show(JSON.parse(txt)); } catch { show(txt); }
  } catch (e) {
    show({ ok: false, error: { code: 'http_failed', message: e.message } });
  }
};

function mqttTopics() {
  const base = $('mqttBase').value.replace(/^\/+|\/+$/g, '');
  const id = $('mqttRequestId').value.trim() || ('browser-' + Math.random().toString(16).slice(2));
  return { call: `${base}/call/${id}`, response: `${base}/response/${id}` };
}

async function connectMqtt() {
  if (!window.MiniMqttWs) throw new Error('MiniMqttWs not loaded');
  if (mqttClient && mqttConnected) return mqttClient;
  const topics = mqttTopics();
  const clientId = 'uritic-web-' + Math.random().toString(16).slice(2);
  mqttClient = new MiniMqttWs($('mqttWs').value, { clientId, keepaliveSec: 30 });
  mqttClient.onstate = (s) => { $('mqttStatus').value = `${s}: ${clientId}`; mqttConnected = s === 'connected'; };
  mqttClient.onmessage = (topic, payload) => {
    if (topic !== topics.response) return;
    try { show(JSON.parse(payload)); } catch { show(payload); }
  };
  await mqttClient.connect();
  mqttClient.subscribe(topics.response);
  return mqttClient;
}

$('btnMqttConnect').onclick = async () => {
  try { await connectMqtt(); show({ ok: true, mqtt: 'connected', topics: mqttTopics() }); }
  catch (e) { show({ ok: false, error: { code: 'mqtt_connect_failed', message: e.message } }); }
};

$('btnMqtt').onclick = async () => {
  try {
    const client = await connectMqtt();
    const topics = mqttTopics();
    const req = getRequest();
    client.publish(topics.call, JSON.stringify(req));
    show({ ok: true, published_to: topics.call, awaiting: topics.response, request: req });
  } catch (e) {
    show({ ok: false, error: { code: 'mqtt_publish_failed', message: e.message } });
  }
};

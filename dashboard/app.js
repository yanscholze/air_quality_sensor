'use strict';

const get = (id) => document.getElementById(id);
const intervalMs = 3_000;
const staleAfterMs = 12_000;
const historyMs = 15 * 60_000;
const demo = new URLSearchParams(location.search).get('demo') === '1';
const bands = { baixa: 'Baixa', atencao: 'Atenção', alta: 'Alta', indisponivel: 'Sem leitura' };
const metrics = {
  pm25: { label: 'PM2,5', unit: 'µg/m³', color: '#287355', decimals: 0 },
  pm1: { label: 'PM1,0', unit: 'µg/m³', color: '#376d61', decimals: 0 },
  pm10: { label: 'PM10', unit: 'µg/m³', color: '#637931', decimals: 0 },
  temperatura: { label: 'Temperatura', unit: '°C', color: '#945033', decimals: 1 },
  umidade: { label: 'Umidade', unit: '%', color: '#2c7586', decimals: 1 },
};
const connectionLabels = { pending: 'Conectando', live: 'Conectado', stale: 'Dados sem atualização', offline: 'Sem conexão' };
const deviceFields = ['pms-state', 'dht-state', 'rtc-state', 'sd-state', 'buzzer-state'];
const bandItems = document.querySelectorAll('.band-scale li');
const chart = get('chart');
const context = chart.getContext('2d');
const metricControl = get('chart-metric');
const periodControl = get('chart-window');
const state = { latest: null, series: [], connection: 'pending', gap: false };

const clock = new Intl.DateTimeFormat('pt-BR', { hour: '2-digit', minute: '2-digit', second: '2-digit' });
const shortClock = new Intl.DateTimeFormat('pt-BR', { hour: '2-digit', minute: '2-digit' });
const whole = new Intl.NumberFormat('pt-BR', { maximumFractionDigits: 0 });
const decimal = new Intl.NumberFormat('pt-BR', { minimumFractionDigits: 1, maximumFractionDigits: 1 });
const axisNumber = new Intl.NumberFormat('pt-BR', { maximumFractionDigits: 1 });

function formatMetric(value, metric) {
  return value === null ? '—' : (metric.decimals === 1 ? decimal : whole).format(value);
}

function setText(id, text) {
  const element = get(id);
  if (element.textContent !== text) element.textContent = text;
}

function deviceStatus(id, label, tone = 'neutral') {
  setText(id, label);
  get(id).dataset.tone = tone;
}

function normalize(data) {
  if (!data || !Number.isSafeInteger(data.sequencia) || data.sequencia < 0) {
    throw new Error('Resposta sem sequência válida');
  }

  const sample = {
    sequencia: data.sequencia,
    hora: typeof data.hora === 'string' && /^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}$/.test(data.hora) ? data.hora : null,
    pms: data.pms,
    rtc: data.rtc === true,
    sd: data.sd === true,
    silenciado: data.silenciado === true,
    arrival: performance.now(),
    receivedAt: Date.now(),
  };

  for (const key of Object.keys(metrics)) {
    const value = data[key];
    sample[key] = Number.isFinite(value) ? value : null;
  }

  sample.faixa = sample.pm25 !== null && Object.hasOwn(bands, data.faixa) ? data.faixa : 'indisponivel';
  return sample;
}

function setConnection(connection, message = '') {
  state.connection = connection;
  get('connection').dataset.state = connection;
  setText('connection-label', connectionLabels[connection]);
  setText('connection-message', message);
  get('connection-notice').hidden = message === '';
}

function renderReadings() {
  const sample = state.latest;
  const live = state.connection === 'live';
  const band = live ? sample.faixa : 'indisponivel';
  const bandLabel = live && sample.pms === 'aquecendo' ? 'Aquecendo' : bands[band];
  get('band-status').dataset.band = band;
  setText('band-status', live ? bandLabel : (sample ? 'Última leitura' : 'Aguardando'));

  for (const item of bandItems) {
    if (item.dataset.band === band) item.setAttribute('aria-current', 'true');
    else item.removeAttribute('aria-current');
  }

  for (const [key, metric] of Object.entries(metrics)) {
    setText(`metric-${key}`, formatMetric(sample?.[key] ?? null, metric));
  }

  const download = get('download');
  const canDownload = live && sample.sd;
  download.setAttribute('aria-disabled', String(!canDownload));
  if (canDownload) download.setAttribute('href', '/historico.csv');
  else download.removeAttribute('href');

  if (!sample) {
    setText('update-time', 'Aguardando primeira leitura');
  } else {
    const time = clock.format(sample.receivedAt);
    setText('update-time', live ? `Recebida às ${time}` : `Última leitura às ${time}`);
  }

  if (!live) {
    const unmapped = state.connection === 'pending' ? 'Aguardando' : 'Sem atualização';
    for (const id of deviceFields) deviceStatus(id, unmapped);
    setText('rtc-note', `Hora do registro no RTC: ${sample?.hora?.slice(11) ?? '—'}`);
    return;
  }

  if (sample.pms === 'ok') deviceStatus('pms-state', 'Respondendo', 'ok');
  else if (sample.pms === 'aquecendo') deviceStatus('pms-state', 'Aquecendo', 'warning');
  else deviceStatus('pms-state', 'Sem dados', 'warning');

  const bothClimate = sample.temperatura !== null && sample.umidade !== null;
  const someClimate = sample.temperatura !== null || sample.umidade !== null;
  deviceStatus('dht-state', bothClimate ? 'Respondendo' : (someClimate ? 'Leitura parcial' : 'Sem leitura'), bothClimate ? 'ok' : 'warning');
  deviceStatus('rtc-state', sample.rtc ? 'Hora válida' : 'Sem hora válida', sample.rtc ? 'ok' : 'warning');
  deviceStatus('sd-state', sample.sd ? 'Disponível' : 'Indisponível', sample.sd ? 'ok' : 'warning');
  deviceStatus('buzzer-state', sample.silenciado ? 'Silenciado' : 'Habilitado', sample.silenciado ? 'warning' : 'ok');
  setText('rtc-note', `Hora do registro no RTC: ${sample.rtc && sample.hora ? sample.hora.slice(11) : '—'}`);
}

function trimHistory(now) {
  while (state.series.length && now - state.series[0].arrival > historyMs) state.series.shift();
}

function receive(data) {
  const sample = normalize(data);
  const previous = state.latest;
  if (previous && sample.sequencia === previous.sequencia) {
    if (sample.arrival - previous.arrival >= staleAfterMs || state.gap) {
      state.gap = true;
      setConnection('stale', 'O painel recebe respostas, mas aguarda uma nova leitura.');
    }
    return;
  }

  sample.breakBefore = state.gap || Boolean(previous && (
    sample.sequencia < previous.sequencia || sample.arrival - previous.arrival > intervalMs * 2.5
  ));
  state.latest = sample;
  state.gap = false;
  state.series.push(sample);
  setConnection('live');
}

async function poll() {
  const startedAt = performance.now();
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 2_500);
  try {
    const response = await fetch('/api/leitura', { cache: 'no-store', signal: controller.signal });
    if (!response.ok) throw new Error(`HTTP ${response.status}`);
    receive(await response.json());
  } catch {
    state.gap = true;
    const message = demo ? 'O servidor de demonstração está indisponível. O painel tentará reconectar.' :
      'Confira a conexão com a rede do ESP32. O painel tentará reconectar.';
    setConnection('offline', message);
  } finally {
    clearTimeout(timeout);
    trimHistory(performance.now());
    renderReadings();
    renderHistory();
    setTimeout(poll, Math.max(200, intervalMs - (performance.now() - startedAt)));
  }
}

function chartBounds(values, key) {
  if (key === 'umidade') return [0, 100];
  if (key === 'temperatura') {
    const low = values.length ? Math.floor((Math.min(...values) - 1) / 4) * 4 : 16;
    const high = values.length ? Math.max(low + 4, Math.ceil((Math.max(...values) + 1) / 4) * 4) : 32;
    return [low, high];
  }

  const maximum = Math.max(20, ...values);
  const magnitude = 10 ** Math.floor(Math.log10(maximum / 4));
  const scale = [1, 2, 5, 10].find((step) => step * magnitude >= maximum / 4);
  return [0, scale * magnitude * 4];
}

function chartSegments(samples, key) {
  const segments = [];
  let segment = null;
  for (const sample of samples) {
    if (sample[key] === null || sample.breakBefore) segment = null;
    if (sample[key] === null) continue;
    if (!segment) {
      segment = [];
      segments.push(segment);
    }
    segment.push(sample);
  }
  return segments;
}

function paintChart(samples, values, key, metric, duration, now) {
  const width = chart.clientWidth;
  const height = chart.clientHeight;
  if (!context || width < 80 || height < 50) return;
  const pixelRatio = window.devicePixelRatio || 1;
  const pixelWidth = Math.round(width * pixelRatio);
  const pixelHeight = Math.round(height * pixelRatio);
  if (chart.width !== pixelWidth) chart.width = pixelWidth;
  if (chart.height !== pixelHeight) chart.height = pixelHeight;
  context.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
  context.clearRect(0, 0, width, height);
  context.font = '11px system-ui, sans-serif';
  context.fillStyle = '#50635b';
  context.textBaseline = 'middle';

  const [minimum, maximum] = chartBounds(values, key);
  const left = Math.ceil(Math.max(context.measureText(axisNumber.format(maximum)).width, context.measureText(axisNumber.format(minimum)).width) + 12);
  const right = width - 6;
  const top = 12;
  const bottom = height - 24;
  const x = (time) => left + (right - left) * (1 - (now - time) / duration);
  const y = (value) => bottom - (bottom - top) * (value - minimum) / (maximum - minimum);

  for (let tick = 0; tick <= 4; tick++) {
    const value = minimum + (maximum - minimum) * tick / 4;
    const row = Math.round(y(value)) + 0.5;
    context.beginPath();
    context.moveTo(left, row);
    context.lineTo(right, row);
    context.strokeStyle = tick === 0 ? '#cfdbd2' : '#e4ebe4';
    context.lineWidth = 1;
    context.stroke();
    context.textAlign = 'right';
    context.fillText(axisNumber.format(value), left - 7, row);
  }

  const ticks = width < 400 ? 2 : 4;
  const wallTime = Date.now();
  const timeLabel = duration <= 60_000 ? clock : shortClock;
  for (let tick = 0; tick <= ticks; tick++) {
    const offset = duration * (1 - tick / ticks);
    context.textAlign = tick === 0 ? 'left' : (tick === ticks ? 'right' : 'center');
    context.fillText(timeLabel.format(wallTime - offset), x(now - offset), bottom + 13);
  }

  context.strokeStyle = metric.color;
  context.lineWidth = 2.4;
  context.lineJoin = 'round';
  const fill = context.createLinearGradient(0, top, 0, bottom);
  fill.addColorStop(0, `${metric.color}32`);
  fill.addColorStop(1, `${metric.color}04`);

  for (const segment of chartSegments(samples, key)) {
    const first = segment[0];
    const last = segment[segment.length - 1];
    if (segment.length > 1) {
      context.beginPath();
      context.moveTo(x(first.arrival), y(first[key]));
      for (const sample of segment.slice(1)) context.lineTo(x(sample.arrival), y(sample[key]));
      context.stroke();
      context.lineTo(x(last.arrival), bottom);
      context.lineTo(x(first.arrival), bottom);
      context.closePath();
      context.fillStyle = fill;
      context.fill();
    }

    context.beginPath();
    context.arc(Math.min(x(last.arrival), width - 5), y(last[key]), 3, 0, 2 * Math.PI);
    context.fillStyle = '#fff';
    context.fill();
    context.stroke();
  }
}

function renderRecent(samples, metric, key) {
  setText('recent-metric', `${metric.label} (${metric.unit})`);
  const rows = document.createDocumentFragment();
  for (const sample of samples.slice(-8).reverse()) {
    const row = rows.appendChild(document.createElement('tr'));
    row.insertCell().textContent = clock.format(sample.receivedAt);
    row.insertCell().textContent = formatMetric(sample[key], metric);
  }

  if (!rows.childNodes.length) {
    const cell = rows.appendChild(document.createElement('tr')).insertCell();
    cell.colSpan = 2;
    cell.textContent = 'Nenhuma leitura no período';
  }

  get('recent-rows').replaceChildren(rows);
}

function renderHistory() {
  const key = metricControl.value;
  const metric = metrics[key];
  const now = performance.now();
  const duration = Number(periodControl.value) * 60_000;
  const samples = state.series.filter((sample) => now - sample.arrival <= duration);
  const values = samples.map((sample) => sample[key]).filter((value) => value !== null);
  const empty = get('chart-empty');
  empty.hidden = values.length > 0;
  setText('chart-empty', state.latest ? `Sem leituras recentes de ${metric.label}` : `Aguardando leituras de ${metric.label}`);
  get('chart').setAttribute('aria-label', `Gráfico de ${metric.label}`);
  get('chart-legend').parentElement.style.setProperty('--chart-color', metric.color);
  setText('chart-legend', `${metric.label} · ${metric.unit}`);

  if (values.length) {
    const low = formatMetric(Math.min(...values), metric);
    const high = formatMetric(Math.max(...values), metric);
    const count = values.length === 1 ? '1 leitura' : `${values.length} leituras`;
    setText('chart-summary', `${count} · Mín. ${low} ${metric.unit} · Máx. ${high} ${metric.unit}`);
  } else {
    setText('chart-summary', 'As leituras aparecem conforme chegam ao painel.');
  }

  paintChart(samples, values, key, metric, duration, now);
  renderRecent(samples, metric, key);
}

if (demo) {
  get('demo-notice').hidden = false;
  const download = get('download');
  download.lastChild.textContent = ' Baixar CSV de exemplo';
}

metricControl.addEventListener('change', renderHistory);
periodControl.addEventListener('change', renderHistory);
window.addEventListener('resize', renderHistory);

if (location.protocol === 'file:') {
  setConnection('offline', 'Abra o painel pelo endereço HTTP do ESP32 ou pelo servidor de demonstração.');
  renderReadings();
  renderHistory();
} else {
  renderHistory();
  poll();
}

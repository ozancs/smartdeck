// Studio controls share the existing serial session with the editor.
const studio = (() => {
  const el = id => document.getElementById(id);
  const panel = el('studioPanel');
  let socket, ready = false, recording = false, streaming = false;
  let raw = null, zero = 0, info = [], reading = false, timer;
  let zoom = false, jogBusy = false, queued = 0, requestId = 0;
  const outstanding = new Map();

  async function jog(steps) {
    queued = Math.max(-8, Math.min(8, queued + steps));
    if (jogBusy) return;
    jogBusy = true;
    try {
      while (queued) {
        const batch = queued;
        queued = 0;
        await window.electronAPI.system.jog(batch, zoom);
      }
    } catch (error) { console.warn('Timeline jog:', error); }
    finally { jogBusy = false; }
  }

  function observe(line) {
    if (!panel.open) return;
    if (line.startsWith('KNOB_RAW:')) {
      const value = Number(line.slice(9));
      if (Number.isInteger(value) && value >= 0 && value < 4096) {
        raw = value;
        el('diagInput').textContent = 'Encoder ' + (((raw-zero+4096)%4096)*360/4096).toFixed(1) + '°';
      }
    } else if (/^BTN:\d+:\d+/.test(line)) {
      const [,page,button] = line.split(':');
      el('diagInput').textContent = 'Page ' + (+page+1) + ' · Button ' + (+button+1);
    }
    if (line.includes('=== ESP32 Info')) { info = []; reading = true; }
    else if (reading && /^=+$/.test(line)) { reading = false; clearTimeout(timer); }
    else if (reading && /^(Heap|CPU|Uptime|SD|Page):/.test(line)) {
      info.push(line);
      el('diagInfo').textContent = info.join('\n');
    }
  }

  el('studioBtn').onclick = () => {
    raw = null; zero = 0; reading = false;
    el('diagInput').textContent = '';
    el('diagInfo').textContent = connectedSerialPort ? 'Serial connected' : 'No device connected';
    panel.showModal();
  };
  el('diagZero').onclick = () => {
    if (raw !== null) { zero = raw; el('diagInput').textContent = 'Encoder 0.0°'; }
  };
  el('diagRead').onclick = () => {
    if (!connectedSerialPort) { el('diagInfo').textContent = 'No device connected'; return; }
    el('diagInfo').textContent = 'Waiting for firmware…';
    clearTimeout(timer);
    timer = setTimeout(() => { reading = false; el('diagInfo').textContent = 'Device info timed out'; }, 5000);
    sendSerialCommand('DEV_INFO');
  };

  function led() {
    if (connectedSerialPort) sendKnobSettingsForPage(deviceCurrentPage);
  }
  function ledCommand(command) {
    if (!ready || !(recording || streaming) || !command.startsWith('SET_KNOB:')) return command;
    return 'SET_KNOB:' + (recording ? '230:20:20:' : '24:190:88:') + command.split(':').pop();
  }
  function status(message) {
    el('obsState').textContent = message || ('Recording ' + (recording?'on':'off') + ' · Streaming ' + (streaming?'on':'off'));
    el('obsConnect').textContent = socket ? 'Disconnect' : 'Connect';
    el('obsRecord').disabled = el('obsStream').disabled = !ready;
  }
  function request(type) {
    if (!ready) return;
    const id = String(++requestId);
    outstanding.set(id,type);
    socket.send(JSON.stringify({op:6,d:{requestType:type,requestId:id}}));
  }
  async function hash(value) {
    const digest = await crypto.subtle.digest('SHA-256',new TextEncoder().encode(value));
    return btoa(String.fromCharCode(...new Uint8Array(digest)));
  }
  el('obsConnect').onclick = () => {
    if (socket) { socket.close(); return; }
    if (!el('obsPort').reportValidity() || !el('obsPort').value) return;
    const ws = new WebSocket('ws://127.0.0.1:' + el('obsPort').value);
    socket = ws;
    status('Connecting…');
    ws.onmessage = async ({data}) => {
      try {
        const {op,d} = JSON.parse(data);
        if (op === 0) {
          const identify = {rpcVersion:1,eventSubscriptions:64};
          if (d.authentication) {
            const {salt,challenge} = d.authentication;
            identify.authentication = await hash(await hash(el('obsPassword').value + salt) + challenge);
          }
          if (ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify({op:1,d:identify}));
        } else if (op === 2) {
          ready = true;
          request('GetRecordStatus'); request('GetStreamStatus'); status();
        } else if (op === 5 || op === 7) {
          const type = op === 5 ? d.eventType : outstanding.get(d.requestId);
          if (op === 7) outstanding.delete(d.requestId);
          if (op === 7 && !d.requestStatus.result) { status(d.requestStatus.comment || 'OBS request failed'); return; }
          const active = (d.eventData || d.responseData || {}).outputActive;
          if (typeof active !== 'boolean') return;
          if (['GetRecordStatus','RecordStateChanged'].includes(type)) recording = active;
          if (['GetStreamStatus','StreamStateChanged'].includes(type)) streaming = active;
          status(); led();
        }
      } catch (error) { status(error.message); }
    };
    ws.onclose = event => {
      ready = recording = streaming = false; socket = null; outstanding.clear();
      status(event.code === 4009 ? 'OBS password rejected' : 'Disconnected'); led();
    };
  };
  function obsAction(combo) {
    if (combo === 'TIMELINE_ZOOM') {
      zoom = !zoom;
      showToast(zoom ? 'Dial: timeline zoom' : 'Dial: frame jog', 'info');
      return true;
    }
    const type = {OBS_RECORD:'ToggleRecord', OBS_STREAM:'ToggleStream'}[combo];
    if (typeof type !== 'string') return false;
    if (ready) request(type); else showToast('Connect OBS in Studio first','error');
    return true;
  }
  el('obsRecord').onclick = () => obsAction('OBS_RECORD');
  el('obsStream').onclick = () => obsAction('OBS_STREAM');
  return {observe,jog,obsAction,ledCommand};
})();

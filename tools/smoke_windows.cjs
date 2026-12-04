// Check the packaged renderer and IPC without connecting a device.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawn} = require('node:child_process');
const {setTimeout: delay} = require('node:timers/promises');

async function main() {
  const exe = path.resolve(process.argv[2]);
  const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'smartdeck-smoke-'));
  const child = spawn(exe, ['--remote-debugging-address=127.0.0.1', '--remote-debugging-port=0',
    '--user-data-dir=' + profile], {windowsHide: true, stdio: 'ignore'});
  let socket;
  try {
    let renderer;
    for (let attempt = 0; attempt < 100 && !renderer; attempt++) {
      if (child.exitCode !== null) throw Error('SmartDeck exited with code ' + child.exitCode);
      await delay(250);
      try {
        const port = fs.readFileSync(path.join(profile, 'DevToolsActivePort'), 'utf8').split(/\r?\n/)[0];
        const tabs = await (await fetch('http://127.0.0.1:' + port + '/json/list')).json();
        renderer = tabs.find(tab => tab.url.endsWith('/index.html'));
      } catch { /* Chromium writes the port file during startup. */ }
    }
    assert.ok(renderer, 'The packaged editor did not open');
    socket = new WebSocket(renderer.webSocketDebuggerUrl);
    await new Promise((resolve, reject) => {socket.onopen = resolve; socket.onerror = reject;});
    let requestId = 0;
    function evaluate(expression) {
      const id = ++requestId;
      return new Promise((resolve,reject) => {
        const timeout = setTimeout(() => reject(Error('Renderer evaluation timed out')),20000);
        socket.onmessage = event => {
          const message = JSON.parse(event.data);
          if (message.id !== id) return;
          clearTimeout(timeout);
          if (message.error) reject(Error(message.error.message));
          else if (message.result.exceptionDetails) reject(Error(JSON.stringify(message.result.exceptionDetails)));
          else resolve(message.result.result.value);
        };
        socket.send(JSON.stringify({id,method:'Runtime.evaluate',params:{expression,awaitPromise:true,returnByValue:true}}));
      });
    }
    let ready = false;
    for (let attempt = 0; attempt < 120 && !ready; attempt++) {
      try {
        ready = await evaluate("document.readyState === 'complete' && typeof cfg !== 'undefined' && !!cfg && !!document.querySelector('#grid .btn')");
      } catch (error) {
        if (!/context|navigat/i.test(error.message)) throw error;
      }
      if (!ready) await delay(200);
    }
    assert.ok(ready,'Editor did not finish creating its grid');
    const expression = `(async () => {
      const {app,system} = window.electronAPI;
      const serial = navigator.serial;
      const calls = {list:0, pick:0, open:0, close:0};
      const other = {
        async open() {
          calls.open++;
          this.readable = new ReadableStream();
          this.writable = new WritableStream();
        },
        async close() {
          if (this.readable.locked || this.writable.locked) throw Error('Selected port remains locked');
          calls.close++;
          this.readable = this.writable = null;
        }
      };
      serial.getPorts = async () => { calls.list++; return [other]; };
      serial.requestPort = async () => { calls.pick++; return other; };
      serial.dispatchEvent(new Event('connect'));
      await new Promise(resolve => setTimeout(resolve, 3250));
      if (calls.list || calls.open || calls.pick) throw Error('Background serial scan detected');
      await chooseDeckPort();
      if (connectedSerialPort || calls.list || calls.pick !== 1 || calls.open !== 1 || calls.close !== 1)
        throw Error('Unrecognized serial device not released: ' + JSON.stringify(calls));
      const deck = {
        async open() {
          this.readable = new ReadableStream({start(c){c.enqueue(new TextEncoder().encode('PONG_DECK:Test Deck' + String.fromCharCode(10)));}});
          this.writable = new WritableStream();
        }, close: other.close
      };
      serial.requestPort = async () => deck;
      await chooseDeckPort();
      if (connectedSerialPort !== deck) throw Error('Valid deck not connected');
      const notice = document.getElementById('firmwareNotice');
      const latest = app.getBundledFirmwareVersion();
      if (!latest || notice.hidden || !notice.textContent.includes(latest)) throw Error('Legacy firmware notice missing');
      serial.dispatchEvent(new Event('disconnect'));
      if (connectedSerialPort !== deck) throw Error('Unrelated USB removal disconnected the deck');
      await chooseDeckPort();
      if (connectedSerialPort || deck.readable || !notice.hidden) throw Error('Disconnect did not clear firmware state');
      for (const [version, older] of [['0.1.0',true],[latest,false],['99.10.0',false]]) {
        deck.open = async function() {
          this.readable = new ReadableStream({start(c){
            const encode = text => new TextEncoder().encode(text + String.fromCharCode(13,10));
            c.enqueue(encode('DECK_FW_VERSION:' + version)); c.enqueue(encode('PONG_DECK:Test Deck'));
          }});
          this.writable = new WritableStream();
        };
        await chooseDeckPort();
        if (connectedSerialPort !== deck || notice.hidden === older || (older && !notice.textContent.includes(version)))
          throw Error('Unexpected firmware notice for ' + version);
        await chooseDeckPort();
      }
      if (cfg.pageCount !== 3 || document.querySelectorAll('#grid img.icon-img[src^="data:"]').length !== 6)
        throw Error('Studio icon pages failed to load');
      if (![...document.querySelectorAll('.header-actions button')].every(b => b.querySelector('svg') && b.title && !b.textContent.trim()))
        throw Error('Toolbar icons failed to load');
      const previous = JSON.stringify(cfg.pages);
      document.getElementById('addStudioPages').click();
      if (cfg.pageCount !== 6 || JSON.stringify(cfg.pages.slice(0,3)) !== previous)
        throw Error('Appending studio pages modified existing buttons');
      // Importing a preset must leave both a live layout and its distinct backup intact.
      const keys = [CONFIG_STORAGE_KEY, CONFIG_STORAGE_KEY + '_backup', CONFIG_STORAGE_KEY + '_timestamp'];
      const snapshot = () => JSON.stringify([cfg, currentPage, ...keys.map(key => localStorage.getItem(key))]);
      localStorage.setItem(keys[1], JSON.stringify({pages:[[]], deviceName:'Previous backup'}));
      const beforeImport = snapshot();
      const originalAlert = window.alert;
      let warning = '';
      try {
        window.alert = message => { warning = message; };
        await importSettingsFile(new File([JSON.stringify({meta:{name:'Premiere'}, buttons:[{type:'key',combo:'C'}]})], 'premiere.json'));
        if (!warning.includes('Presets') || snapshot() !== beforeImport) throw Error('Preset import changed the layout or backup');
      } finally { window.alert = originalAlert; }
      await app.scanPlugins();
      await app.scanPlugins();
      const boards = await app.getFirmwareList();
      return {version: await app.getVersion(), ports: Array.isArray(await system.listSerialPorts()),
        models: boards.filter(board => board.folder && board.documentation).map(board => board.id)};
    })()`;
    const result = await evaluate(expression);
    const catalogPath = path.resolve(path.dirname(exe), process.platform === 'darwin' ? '../Resources' : 'resources', 'assets', 'firmware');
    const resources = path.resolve(catalogPath, '..');
    const {execFileSync} = require('node:child_process');
    if (process.platform === 'win32') {
      execFileSync(path.join(resources, 'nircmd.exe'), ['wait', '1'], {timeout: 10000});
    } else if (process.platform === 'darwin') {
      execFileSync('/usr/bin/osascript', ['-e', 'get volume settings'], {timeout: 10000});
      execFileSync(path.join(resources, 'tools', 'esptool'), ['version'], {timeout: 30000});
    }
    const catalog = JSON.parse(fs.readFileSync(path.join(catalogPath, 'boards.json')));
    assert.equal(result.version, require('../desktop/package.json').version);
    assert.equal(result.ports, true);
    assert.deepEqual(result.models, catalog.map(board => board.id));
    for (const board of catalog) {
      for (const file of ['bootloader.bin','partitions.bin','boot_app0.bin','firmware.bin']) {
        assert.ok(fs.statSync(path.join(catalogPath, board.folder, file)).size > 0);
      }
    }
    console.log('Verified packaged editor, repeated plugin scans, COM enumeration and ' + catalog.length + ' firmware profiles.');
  } finally {
    socket?.close();
    child.kill();
  }
}
main().catch(error => {console.error(error); process.exitCode = 1;});


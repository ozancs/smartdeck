const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const {webcrypto} = require('node:crypto');

async function testStudio() {
  const elements = new Map();
  function element(id) {
    if (!elements.has(id)) elements.set(id,{reportValidity: () => true});
    return elements.get(id);
  }
  let socket;
  class Socket {
    static OPEN = 1;
    constructor(url) { this.url = url; this.readyState = 1; this.sent = []; socket = this; }
    send(data) { this.sent.push(JSON.parse(data)); }
    receive(op,d) { return this.onmessage({data:JSON.stringify({op,d})}); }
  }
  const jogs = [];
  const context = {document:{getElementById:element}, WebSocket:Socket, btoa, crypto:webcrypto,
    TextEncoder, window:{electronAPI:{system:{jog:async (...args)=>jogs.push(args)}}},
    console, showToast:()=>{}, connectedSerialPort:null, setTimeout, clearTimeout};
  const studio = vm.runInNewContext(fs.readFileSync(path.join(__dirname,'../desktop/studio.js'),'utf8')+'\nstudio',context);
  element('obsPort').value = '4455';
  element('obsPassword').value = 'test';
  element('obsConnect').onclick();
  await socket.receive(0,{authentication:{salt:'salt',challenge:'nonce'}});
  assert.equal(socket.sent[0].op,1);
  const hash = data => require('node:crypto').createHash('sha256').update(data).digest('base64');
  assert.equal(socket.sent[0].d.authentication,hash(hash('testsalt')+'nonce'));
  await socket.receive(2,{});
  assert.deepEqual(socket.sent.slice(1).map(r=>r.d.requestType),['GetRecordStatus','GetStreamStatus']);
  assert.ok(studio.obsAction('OBS_RECORD'));
  assert.equal(socket.sent.at(-1).d.requestType,'ToggleRecord');
  await socket.receive(5,{eventType:'StreamStateChanged',eventData:{outputActive:true}});
  assert.equal(studio.ledCommand('SET_KNOB:1:2:3:5'),'SET_KNOB:24:190:88:5');
  await socket.receive(5,{eventType:'RecordStateChanged',eventData:{outputActive:true}});
  assert.equal(studio.ledCommand('SET_KNOB:1:2:3:5'),'SET_KNOB:230:20:20:5');
  socket.onclose({code:1000});
  assert.equal(studio.ledCommand('SET_KNOB:1:2:3:5'),'SET_KNOB:1:2:3:5');
  element('studioPanel').open = true;
  studio.observe('KNOB_RAW:2048');
  element('diagZero').onclick();
  studio.observe('KNOB_RAW:3072');
  assert.equal(element('diagInput').textContent,'Encoder 90.0°');
  studio.observe('BTN:0:3');
  assert.equal(element('diagInput').textContent,'Page 1 · Button 4');
  await studio.jog(-10);
  studio.obsAction('TIMELINE_ZOOM');
  await studio.jog(1);
  assert.deepEqual(jogs,[[-8,false],[1,true]]);
}

function testCompositionBridge() {
  const files = new Map();
  const file = key => ({exists:files.has(key),open:()=>true,read:()=>files.get(key),
    write:value=>files.set(key,value),close:()=>{}});
  function Folder() {return {exists:true,fsName:'bridge'};}
  Folder.userData = {fsName:'home'};
  function CompItem() {this.time=0;this.frameDuration=1/25;this.duration=1;}
  const comp = new CompItem(), global = {};
  const context = {Folder,File:file,CompItem,$:{global},app:{scheduleTask:()=>1,project:{activeItem:comp}}};
  const source = fs.readFileSync(path.join(__dirname,'../desktop/integrations/SmartDeck-Jog.jsx'),'utf8');
  vm.runInNewContext(source.replace(/^#target.*$/m,''),context);
  function step(seq,total,age=0) {
    files.set('bridge/dial',['session',seq,total,Date.now()-age].join(' '));
    global.smartDeckJogTick();
    return Math.round(comp.time/comp.frameDuration);
  }
  assert.equal(step(1,1),1);
  assert.equal(step(1,1),1);
  assert.equal(step(2,8),8);
  assert.equal(step(3,-10),0);
  assert.equal(step(4,30),24);
  assert.equal(step(5,25,2000),24);
}
testStudio().then(testCompositionBridge).then(()=>console.log('Studio and AE bridge checks passed')).catch(error=>{console.error(error);process.exitCode=1;});

import {test} from 'node:test';
import assert from 'node:assert/strict';
import {saveToSerial} from '../installer/serial-setup.mjs';
const identity='{"board":"JC8048W550","version":"3.0-moonraker-dev4"}\n';
function device(chunks){
 const state={writes:[],readerReleased:false,writerReleased:false,closed:false};
 const port={open:async options=>state.options=options,close:async()=>state.closed=true,
 readable:{getReader:()=>({read:async()=>chunks.length?{value:new TextEncoder().encode(chunks.shift()),done:false}:{done:true},cancel:async()=>{},releaseLock:()=>state.readerReleased=true})},
 writable:{getWriter:()=>({write:async bytes=>state.writes.push(new TextDecoder().decode(bytes)),releaseLock:()=>state.writerReleased=true})}};
 return {serial:{requestPort:async()=>port},state};
}
test('waits for fragmented acknowledgement and releases the USB port',async()=>{
 const {serial,state}=device([identity,'boot log\n{"ok":tr','ue,"saved":true}\n']);
 await saveToSerial(serial,{op:'configure',ssid:'test',host:'printer.local'});
 assert.equal(JSON.parse(state.writes[1]).host,'printer.local');assert.equal(state.options.baudRate,115200);
 assert.ok(state.readerReleased&&state.writerReleased&&state.closed);
});
test('does not call a successful write a successful save',async()=>{
 const {serial,state}=device([identity,'{"ok":true}\n']);
 await assert.rejects(saveToSerial(serial,{op:'configure'}),/before confirmation/);assert.ok(state.closed);
});
test('reports firmware validation errors and releases the port',async()=>{
 const {serial,state}=device([identity,'{"ok":false,"error":"Invalid connection settings"}\n']);
 await assert.rejects(saveToSerial(serial,{op:'configure'}),/Invalid connection settings/);assert.ok(state.closed);
});

test('does not send credentials when the selected board differs from firmware identity',async()=>{
 const {serial,state}=device([identity]);
 await assert.rejects(saveToSerial(serial,{password:'test'},()=>{},15000,'ESP32-8048S070C'),/select that board/);
 assert.deepEqual(state.writes,['identify\n']);assert.ok(state.closed);
});

import {saveToSerial} from './serial-setup.mjs';
import {parseConfigs} from './config-parser.mjs';
const $=id=>document.getElementById(id);
$('utc-offset').value=-new Date().getTimezoneOffset();
const boards=await fetch('./boards.json').then(r=>r.json());
for(const b of boards){const option=new Option(b.name,b.id);$('board').add(option);}
let selection=0;
async function selectBoard(){
 const token=++selection,b=boards.find(b=>b.id===$('board').value);
 $('board-status').textContent=b.status;$('install').hidden=true;
 $('firmware-status').textContent='Checking firmware availability…';
 if(!b.build){$('firmware-status').textContent='This board is listed for porting; no Klipper firmware is available yet.';return;}
 const path=`./firmware/${encodeURIComponent(b.id)}/manifest.json`;
 try{const r=await fetch(path);if(!r.ok)throw Error();await r.json();if(token!==selection)return;$('install').setAttribute('manifest',path);$('install').hidden=false;$('firmware-status').textContent='Development firmware available. A clean install erases saved settings; back up existing firmware first.';}
 catch{if(token===selection)$('firmware-status').textContent='No compiled firmware is published for this board yet. Installation is disabled.';}
}
$('board').addEventListener('change',selectBoard);selectBoard();
async function importFiles(files){
 try{
 const list=[...files];if(list.some(f=>f.size>2*1024*1024))throw Error('Each configuration file must be under 2 MB.');
 const result=parseConfigs(await Promise.all(list.map(f=>f.text())));
 for(const role of ['chamber','aux','light']){const select=$(role);select.replaceChildren(new Option('Automatic discovery',''));for(const name of result[role])select.add(new Option(name,name));}
 $('import-status').textContent=`Read ${result.objects.length} sections from ${list.length} files. ${result.includes.length?'Include directives found: supply their files too; this parser does not resolve include paths.':''} Select optional role mappings below.`;
 }catch(e){$('import-status').textContent=e.message;}
}
$('configs').addEventListener('change',e=>importFiles(e.target.files));
$('drop').addEventListener('dragover',e=>e.preventDefault());$('drop').addEventListener('drop',e=>{e.preventDefault();importFiles(e.dataTransfer.files);});
$('setup').addEventListener('submit',async e=>{
 e.preventDefault();if(!navigator.serial){$('setup-status').textContent='Web Serial is unavailable. Use desktop Chrome or Edge over HTTPS or localhost.';return;}
 const data=Object.fromEntries(new FormData(e.target));data.op='configure';data.host=data.host.trim();data.port=Number(data.port);data.utcOffsetMinutes=Number(data.utcOffsetMinutes);
 if(/[\s/:]/.test(data.host)){$('setup-status').textContent='Enter only the hostname or IP; put the port in its own field.';return;}
 $('save').disabled=true;
 try{
  await saveToSerial(navigator.serial,data,message=>$('setup-status').textContent=message,15000,$('board').value);
  $('setup-status').textContent='Settings saved on the screen. Check the display for Wi-Fi and Moonraker connection status.';
 }catch(error){$('setup-status').textContent=error.message;}
 finally{$('save').disabled=false;}
});

$('save').disabled=false;

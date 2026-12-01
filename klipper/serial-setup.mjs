export async function saveToSerial(serial,data,onProgress=()=>{},timeoutMs=15000,expectedBoard=""){
 let port,reader,writer,timer,pingTimer,timedOut=false,configured=false;
 try{
  port=await serial.requestPort();await port.open({baudRate:115200});
  writer=port.writable.getWriter();reader=port.readable.getReader();
  timer=setTimeout(()=>{timedOut=true;reader.cancel().catch(()=>{});},timeoutMs);
  const ping=()=>writer.write(new TextEncoder().encode('identify\n')).catch(()=>{});
  await ping();pingTimer=setInterval(ping,1000);
  onProgress('Identifying the connected firmware…');
  let buffer='';const decoder=new TextDecoder();
  for(;;){
   const {value,done}=await reader.read();if(done)break;
   buffer+=decoder.decode(value,{stream:true});let at;
   while((at=buffer.indexOf('\n'))>=0){
    const line=buffer.slice(0,at).trim();buffer=buffer.slice(at+1);let reply;
    try{reply=JSON.parse(line);}catch{continue;}
    if(!configured && typeof reply.board==='string' && typeof reply.version==='string'){
     if(!reply.version.includes('moonraker'))throw Error('Install the Klipper Moonraker firmware first.');
     if(expectedBoard && reply.board!==expectedBoard)throw Error(`Connected firmware is for ${reply.board}; select that board before configuring it.`);
     clearInterval(pingTimer);configured=true;
     await writer.write(new TextEncoder().encode(JSON.stringify(data)+'\n'));
     onProgress('Waiting for the screen to confirm…');continue;
    }
    if(!configured)continue;
    if(reply.ok===false)throw Error(reply.error||'Settings rejected');
    if(reply.ok===true&&reply.saved===true)return;
   }
   if(buffer.length>8192)buffer=buffer.slice(-4096);
  }
  throw Error(timedOut?'No confirmation from the screen. Check that Klipper firmware is installed.':'Connection ended before confirmation.');
 }finally{
  clearTimeout(timer);clearInterval(pingTimer);
  try{reader?.releaseLock();}finally{try{writer?.releaseLock();}finally{if(port?.readable)await port.close();}}
 }
}

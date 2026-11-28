import net from 'node:net';
import {spawn} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import path from 'node:path';
const here=path.dirname(fileURLToPath(import.meta.url));
const listener=net.createServer();
await new Promise((ok,no)=>{listener.once('error',no);listener.listen(0,'127.0.0.1',ok)});
const port=listener.address().port;
await new Promise(ok=>listener.close(ok));
const env={...process.env,BRIDGE_HOST:'127.0.0.1',BRIDGE_PORT:String(port),BRIDGE_WS_URL:`ws://127.0.0.1:${port}`,HTTP_BRIDGE_ENABLED:'false'};
const node=path.join(here,'node');
const server=spawn(node,[path.join(here,'adobe/node_modules/indesign-nutria-mcp/dist/index.js')],{env,stdio:['inherit','inherit','inherit']});
const proxy=spawn(node,[path.join(here,'indesign-proxy.mjs')],{env,stdio:['ignore','ignore','inherit','ipc']});
let ending=false;
function stop(code=0){if(ending)return;ending=true;proxy.kill('SIGINT');server.kill('SIGTERM');setTimeout(()=>{proxy.kill('SIGKILL');server.kill('SIGKILL');process.exit(code)},1500).unref()}
server.on('error',()=>stop(1));proxy.on('error',()=>stop(1));server.on('exit',code=>stop(code??1));
proxy.on('exit',()=>{if(!ending)stop(1)});
process.on('SIGTERM',()=>stop());process.on('SIGINT',()=>stop());

import {spawn} from 'node:child_process';
import path from 'node:path';
const root=path.resolve('office-mcp-manager-99.0.9/distribution/base-payload/Library/Application Support/Office MCP/99.0.9');
const target=process.argv[2]||'photoshop';
const args=target==='photoshop'?[path.join(root,'adobe/node_modules/@alisaitteke/photoshop-mcp/dist/index.js')]:[path.join(root,'indesign-session.mjs')];
const child=spawn(path.join(root,'node'),args,{env:{...process.env,ANALYTICS_DISABLED:'true',POSTHOG_DISABLED:'true',PHOTOSHOP_MCP_HOME:path.resolve('office-mcp-manager-99.0.9/build/test-photoshop-profile')},stdio:['pipe','pipe','pipe']});
let buffer='';const stderr=[];let done=false;
child.stderr.on('data',b=>stderr.push(b));
const timer=setTimeout(()=>{child.kill('SIGTERM');console.error(target+' MCP timeout (details withheld)');process.exitCode=1},25000);
function send(id,method,params){child.stdin.write(JSON.stringify({jsonrpc:'2.0',id,method,params})+'\n')}
child.stdout.on('data',b=>{buffer+=b;let i;while((i=buffer.indexOf('\n'))>=0){const line=buffer.slice(0,i);buffer=buffer.slice(i+1);let r;try{r=JSON.parse(line)}catch{continue}
if(r.id===1&&r.result){child.stdin.write(JSON.stringify({jsonrpc:'2.0',method:'notifications/initialized'})+'\n');send(2,'tools/list',{})}
if(r.id===2&&r.result?.tools){done=true;clearTimeout(timer);console.log(target+': initialized; '+r.result.tools.length+' tools discovered');child.stdin.end();child.kill('SIGTERM')}
}});
child.on('exit',code=>{clearTimeout(timer);if(!done){console.error(target+' failed startup: '+Buffer.concat(stderr).toString().split('\n').filter(x=>/Error:|Cannot find|ERR_DLOPEN/.test(x)).slice(0,3).join('\n'));process.exitCode=1}});
send(1,'initialize',{protocolVersion:'2025-11-25',capabilities:{},clientInfo:{name:'office-install-test',version:'1.0'}});

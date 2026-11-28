import {main} from './adobe/node_modules/indesign-nutria-mcp/bridge-proxy.mjs';
const proxy=main();
process.on('disconnect',()=>{proxy.stop();process.exit(0)});
process.on('SIGTERM',()=>{proxy.stop();process.exit(0)});

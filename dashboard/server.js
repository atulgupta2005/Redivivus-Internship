const express = require("express");
const http = require("http");
const { Server } = require("socket.io");
const cors = require("cors");
const path = require("path");

const app = express();
app.use(cors());
app.use(express.json());

const httpServer = http.createServer(app);
const io = new Server(httpServer);

const NUM_SLOTS = 8;
let state = {
  slots: Array.from({ length: NUM_SLOTS }, (_, i) => ({ id: i+1, occupied: false, carId: null, since: null })),
  gateOpen: false
};

function broadcast(){ io.emit("state", state); }
function findFreeSlot(){ return state.slots.find(s=>!s.occupied) || null; }

function handleEnter(){
  const slot = findFreeSlot();
  if(!slot) return { ok:false, message:"Parking full" };
  slot.occupied = true;
  slot.carId = "CAR-" + Date.now().toString().slice(-6);
  slot.since = new Date().toISOString();
  broadcast();
  return { ok:true, slot };
}

function handleExit(slotId){
  const slot = state.slots.find(s => s.id === Number(slotId));
  if(!slot) return { ok:false, message:"Slot not found" };
  if(!slot.occupied) return { ok:false, message:"Slot already free" };
  slot.occupied = false; slot.carId = null; slot.since = null;
  broadcast();
  return { ok:true, slot };
}

io.on("connection", socket => {
  socket.emit("state", state);

  socket.on("simulateEnter", () => {
    const res = handleEnter();
    socket.emit("actionResult", res);
  });

  socket.on("simulateExit", slotId => {
    const res = handleExit(slotId);
    socket.emit("actionResult", res);
  });

  socket.on("toggleGate", () => {
    state.gateOpen = !state.gateOpen;
    broadcast();
    socket.emit("actionResult", { ok:true, gateOpen: state.gateOpen });
  });
});

app.get("/api/state", (req,res)=>res.json(state));
app.post("/api/enter", (req,res)=>res.json(handleEnter()));
app.post("/api/exit/:id", (req,res)=>res.json(handleExit(req.params.id)));
app.post("/api/gate/open", (req,res)=>{ state.gateOpen = true; broadcast(); res.json({ok:true}); });
app.post("/api/gate/close", (req,res)=>{ state.gateOpen = false; broadcast(); res.json({ok:true}); });

// serve static files from dashboard folder
app.use('/', express.static(path.join(__dirname)));

const PORT = process.env.PORT || 3000;
httpServer.listen(PORT, ()=> console.log(`Smart Parking dashboard running on http://localhost:${PORT}`));

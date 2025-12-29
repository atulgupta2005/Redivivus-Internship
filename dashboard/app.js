const socket = io();

const slotsGrid = document.getElementById("slotsGrid");
const totalSlotsEl = document.getElementById("totalSlots");
const occupiedCountEl = document.getElementById("occupiedCount");
const freeCountEl = document.getElementById("freeCount");
const gateStateEl = document.getElementById("gateState");
const eventsEl = document.getElementById("events");
const enterBtn = document.getElementById("enterBtn");
const exitBtn = document.getElementById("exitBtn");
const exitSlotInput = document.getElementById("exitSlotInput");
const toggleGateBtn = document.getElementById("toggleGate");

let state = null;

function addEvent(text){
  const li = document.createElement("li");
  li.textContent = `${new Date().toLocaleTimeString()} — ${text}`;
  eventsEl.prepend(li);
  while (eventsEl.children.length > 50) eventsEl.removeChild(eventsEl.lastChild);
}

function render(){
  if(!state) return;
  totalSlotsEl.textContent = state.slots.length;
  const occupied = state.slots.filter(s=>s.occupied).length;
  occupiedCountEl.textContent = occupied;
  freeCountEl.textContent = state.slots.length - occupied;
  gateStateEl.textContent = state.gateOpen ? "Open" : "Closed";

  slotsGrid.innerHTML = "";
  state.slots.forEach(s=>{
    const div = document.createElement("div");
    div.className = "slot" + (s.occupied ? " occupied" : "");
    div.innerHTML = `<div class="id">Slot ${s.id}</div><div class="status">${s.occupied ? s.carId : "Free"}</div>`;
    div.onclick = ()=>{
      if(s.occupied){
        if(confirm(`Free slot ${s.id}?`)) socket.emit("simulateExit", s.id);
      } else {
        if(confirm("Simulate a car entering (will fill next free slot)?")) socket.emit("simulateEnter");
      }
    };
    slotsGrid.appendChild(div);
  });
}

socket.on("state", newState => { state = newState; render(); });
socket.on("actionResult", res => { if(res.ok) addEvent("Action succeeded" + (res.slot ? ` — slot ${res.slot.id}` : "")); else addEvent("Action failed — " + (res.message || "unknown")); });

enterBtn.addEventListener("click", ()=> socket.emit("simulateEnter"));
exitBtn.addEventListener("click", ()=> {
  const id = Number(exitSlotInput.value);
  if(!id) return alert("Enter a valid slot number");
  socket.emit("simulateExit", id);
});
toggleGateBtn.addEventListener("click", ()=> socket.emit("toggleGate"));

fetch("/api/state").then(r=>r.json()).then(s=>{ state = s; render(); }).catch(()=>{});

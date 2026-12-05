const $ = (id) => document.getElementById(id);
let latest = null;
let socket = null;
let reconnectTimer = null;
const api = async (path, options={}) => {
  const response = await fetch(path, {headers:{"Content-Type":"application/json",...(options.headers||{})},...options});
  const body = await response.json().catch(()=>({detail:"Unexpected server response"}));
  if (!response.ok) throw new Error(body.detail || "Request failed");
  return body;
};
function toast(message, error=false) {
  const node=document.createElement("div"); node.className="toast"+(error?" error":""); node.textContent=message;
  $("toast-region").append(node); setTimeout(()=>node.remove(),4200);
}
function make(tag, className, text) {
  const node=document.createElement(tag); if(className) node.className=className; if(text!==undefined) node.textContent=text; return node;
}
function pill(value) {
  const cls = value==="OPERATIONAL"||value==="DELIVERED"||value==="CLOSED" ? "green-pill" :
    value==="FAULTED"||value==="EXCEPTION"||value==="CRITICAL" ? "red-pill" :
    value==="INVESTIGATING"||value==="HIGH"||value==="STOPPED" ? "amber-pill" :
    value==="RESOLVED"||value==="IN_TRANSIT" ? "blue-pill" : "";
  return make("span","pill "+cls,value||"UNKNOWN");
}
function render(state) {
  latest=state;
  const pallets=state.pallets||[], equipment=state.equipment||[], incidents=state.incidents||[];
  const moving=pallets.filter(p=>p.status==="IN_TRANSIT").length;
  const operational=equipment.filter(e=>e.status==="OPERATIONAL").length;
  const open=incidents.filter(i=>i.status==="OPEN"||i.status==="INVESTIGATING").length;
  const critical=incidents.filter(i=>i.severity==="CRITICAL"&&(i.status==="OPEN"||i.status==="INVESTIGATING")).length;
  $("metric-pallets").textContent=pallets.length;
  $("metric-moving").textContent=moving;
  $("metric-equipment").textContent=operational+"/"+equipment.length;
  $("metric-equipment-foot").textContent=(equipment.length-operational)+" assets need attention";
  $("metric-incidents").textContent=open;
  $("metric-critical").textContent=critical?critical+" critical require attention":"No critical incidents";
  $("metric-events").textContent=state.events_processed??0;
  $("metric-pending").textContent=(state.events_pending??0)+" events pending";
  $("nav-open-count").textContent=open;
  $("equipment-count").textContent=equipment.length+" assets";
  $("pallet-count").textContent=pallets.length+" records";
  $("incident-count").textContent=incidents.length+" records";
  $("last-updated").textContent="Updated "+new Date().toLocaleTimeString();
  renderEquipment(equipment); renderPallets(pallets); renderIncidents(incidents);
}
function renderEquipment(items) {
  const root=$("equipment-list"); root.replaceChildren();
  if(!items.length){root.append(make("div","empty-state","No equipment telemetry available."));return;}
  items.forEach(item=>{
    const card=make("div","equipment-card"), top=make("div","equipment-top");
    top.append(make("span","equipment-id",item.id),make("span","status-label status-"+String(item.status).toLowerCase(),item.status));
    const used=Number(item.occupancy)||0, cap=Number(item.capacity)||0, pct=cap?Math.min(100,Math.round(used/cap*100)):0;
    const row=make("div","capacity-row");row.append(make("span","","CAPACITY UTILIZATION"),make("span","mono",used+" / "+cap));
    const track=make("div","capacity-track"),fill=make("div","capacity-fill"+(item.status==="FAULTED"?" fault":pct>=75?" high":""));
    fill.style.width=pct+"%";track.append(fill);card.append(top,row,track);root.append(card);
  });
}
function renderPallets(items) {
  const root=$("pallet-table");root.replaceChildren();
  if(!items.length){const tr=make("tr");const td=make("td","empty-cell","No pallets registered.");td.colSpan=5;tr.append(td);root.append(tr);return;}
  items.forEach(p=>{
    const tr=make("tr");
    const id=make("td","id-cell",p.id), status=make("td"), station=make("td","mono",p.current_station||"—"),
      conveyor=make("td","mono",p.active_conveyor||"—"), dest=make("td","mono",p.destination||"—");
    status.append(pill(p.status));tr.append(id,status,station,conveyor,dest);root.append(tr);
  });
}
function renderIncidents(items) {
  const root=$("incident-table");root.replaceChildren();
  const filter=$("incident-filter").value;
  const visible=items.filter(i=>filter==="ALL"||i.status===filter);
  if(!visible.length){const tr=make("tr");const td=make("td","empty-cell","No incidents match this filter.");td.colSpan=6;tr.append(td);root.append(tr);return;}
  visible.slice().reverse().forEach(i=>{
    const tr=make("tr"), id=make("td","id-cell",i.id), desc=make("td", "",i.title||i.description),
      asset=make("td","mono",i.asset_id), severity=make("td"), status=make("td"), action=make("td");
    severity.append(pill(i.severity));status.append(pill(i.status));
    if(i.status!=="CLOSED"){
      const button=make("button","row-action",i.status==="OPEN"?"Investigate":i.status==="INVESTIGATING"?"Resolve":"Close");
      button.type="button";button.addEventListener("click",()=>openIncidentAction(i));action.append(button);
    } else action.append(make("span","subtle","Complete"));
    tr.append(id,desc,asset,severity,status,action);root.append(tr);
  });
}
$("incident-filter").addEventListener("change",()=>{if(latest)renderIncidents(latest.incidents||[]);});
async function refresh() {
  try { const state=await api("/api/v1/snapshot");render(state);setEngine(true); }
  catch(error){setEngine(false);toast(error.message,true);}
}
function setEngine(online) {
  $("engine-status").textContent=online?(latest?.database_status==="CONNECTED"?"Connected · Oracle":"Connected · Memory"):"Engine unavailable";
  $("live-label").textContent=online?"LIVE":"OFFLINE";
  const dot=document.querySelector(".engine-heading .pulse-dot");
  dot.className="pulse-dot "+(online?"online":"offline");
  document.querySelector(".live-indicator .pulse-dot").className="pulse-dot "+(online?"online":"offline");
}
function connectSocket() {
  if(socket && (socket.readyState===WebSocket.OPEN||socket.readyState===WebSocket.CONNECTING))return;
  const scheme=location.protocol==="https:"?"wss":"ws";
  socket=new WebSocket(scheme+"://"+location.host+"/ws");
  socket.onopen=()=>setEngine(true);
  socket.onmessage=(event)=>{
    const message=JSON.parse(event.data);
    if(message.type==="snapshot"){render(message.data);setEngine(true);}
    else if(message.type==="error"){setEngine(false);}
  };
  socket.onclose=()=>{setEngine(false);clearTimeout(reconnectTimer);reconnectTimer=setTimeout(connectSocket,2500);};
  socket.onerror=()=>socket.close();
}
$("refresh-btn").addEventListener("click",refresh);
$("tick-btn").addEventListener("click",async()=>{
  const button=$("tick-btn");button.disabled=true;
  try{const result=await api("/api/v1/simulation/tick",{method:"POST"});render(result.snapshot);toast(result.advanced?"Simulation advanced one step":"No pallet movement available");}
  catch(error){toast(error.message,true);}finally{button.disabled=false;}
});
$("fault-form").addEventListener("submit",async(event)=>{
  event.preventDefault();const button=event.submitter;button.disabled=true;
  const payload={kind:$("fault-kind").value,asset_id:$("fault-asset").value.trim(),severity:$("fault-severity").value,description:$("fault-description").value.trim()};
  try{const result=await api("/api/v1/faults",{method:"POST",body:JSON.stringify(payload)});render(result.snapshot);toast("Fault accepted by simulation engine");}
  catch(error){toast(error.message,true);}finally{button.disabled=false;}
});
function dialogField(label,id,placeholder) {
  const wrap=make("label","dialog-field",label);const input=make("textarea");input.id=id;input.placeholder=placeholder;input.required=true;wrap.append(input);return wrap;
}
function openIncidentAction(incident) {
  const dialog=$("incident-dialog"),fields=$("dialog-fields");fields.replaceChildren();
  $("dialog-incident-id").textContent=incident.id+" · "+incident.asset_id;
  let endpoint="",payload={};
  if(incident.status==="OPEN"){
    $("dialog-title").textContent="Start investigation";
    fields.append(dialogField("ACTOR","actor-field","e.g. Operations analyst"),dialogField("INVESTIGATION NOTE","note-field","Describe the initial investigation"));
    endpoint="investigate";
  } else if(incident.status==="INVESTIGATING"){
    $("dialog-title").textContent="Resolve incident";
    fields.append(dialogField("ACTOR","actor-field","e.g. Operations analyst"),dialogField("ROOT CAUSE","cause-field","What caused the failure?"),dialogField("RESOLUTION","resolution-field","What was done to resolve it?"));
    endpoint="resolve";
  } else {
    $("dialog-title").textContent="Close incident";
    fields.append(dialogField("ACTOR","actor-field","e.g. Operations analyst"),dialogField("VERIFICATION NOTE","note-field","How was the resolution verified?"));
    endpoint="close";
  }
  const form=$("incident-action-form");
  form.onsubmit=async(event)=>{
    event.preventDefault();const button=$("dialog-submit");button.disabled=true;
    const value=id=>$(id).value.trim();
    if(endpoint==="investigate")payload={actor:value("actor-field"),note:value("note-field")};
    if(endpoint==="resolve")payload={actor:value("actor-field"),root_cause:value("cause-field"),resolution:value("resolution-field")};
    if(endpoint==="close")payload={actor:value("actor-field"),verification_note:value("note-field")};
    try{const result=await api("/api/v1/incidents/"+encodeURIComponent(incident.id)+"/"+endpoint,{method:"POST",body:JSON.stringify(payload)});dialog.close();if(result.snapshot)render(result.snapshot);else await refresh();toast("Incident "+endpoint+"d successfully");}
    catch(error){toast(error.message,true);}finally{button.disabled=false;}
  };
  dialog.showModal();
}
refresh();connectSocket();

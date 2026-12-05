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

let historyRuns = [];
let selectedHistoryRun = null;
let selectedHistoryIncident = null;
async function loadHistory() {
  const button=$("history-refresh");button.disabled=true;
  $("history-run-list").replaceChildren(make("div","empty-state","Loading run history from Oracle…"));
  try {
    const result=await api("/api/v1/history/runs");
    historyRuns=result.runs||[];
    $("history-run-count").textContent=historyRuns.length+" runs";
    renderHistoryRuns();
    if(!historyRuns.length){
      $("history-run-list").replaceChildren(make("div","empty-state","No historical runs were found."));
      clearHistoryDetails("No archived runs available.");
    } else if(selectedHistoryRun && historyRuns.some(run=>run.run_id===selectedHistoryRun)){
      await selectHistoryRun(selectedHistoryRun);
    } else {
      await selectHistoryRun(historyRuns[0].run_id);
    }
  } catch(error) {
    $("history-run-list").replaceChildren(make("div","empty-state","Unable to load history: "+error.message));
    toast("History retrieval failed: "+error.message,true);
  } finally {button.disabled=false;}
}
function clearHistoryDetails(message) {
  selectedHistoryRun=null;selectedHistoryIncident=null;
  $("history-selected-run").textContent="NO RUN SELECTED";
  $("history-run-meta").textContent="—";
  for(const id of ["history-incident-list","history-snapshot-list","history-audit-list"]){
    $(id).replaceChildren(make("div","empty-state",message));
  }
  $("history-audit-title").textContent="INVESTIGATION & RESOLUTION HISTORY";
}
function renderHistoryRuns() {
  const root=$("history-run-list");root.replaceChildren();
  historyRuns.forEach(run=>{
    const button=make("button","history-run"+(run.run_id===selectedHistoryRun?" selected":""));
    button.type="button";
    const top=make("span","history-run-top");
    top.append(make("strong","mono",run.run_id),pill(run.status));
    const stats=make("span","history-run-stats",
      new Date(run.started_at).toLocaleString()+" · "+run.snapshot_count+" snapshots · "+run.incident_count+" incidents");
    button.append(top,stats);
    button.addEventListener("click",()=>selectHistoryRun(run.run_id));
    root.append(button);
  });
}
async function selectHistoryRun(runId) {
  selectedHistoryRun=runId;selectedHistoryIncident=null;renderHistoryRuns();
  $("history-selected-run").textContent=runId;
  const run=historyRuns.find(item=>item.run_id===runId);
  $("history-run-meta").textContent=run?run.status+" · Started "+new Date(run.started_at).toLocaleString():"";
  $("history-incident-list").replaceChildren(make("div","empty-state","Loading incidents…"));
  $("history-snapshot-list").replaceChildren(make("div","empty-state","Loading snapshots…"));
  $("history-audit-list").replaceChildren(make("div","empty-state","Select an incident to view its audit trail."));
  try {
    const [incidentResult,snapshotResult]=await Promise.all([
      api("/api/v1/history/runs/"+encodeURIComponent(runId)+"/incidents"),
      api("/api/v1/history/runs/"+encodeURIComponent(runId)+"/snapshots")
    ]);
    if(selectedHistoryRun!==runId)return;
    renderHistoryIncidents(incidentResult.incidents||[]);
    renderHistorySnapshots(snapshotResult.snapshots||[]);
  } catch(error) {
    $("history-incident-list").replaceChildren(make("div","empty-state","Unable to retrieve run records: "+error.message));
    $("history-snapshot-list").replaceChildren(make("div","empty-state","Unable to retrieve snapshots."));
    toast("Unable to load run "+runId+": "+error.message,true);
  }
}
function renderHistoryIncidents(items) {
  const root=$("history-incident-list");root.replaceChildren();
  if(!items.length){root.append(make("div","empty-state","No incidents recorded for this run."));return;}
  items.forEach(incident=>{
    const button=make("button","history-incident"+(selectedHistoryIncident===incident.incident_id?" selected":""));
    button.type="button";
    const head=make("span","history-incident-head");
    head.append(make("strong","mono",incident.incident_id),pill(incident.severity),pill(incident.status));
    button.append(head,make("span","history-incident-title",incident.title||incident.description||"Incident"));
    button.addEventListener("click",()=>selectHistoryIncident(incident));
    root.append(button);
  });
}
function renderHistorySnapshots(items) {
  const root=$("history-snapshot-list");root.replaceChildren();
  if(!items.length){root.append(make("div","empty-state","No snapshots recorded for this run."));return;}
  items.forEach(snapshot=>{
    const wrap=make("div","history-snapshot-wrap");
    const button=make("button","history-snapshot-button");
    button.type="button";
    button.append(make("strong","mono","#"+snapshot.snapshot_id),
      make("span","history-snapshot-time",new Date(snapshot.captured_at).toLocaleString()),
      make("span","subtle",Number(snapshot.events_processed).toLocaleString()+" events · "+
        (snapshot.equipment||[]).length+" equipment · "+(snapshot.pallets||[]).length+" pallets"),
      make("span","history-snapshot-expand","View captured state"));
    const detail=make("div","history-snapshot-state hidden");
    button.addEventListener("click",()=>{
      detail.classList.toggle("hidden");
      button.querySelector(".history-snapshot-expand").textContent=detail.classList.contains("hidden")?"View captured state":"Hide captured state";
    });
    const equipment=make("div","history-state-group");
    equipment.append(make("strong","history-state-heading","EQUIPMENT"));
    if(!(snapshot.equipment||[]).length)equipment.append(make("div","empty-state","No equipment in this snapshot."));
    (snapshot.equipment||[]).forEach(item=>{
      const line=make("div","history-state-line");
      line.append(make("strong","mono",item.id),pill(item.status),
        make("span","subtle","Occupancy "+item.occupancy+" / "+item.capacity));
      equipment.append(line);
    });
    const pallets=make("div","history-state-group");
    pallets.append(make("strong","history-state-heading","PALLETS"));
    if(!(snapshot.pallets||[]).length)pallets.append(make("div","empty-state","No pallets in this snapshot."));
    (snapshot.pallets||[]).forEach(item=>{
      const line=make("div","history-state-line history-pallet-line");
      line.append(make("strong","mono",item.id),pill(item.status),
        make("span","subtle",(item.current_station||"—")+" → "+(item.destination||"—")),
        make("span","subtle","Conveyor "+(item.active_conveyor||"—")));
      if(item.exception_reason)line.append(make("span","history-exception","Exception: "+item.exception_reason));
      pallets.append(line);
    });
    detail.append(equipment,pallets);
    wrap.append(button,detail);root.append(wrap);
  });
}
async function selectHistoryIncident(incident) {
  const runId=selectedHistoryRun;
  selectedHistoryIncident=incident.incident_id;
  renderHistoryIncidentsForSelection();
  $("history-audit-title").textContent="AUDIT · "+incident.incident_id;
  $("history-audit-list").replaceChildren(make("div","empty-state","Loading investigation history…"));
  try {
    const [detailResult,auditResult]=await Promise.all([
      api("/api/v1/history/runs/"+encodeURIComponent(runId)+"/incidents/"+encodeURIComponent(incident.incident_id)),
      api("/api/v1/history/runs/"+encodeURIComponent(runId)+"/audit?incident_id="+encodeURIComponent(incident.incident_id))
    ]);
    if(selectedHistoryRun!==runId||selectedHistoryIncident!==incident.incident_id)return;
    const detail=(detailResult.incidents||[])[0]||incident;
    renderHistoryIncidentDetail(detail,auditResult.audit||[]);
  } catch(error) {
    $("history-audit-list").replaceChildren(make("div","empty-state","Unable to load incident history: "+error.message));
  }
}
function renderHistoryIncidentsForSelection() {
  const root=$("history-incident-list");
  root.querySelectorAll(".history-incident").forEach(node=>node.classList.remove("selected"));
  const buttons=[...root.querySelectorAll(".history-incident")];
  const index=buttons.findIndex(node=>node.querySelector(".mono")?.textContent===selectedHistoryIncident);
  if(index>=0)buttons[index].classList.add("selected");
}
function renderHistoryIncidentDetail(incident,audit) {
  const root=$("history-audit-list");root.replaceChildren();
  const summary=make("div","history-incident-summary");
  summary.append(make("div","history-detail-title",incident.title||incident.description||"Incident"),
    make("div","history-detail-description",incident.description||""),
    make("div","history-detail-meta","Asset "+(incident.asset_id||"—")+" · Created "+new Date(incident.created_at).toLocaleString()));
  if(incident.root_cause)summary.append(make("div","history-resolution-field","ROOT CAUSE · "+incident.root_cause));
  if(incident.resolution)summary.append(make("div","history-resolution-field","RESOLUTION · "+incident.resolution));
  root.append(summary);
  if(!audit.length){root.append(make("div","empty-state","No investigation or resolution audit entries recorded."));return;}
  const timeline=make("div","history-timeline");
  audit.forEach(entry=>{
    const item=make("div","history-timeline-item");
    item.append(make("span","history-timeline-time",new Date(entry.occurred_at).toLocaleString()),
      make("strong","history-timeline-action",entry.action),
      make("span","history-timeline-actor","by "+entry.actor),
      make("p","history-timeline-detail",entry.detail));
    timeline.append(item);
  });
  root.append(timeline);
}
$("history-refresh").addEventListener("click",loadHistory);

refresh();connectSocket();

// Fleet operations are submitted to the native C engine; no local simulated team state.
window.RGFleet = {
  selected: 0, saving: false,
  edit(t) {
    this.selected = t ? t.id : 0;
    $('fmHeading').textContent = t ? `Edit ${t.label}` : 'Add rescue team';
    $('fmSave').textContent = t ? 'Save changes' : 'Add team';
    $('fmType').value = t ? t.type : 0;
    $('fmNode').value = t ? t.node : Math.floor(Math.random() * (RG.hello?.graph.nodes_kept || 1));
    $('fmAvail').value = t && t.status === 4 ? 0 : 1;
    $('fmFeedback').textContent = ''; this.render(RG.snap);
  },
  render(s) {
    const teams = s?.teams || [], active = s && s.state !== 'finished';
    const free = teams.filter(t=>t.status===0).length, off=teams.filter(t=>t.status===4).length;
    $('fmTotal').textContent=teams.length; $('fmFree').textContent=free; $('fmOff').textContent=off; $('fmBusy').textContent=teams.length-free-off;
    $('fmNotice').textContent = active ? 'Live fleet · changes are applied by the C engine and may immediately dispatch a team to a waiting incident.' : 'Start a new simulation to manage its fleet.';
    const n=RG.hello?.graph.nodes_kept || 0; $('fmNode').max=Math.max(0,n-1); $('fmRange').textContent=n ? `Valid road node indices: 0–${n-1}` : 'Road graph not loaded';
    const chosen=teams.find(t=>t.id===this.selected), locked=this.selected && (!chosen || ![0,4].includes(chosen.status));
    const disabled=!active || !n || this.saving || locked || (!this.selected && teams.length>=32);
    for(const id of ['fmType','fmNode','fmRandom','fmAvail','fmSave']) $(id).disabled=!!disabled;
    $('fmNew').disabled=!active || teams.length>=32 || this.saving;
    const f=$('fmFilter').value;
    $('fmTable').innerHTML='<tr><th>Unit</th><th>Type</th><th>Status</th><th>Road node</th><th>Action</th></tr>'+teams.filter(t=>f===''||+f===t.type).map(t=>`<tr><td><b>${t.label}</b></td><td>${TYPE_ICON[t.type]} ${t.type_name}</td><td><span class="fleet-status fs-${t.status}">${t.status_name}</span></td><td>${t.node}</td><td><button data-team="${t.id}" ${!active||![0,4].includes(t.status)||this.saving?'disabled':''}>Edit</button></td></tr>`).join('');
  }
};
$('fmNew').onclick=()=>RGFleet.edit(null);
$('fmRandom').onclick=()=>{$('fmNode').value=Math.floor(Math.random()*(RG.hello?.graph.nodes_kept||1));};
$('fmFilter').onchange=()=>RGFleet.render(RG.snap);
$('fmTable').onclick=e=>{const id=+e.target.dataset.team;if(id) RGFleet.edit(RG.snap.teams.find(t=>t.id===id));};
$('fmForm').onsubmit=async e=>{e.preventDefault(); if(RGFleet.saving)return; RGFleet.saving=true; RGFleet.render(RG.snap); const j=await api('team',{id:RGFleet.selected,type:+$('fmType').value,node:+$('fmNode').value,available:+$('fmAvail').value}); RGFleet.saving=false; if(j.ok){RGFleet.edit(null);$('fmFeedback').textContent=`Team #${j.id} saved by the C engine.`;}else $('fmFeedback').textContent=j.error||'Update failed'; RGFleet.render(RG.snap);};

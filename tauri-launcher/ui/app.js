const {invoke}=window.__TAURI__.core;
const open=(options)=>invoke('plugin:dialog|open',{options});
const folder=document.getElementById('folder'), message=document.getElementById('message');
const buttons=[...document.querySelectorAll('button')];
document.getElementById('browse').addEventListener('click',async()=>{try{const selected=await open({directory:true,multiple:false,title:'انتخاب پوشه VODKA'});if(selected)folder.value=selected;}catch(e){message.textContent=String(e)}});
for(const op of ['offline','online','status','remove'])document.getElementById(op).addEventListener('click',async()=>{
 if(op==='remove'&&!confirm('مود حذف شود؟ پیش‌نیازهای مشترک باقی می‌مانند.'))return;
 buttons.forEach(b=>b.disabled=true);message.textContent='در حال انجام عملیات…';
 try{message.textContent=await invoke('run_operation',{operation:op,folder:folder.value});}catch(e){message.textContent='خطا: '+String(e)}finally{buttons.forEach(b=>b.disabled=false)}
});

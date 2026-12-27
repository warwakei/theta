import {sha256} from './lib/sha2.js'
const $=s=>document.querySelector(s)
document.querySelectorAll('[data-img]').forEach(button=>button.onclick=()=>{
  document.querySelectorAll('[data-img]').forEach(b=>b.setAttribute('aria-pressed',String(b===button)))
  $('#screen').src=button.dataset.img+'.png'
  $('#screen').alt=button.textContent
  $('#caption').textContent=button.dataset.img==='settings'?'GNOME Settings checks for updates and asks before installing them. The signed GitHub Releases channel is included with installed GNOME systems. Choose Later to skip an update.':'Open Theta Terminal with Ctrl + Alt + T, browse files in Nautilus, and keep your favorite apps on the compact dock. Choose browsers, JDKs and developer tools during installation.'
})
$('#copy').onclick=async()=>{try{await navigator.clipboard.writeText($('#digest').textContent);$('#copy').textContent='Copied'}catch{$('#copy').textContent='Select the checksum to copy it'}}
$('#file').onchange=async e=>{
 const input=e.target,file=input.files[0],result=$('#result')
 if(!file)return
 input.disabled=true
 try{
 const hash=sha256.create(),chunk=4194304
 for(let i=0;i<file.size;i+=chunk){
   hash.update(new Uint8Array(await file.slice(i,i+chunk).arrayBuffer()))
   result.textContent='Checking · '+Math.floor(100*i/file.size)+'%'
 }
 const actual=Array.from(hash.digest(),x=>x.toString(16).padStart(2,'0')).join('')
 result.textContent=actual===$('#digest').textContent?'Checksum matches ✓':'Checksum mismatch. Do not install this image.'
 }catch{result.textContent='Could not read the file.'}
 finally{input.disabled=false;input.value=''}
}

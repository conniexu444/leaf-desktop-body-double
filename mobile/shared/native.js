// Only packaged code runs here. Network credentials live outside the page.
window.leafApp=(()=>{
  const callbacks=new Map()
  let seq=0
  window.leafResult=(id,encoded)=>{
    const cb=callbacks.get(id)
    if(!cb)return
    callbacks.delete(id)
    try{cb(JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(encoded),c=>c.charCodeAt(0)))))}
    catch{cb({status:500})}
  }
  function call(method,args={}){
    const id=++seq
    return new Promise(resolve=>{
      const timeout=setTimeout(()=>{
        callbacks.delete(id)
        resolve({status:503})
      },method==='scan'?180000:14000)
      callbacks.set(id,result=>{clearTimeout(timeout);resolve(result)})
      const payload=JSON.stringify({id,method,...args})
      if(window.webkit?.messageHandlers?.leaf)window.webkit.messageHandlers.leaf.postMessage(payload)
      else window.LeafDevice.post(payload)
    })
  }
  return {call,renderer:Uint8Array.from(atob('WASM_BASE64'),c=>c.charCodeAt(0))}
})()
window.leafBack=()=>{
  const sheet=document.querySelector('dialog')
  if(sheet.open){sheet.close();return}
  if(data?.board.page){act('page',0);return}
  window.leafApp.call('background')
}

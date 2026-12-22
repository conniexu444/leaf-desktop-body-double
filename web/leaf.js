'use strict'
const $=selector=>document.querySelector(selector)
const $$=selector=>Array.from(document.querySelectorAll(selector))
const sheet=$('#sheet'), panel=$('#panel'), toast=$('#toast')
const app=window.leafApp
const fragment=location.hash.slice(1)
const local=['localhost','127.0.0.1','[::1]'].includes(location.hostname)
const storage=app?null:location.hostname==='192.168.4.1'?sessionStorage:localStorage
let token=app?'native':storage.getItem('leaf-key')||''
if(/^[a-f0-9]{32}$/i.test(fragment))token=fragment
if(fragment)history.replaceState({},'',location.pathname)
let last=performance.now(), data=null, tab='', duration=25*60, toastTimeout, pending=false, lost=false, serial=0, received=0
let preview=0, previewStart=0
const now=()=>performance.now()
const age=()=>now()-last
const pad=n=>String(n).padStart(2,'0')
const parts=seconds=>[Math.floor(seconds/3600),Math.floor(seconds/60)%60,seconds%60].map(pad)
const clock=seconds=>parts(seconds).slice(seconds<3600?1:0).join(':')
const activities=['','Work','Gym','Study','Meal','Coffee','Walk','Yoga','Sleep','Cook','Art']
const remaining=()=>Math.max(0,(data?.board.left||0)-(data?.board.phase===1?age()+(data.board.lag||0):0))
const live=()=>!!data?.board.connected&&!lost

function message(text){
  clearTimeout(toastTimeout)
  ;(sheet.open?$('.sheet-content'):document.body).append(toast)
  toast.textContent=text
  toast.hidden=false
  toastTimeout=setTimeout(()=>toast.hidden=true,3200)
}
function show(which,title,icon,content){
  tab=which
  $('#title').innerHTML=pixel(icon)+title
  panel.innerHTML=content
  toast.hidden=true
  if(!sheet.open)sheet.showModal()
  sheet.scrollTop=0
  $('#close').focus({preventScroll:true})
}
$('#close').onclick=()=>sheet.close()
sheet.addEventListener('close',()=>{tab='';toast.hidden=true;document.body.append(toast)})
sheet.addEventListener('click',e=>{if(e.target===sheet)sheet.close()})

async function api(path,body){
  if(app){
    const {status,result}=await app.call('api',{path,body})
    if(status===401){await unpair();throw Error('Pair with Leaf again.')}
    if(status!==200)throw Error(status===503?'Leaf is offline. Check Wi-Fi and USB.':'Try again.')
    return result
  }
  const options={headers:{'Authorization':'Bearer '+token},signal:AbortSignal.timeout(6500)}
  if(body){
    options.method='POST'
    options.headers['Content-Type']='application/json'
    options.body=JSON.stringify(body)
  }
  const res=await fetch('/api/'+path,options)
  if(res.status===401){
    token=''
    storage.removeItem('leaf-key')
    data=null
    throw Error('Pair with Leaf again.')
  }
  if(!res.ok)throw Error(res.status===503?'Connect Leaf to the Mac.':'Leaf couldn’t do that. Try again.')
  return res.json()
}
function update(result,id){
  if(received>id)return
  received=id
  const previous=data?.board
  data=result
  if(!data.direct)directArea=null
  lost=false
  last=now()
  $('#device').classList.toggle('off',!live())
  $('#status').textContent=live()?(data.direct?'Direct':'Paired'):'USB offline'
  $('#notice').hidden=live()
  $('#notice').textContent=live()?'':'Connect Leaf to the Mac with a USB data cable.'
  const nap=data.board.action===4
  $('#nap span').textContent=nap?'Wake':'Nap'
  $('#nap i').innerHTML=pixel(nap?'sun':'moon')
  $$('nav button').forEach(btn=>btn.classList.toggle('active',live()&&Number(btn.dataset.action)===data.board.action))
  const cal=data.calendar
  const doing=activities[data.board.activity]
  $('#calendarInfo').textContent=doing?'Leaf · '+doing:cal.following?'Following my day':
    cal.enabled?cal.lead+' min before events':cal.count>0?'Reconnect on the Mac':'Schedule & reminders'
  $('#calendar').classList.toggle('live',!!(cal.enabled||cal.following))
  $('#pet').setAttribute('aria-label',['Pet Leaf','Start or pause timer','Switch clock half'][data.board.page]||'Pet Leaf')
  if(tab==='timer' && previous?.phase!==data.board.phase)timer()
  if(tab==='calendar' && !data.direct && (cal.permission!==panel.dataset.permission || (panel.dataset.wait==='true'&&!cal.requesting)))calendar()
  labels()
}
async function act(action,value,extra={}){
  if(pending)return false
  if(!token){if(!app)pairHelp();return false}
  pending=true
  try {
    const id=++serial
    update(await api('action',{action,value,...extra}),id)
    return true
  }catch(error){message(error.message);return false}
  finally {pending=false}
}
async function poll(){
  if(document.hidden||pending||pairingNow)return
  if(!token){if(!app)pairHelp(false);return}
  try {
    const id=++serial
    update(await api('state'),id)
    if(!app)storage.setItem('leaf-key',token)
  }catch{
    directArea=null
    lost=true
    if(!token){if(!app)pairHelp(false);return}
    $('#device').classList.add('off')
    $('#status').textContent='Offline'
    $('#notice').hidden=false
    $('#notice').textContent='Keep Leaf Desk open and use the same Wi-Fi as the Mac.'
  }
}

function labels(){
  routineLabels()
  const sky=data?.sky
  const seconds=sky?(sky.sec+age()/1000)%86400:43200
  const hours=Math.floor(seconds/3600)
  $('#time').textContent=sky?(hours%12||12)+':'+pad(Math.floor(seconds/60)%60)+(hours<12?' AM':' PM'):''
  const weatherVisible=sky&&sky.temp!==-999
  $('#conditions b').textContent=weatherVisible?(sky.fresh?'':'~')+sky.temp+'°':''
  const icon=sky?.weather>=4?'rainy':sky?.weather>=1?'cloud':
    Math.abs(seconds/60-sky?.rise)<25?'sunrise':Math.abs(seconds/60-sky?.set)<25?'sunset':
    (seconds/60<sky?.rise||seconds/60>sky?.set)?'moon':'sun'
  const weatherIcon=$('#conditions i')
  if(weatherIcon.dataset.name!==icon){
    weatherIcon.innerHTML=pixel(icon)
    weatherIcon.dataset.name=icon
  }
  $('#conditions').hidden=!weatherVisible
  $('#conditions').setAttribute('aria-label',weatherVisible?sky.temp+' degrees Fahrenheit':'')
  $('#location').hidden=!sky
  $('#pet').classList.toggle('dark',!!sky&&(seconds/60<sky.rise-15||seconds/60>sky.set-38||sky.weather===6))
  const phase=live()?data.board.phase:0
  const left=clock(Math.ceil(remaining()/1000))
  $('#timer').classList.toggle('live',!!phase)
  $('#timerInfo').textContent=phase===3?'Time’s up':phase===2?left+' · Paused':phase===1?left+' left':'Set a countdown'
  if(tab==='timer'&&$('.readout')){
    $('.readout').textContent=phase===3?'Time’s up':left
    $('progress').value=remaining()/Math.max(1,data.board.total)
  }
}

async function animate(){
  const canvas=$('canvas'),ctx=canvas.getContext('2d',{alpha:false})
  const loaded=app?await WebAssembly.instantiate(app.renderer):await WebAssembly.instantiateStreaming(fetch('/leaf.wasm'))
  const {draw,memory,slot}=loaded.instance.exports
  const image=ctx.createImageData(360,240),rgba=new Uint32Array(image.data.buffer)
  const lut=new Uint32Array(65536)
  for(let v=0;v<65536;v++){
    const r=(v>>11)*255/31|0,g=(v>>5&63)*255/63|0,b=(v&31)*255/31|0
    lut[v]=0xff000000|(b<<16)|(g<<8)|r
  }
  function paint(context,x=0) {
    const buf=new Uint16Array(memory.buffer,ptr,rgba.length)
    for(let i=0;i<buf.length;i++)rgba[i]=lut[buf[i]]
    context.putImageData(image,x,0)
  }
  let prior=0,slide=0,dial=0,activity=0,amount=0,ptr
  const reduced=matchMedia('(prefers-reduced-motion: reduce)')
  function frame(timestamp){
    requestAnimationFrame(frame)
    if(timestamp-prior<(reduced.matches?220:32))return
    const dt=Math.min(100,timestamp-prior)
    prior=timestamp
    const board=data?.board,sky=data?.sky
    const elapsed=age(),offset=elapsed+(board?.lag||0)
    const t=(live()?board.ms+offset:timestamp)%3600000/1000
    const elapsedSeconds=elapsed/1000
    const localSeconds=sky?(sky.sec+elapsedSeconds)%86400:43200
    const minute=localSeconds/60
    const phase=board?.phase||0
    slide=Math.min(1,Math.max(0,slide+(board?.page===1?1:-1)*dt/800))
    dial=Math.min(1,Math.max(0,dial+(board?.page===2?1:-1)*dt/550))
    const ranges=data?.slots||[]
    if(dial)ranges.forEach(([start,end],i)=>slot(i,start,end))
    const seconds=phase?Math.ceil(remaining()/1000):(board?.preset||1500)
    let action=live()?board.action:preview
    if(action===6&&board.age+offset>=60000||action===7&&board.age+offset>=90000)action=0
    const since=(live()?board.age+offset:timestamp-previewStart)/1000
    if(since>3.7)preview=0
    const target=live()&&!board.thirsty&&!board.sign&&!board.page&&!action?(board.activity||0):0
    if(!amount)activity=target
    amount=Math.min(1,Math.max(0,amount+((activity&&activity===target)?dt/520:-dt/320)))
    ptr=draw(t,minute,sky?.rise||425,sky?.set||1000,sky?.weather||0,sky?.wind||0,
      action,since,phase,phase?remaining()/Math.max(1,board?.total||0):1,slide*slide*(3-2*slide),
      seconds,dial*dial*(3-2*dial),board?.half??-1,ranges.length,board?.thirsty?1:0,board?.flowers||0,
      sky?.epoch?sky.epoch+elapsedSeconds+86400*(sky.east||0):0,localSeconds,activity,amount*amount*(3-2*amount))
    paint(ctx)
    const sample=tab==='calendar'&&$('#try-scenes[open] canvas')
    if(sample){
      ptr=draw(timestamp/1000,minute,sky?.rise||425,sky?.set||1000,sky?.weather||0,sky?.wind||0,
        0,0,0,1,0,0,0,-1,0,0,0,(sky?.epoch||0)+86400*(sky?.east||0),localSeconds,Number($('#pose').value),1)
      paint(sample.getContext('2d',{alpha:false}),-60)
    }
  }
  requestAnimationFrame(frame)
}

async function play(kind){
  if(data?.board.thirsty)return message('Tap the question when you’ve had a drink.')
  if(app&&!token){previewStart=now();preview=1;return}
  if(!live()){
    previewStart=now();preview=kind
    if(!token&&!app)pairHelp()
    else message('Leaf is offline.')
    return
  }
  await act('act',kind===4&&data.board.action===4?0:kind)
}
let startPoint=null, suppressClick=0
const scene=$('#pet')
scene.addEventListener('pointerdown',e=>{
  startPoint=[e.clientX,e.clientY]
  scene.setPointerCapture(e.pointerId)
})
scene.addEventListener('pointercancel',()=>startPoint=null)
scene.addEventListener('pointerup',e=>{
  if(!startPoint)return
  const dx=e.clientX-startPoint[0],dy=e.clientY-startPoint[1]
  startPoint=null
  if(app&&!token)return
  if(Math.abs(dx)>36 && Math.abs(dx)>Math.abs(dy)){
    suppressClick=now()+350
    act('swipe',Math.sign(dx))
  }
})
scene.onclick=e=>{
  if(now()<suppressClick)return
  if(data?.board.action===9)return act('endBreak')
  if(data?.board.thirsty){
    const r=scene.getBoundingClientRect()
    const x=(e.clientX-r.left)*360/r.width-60,y=(e.clientY-r.top)*240/r.height
    if(e.detail===0||x>=33&&x<=207&&y>=39&&y<=110)return act('drink')
    return message('Tap the question when you’ve had a drink.')
  }
  if(data?.board.action===6||data?.board.action===7)return act('act',0)
  if(data?.board.page===2){
    const r=scene.getBoundingClientRect()
    const x=Math.round((e.clientX-r.left)*360/r.width-60)
    const y=Math.round((e.clientY-r.top)*240/r.height)
    if(data.direct||x<0||x>=240||y<0||y>=240)act('half')
    else act('point',x,{y})
  }
  else if(data?.board.page===1)act('tap')
  else play(1)
}
scene.onkeydown=e=>{
  if(e.key==='ArrowRight'||e.key==='ArrowLeft'){
    e.preventDefault()
    act('swipe',e.key==='ArrowLeft'?-1:1)
  }
}
$$('nav button').forEach(btn=>btn.onclick=()=>play(Number(btn.dataset.action)))

function timer(){
  if(!token)return pairHelp()
  const phase=data?.board.phase||0
  if(phase){
    show('timer','Timer','timer','<div class="readout"></div><progress aria-label="Time left" max="1"></progress>'+
      '<div class="flex"><button class="secondary" id="stop">'+(phase===3?'Done':'Stop')+'</button>'+
      (phase===3?'':'<button class="primary" id="toggle">'+(phase===1?'Pause':'Resume')+'</button>')+'</div>')
    labels()
    $('#stop').onclick=async()=>{if(await act('stop'))sheet.close()}
    if($('#toggle'))$('#toggle').onclick=()=>act(phase===1?'pause':'resume')
    return
  }
  const fields=['Hours','Minutes','Seconds'].map((label,i)=>
    '<label><input inputmode="numeric" maxlength="2" value="'+parts(duration)[i]+'">'+label+'</label>').join('<b>:</b>')
  show('timer','Timer','timer','<div class="digits">'+fields+'</div><div class="chips">'+
    [5,15,25,45].map(m=>'<button data-min="'+m+'">'+m+' min</button>').join('')+'</div><button class="primary" id="start">Start timer</button>')
  const inputs=$$('.digits input')
  function validate(){
    const [h,m,s]=inputs.map(el=>Number(el.value))
    const total=h*3600+m*60+s
    const good=m<60&&s<60&&total>0&&total<=86400
    $('#start').disabled=!good
    $('#start').textContent=good?'Start timer':total===0?'Set a duration':m>=60||s>=60?'Use 00 to 59 for min and sec':'Up to 24 hours'
    if(good)duration=total
    $$('.chips button').forEach(b=>b.classList.toggle('selected',total===Number(b.dataset.min)*60))
  }
  for(const input of inputs){
    input.onfocus=()=>input.select()
    input.oninput=()=>{input.value=input.value.replace(/\D/g,'');validate()}
    input.onblur=()=>{input.value=pad(Number(input.value))}
  }
  $$('.chips button').forEach(b=>b.onclick=()=>{
    inputs.forEach((field,i)=>field.value=parts(Number(b.dataset.min)*60)[i])
    validate()
  })
  $('#start').onclick=async()=>{if(await act('start',duration))sheet.close()}
  validate()
}
$('#timer').onclick=timer

function activityGallery(){
  return '<details id="try-scenes"><summary>Preview activities</summary>'+
    '<div class="scene-list"><canvas width="240" height="240" aria-hidden="true"></canvas>'+
    '<div><select aria-label="Activity" id="pose">'+activities.map((name,i)=>i?'<option value="'+i+'">'+name+'</option>':'').join('')+
    '</select><p id="tag"></p><button class="secondary" id="try">Try on Leaf</button></div></div>'+
    '<small>Use the tag in a timed event to pick a scene. A preview lasts 12 seconds.</small></details>'
}
function setupGallery(){
  const pose=$('#pose')
  pose.onchange=()=>{$('#tag').textContent='#'+activities[Number(pose.value)].toLowerCase()}
  pose.onchange()
  $('#try').onclick=async()=>{
    const board=data?.board
    if(board?.thirsty)return message('The water question is waiting.')
    if(board?.sign||board?.action||board?.phase===3||board?.page)return message('Return Leaf to the garden first.')
    const value=Number(pose.value)
    if(await act('try',value)){
      // Stay here so an unsaved calendar selection is never lost.
      message(activities[value]+' · 12 seconds')
      setTimeout(poll,700)
    }
  }
}
async function calendar(){
  if(!token)return pairHelp()
  if(data?.direct){
    show('calendar','Apple Calendar','calendar','<p>For calendar syncing, plug Leaf into the Mac and open Leaf Desk.</p><button class="primary" id="schedule">Show clock</button>'+activityGallery())
    setupGallery()
    $('#schedule').onclick=async()=>{if(await act('page',2))sheet.close()}
    return
  }
  const title='Apple Calendar'
  const cal=data?.calendar
  if(!cal)return message('Waiting for Leaf Desk.')
  let view=''
  if(cal.permission==='allowed'){
    view='<div class="follow"><label for="follow">Follow my day</label>'+
    '<select id="follow" disabled><option value="off">Off</option><option value="selected">Use checked calendars</option></select>'+
    '<small>In the garden, Leaf follows timed events like Work, Lunch, Gym and Study. Only checked calendars send alerts.</small></div>'+
    '<div><h3>Meeting alerts</h3><div id="choices"><p>Loading calendars…</p></div></div>'+
    '<label class="setting">Remind me<select id="lead">'+[1,5,10,15,30].map(n=>'<option value="'+n+'" '+(n===cal.lead?'selected':'')+'>'+n+' min before</option>').join('')+'</select></label>'+
    '<button class="primary" id="save" disabled>Save</button>'
  }else if(cal.permission==='denied'){
    view='<p>Allow Leaf Desk in Mac System Settings → Privacy &amp; Security → Calendars, then come back here.</p>'
  }else if(cal.requesting){
    view='<p>Approve Calendar access on your Mac to choose calendars.</p>'
  }else{
    view='<p>Show event titles and start times on Leaf. Choose calendars after approving access on your Mac.</p>'+
      '<button class="primary" id="connect">Connect Apple Calendar</button>'
  }
  show('calendar',title,'calendar',view+activityGallery()+'<div class="flex"><button class="secondary" id="schedule">Show clock</button><button class="text" id="sample">Preview alert</button></div>')
  setupGallery()
  panel.dataset.permission=cal.permission
  panel.dataset.wait=String(cal.requesting)
  $('#schedule').onclick=async()=>{if(await act('page',2))sheet.close()}
  $('#sample').onclick=async()=>{if(await act('test'))message('Sample sent to Leaf')}
  if($('#connect'))$('#connect').onclick=async()=>{if(await act('authorize'))calendar()}
  if(cal.permission!=='allowed')return
  try{
    const details=await api('calendars')
    if(tab!=='calendar'||!$('#choices'))return
    const choices=details.choices||[]
    const list=$('#choices')
    list.textContent=''
    const selection=()=>$$('#choices input:checked').map(el=>el.value)
    const follow=$('#follow')
    const changed=()=>{
      $('#save').textContent=selection().length||follow.value!=='off'?'Save calendar':cal.enabled||cal.following?'Turn off':'Done'
      $('#lead').disabled=!selection().length
    }
    follow.onchange=changed
    for(const choice of choices){
      const label=document.createElement('label'),input=document.createElement('input')
      follow.add(new Option(choice.name,choice.id))
      label.className='check'
      input.type='checkbox'
      input.value=choice.id
      input.checked=choice.chosen
      input.onchange=changed
      label.append(input,document.createTextNode(choice.name))
      list.append(label)
    }
    if(!choices.length)list.textContent='Add a calendar in Calendar on your Mac.'
    follow.value=details.activityCalendar||'off'
    if(!follow.value)follow.value='off'
    follow.disabled=!choices.length
    changed()
    $('#save').disabled=false
    $('#save').onclick=async()=>{
      const ids=selection()
      if(follow.value==='selected'&&!ids.length)return message('Choose a calendar to follow.')
      if(await act('subscribe',Number($('#lead').value),{ids,activityCalendar:follow.value})){
        sheet.close()
        setTimeout(()=>message(ids.length||follow.value!=='off'?'Calendar saved':'Calendar off'),80)
      }
    }
  }catch(e){message(e.message)}
}
$('#calendar').onclick=calendar

function pairHelp(open=true){
  $('#status').textContent='Pair Leaf'
  $('#device').classList.add('off')
  $('#notice').hidden=false
  $('#notice').textContent='Press and hold Leaf, then scan the code with your camera.'
  if(open)show('pair','Pair Leaf','sprout','<p>Connect your phone to the same Wi-Fi as the Mac. Hold Leaf’s screen for two seconds, then scan the code with your camera.</p><p>Keep Leaf Desk open on the Mac.</p>')
}
async function pair(){
  show('pair','Pair a phone','sprout','<p>Scan in the Leaf app or with your phone camera on the same Wi-Fi as this Mac.</p><div id="code"></div><button class="secondary" id="copy-key">Copy pairing link</button>')
  try{
    const result=await api('pairing')
    if(!$('#code'))return
    const img=new Image()
    img.alt='Pairing QR code'
    img.src=result.qr
    img.className='qr'
    $('#code').append(img)
    $('#copy-key').onclick=async()=>{
      try{
        if(!result.link)throw Error()
        await navigator.clipboard.writeText(result.link)
        message('Private link copied')
      }catch{message('Use the QR code to pair.')}
    }
  }catch{
    if($('#code'))$('#code').textContent='Connect this Mac to Wi-Fi, then try again.'
  }
}
function device(){
  if(!token)return pairHelp()
  if(app&&(!data||lost))return reconnect()
  if(!data)return message('Waiting for the Mac.')
  const sky=data.sky
  const weather=['Clear','Partly cloudy','Cloudy','Fog','Rain','Snow','Thunderstorms'][sky.weather]
  const solar=(icon,minutes)=>{
    const hour=Math.floor(minutes/60)
    return '<span><i>'+pixel(icon)+'</i><span><small>'+(icon==='sunrise'?'Sunrise':'Sunset')+'</small>'+
      (hour%12||12)+':'+pad(minutes%60)+(hour<12?' AM':' PM')+'</span></span>'
  }
  show('device','Leaf','sprout',
    (local?'<button class="primary" id="pair">Pair a phone</button>':'')+
    '<label class="setting">Brightness<input type="range" min="5" max="100" id="light" value="'+data.brightness+'"></label>'+
    '<label class="setting">Rotation<select id="rotation">'+[0,90,180,270].map((a,i)=>'<option value="'+i+'" '+(i===data.rotation?'selected':'')+'>'+a+'°</option>').join('')+'</select></label>'+
    '<div><h3>Local sky</h3><p>'+(sky.temp===-999?'Daylight preview':weather+' · '+sky.temp+'°F'+(sky.fresh?'':' · Cached'))+
    '</p>'+(sky.estimated||sky.temp===-999?'<small>Using sample daylight hours.</small>':
      '<div class="solar">'+solar('sunrise',sky.rise)+solar('sunset',sky.set)+'</div>')+
    '<small>Weather by '+(app?'Open-Meteo':'<a href="https://open-meteo.com/" target="_blank" rel="noreferrer">Open-Meteo</a>')+'</small></div>'+
    (local||data.direct?'<button class="secondary" id="weather-area">Weather area</button>':'')+
    '<p>Swipe either way for the timer. Swipe again for the clock. Tap to start, pause or switch between AM and PM. Hold Leaf to pair.</p>')
  if($('#weather-area'))$('#weather-area').onclick=weatherSettings
  if(app)addForget()
  if($('#pair'))$('#pair').onclick=pair
  $('#light').onchange=e=>act('light',Number(e.target.value))
  $('#rotation').onchange=e=>act('rotation',Number(e.target.value))
}
$('#device').onclick=device

// The phone holds its optional weather area only for this direct session.
let directArea=null
function weatherSettings(){
  const direct=data.direct
  const enabled=direct?directArea!==null:!!data.sky.configured
  show('weather','Weather area','sun',
    '<p>Optional. Choose a nearby town in your time zone. Use decimal degrees, with a minus sign for south or west.</p>'+
    '<div class="area"><label>Latitude<input type="text" autocomplete="off" id="latitude"></label>'+
    '<label>Longitude<input type="text" autocomplete="off" id="longitude"></label></div>'+
    '<p>Leaf rounds to one decimal place and sends the area to Open-Meteo. '+
    (direct?'Used for this session only.':'Saved on this Mac until you turn weather off.')+'</p>'+
    '<button class="primary" id="weather-enable">Use weather</button>'+
    (enabled?'<button class="secondary" id="weather-clear">Turn off weather</button>':'')+
    '<button class="text" id="weather-back">Back</button>')
  $('#weather-back').onclick=device
  async function apply(area){
    if(direct){
      directArea=area.length?area:null
      await syncPhone(true)
    }else if(!await act('weatherArea',0,{area}))return
    if(tab==='weather'){
      device()
      message(area.length?'Area saved. Reopen settings to check the forecast.':'Weather off')
    }
  }
  $('#weather-enable').onclick=()=>{
    const coords=['latitude','longitude'].map(id=>$('#'+id).value.trim().replace(',','.'))
    if(coords.some((v,i)=>!/^[-+]?\d{1,3}(\.\d+)?$/.test(v)||Math.abs(Number(v))>(i?180:90))){
      message('Use latitude from -90 to 90 and longitude from -180 to 180.')
      return
    }
    apply(coords.map(v=>Math.round(Number(v)*10)))
  }
  if($('#weather-clear'))$('#weather-clear').onclick=()=>apply([])
}

function localTime(){
  const d=new Date()
  return {epoch:Math.floor(d.getTime()/1000),sec:d.getHours()*3600+d.getMinutes()*60+d.getSeconds(),
          east:d.getTimezoneOffset()<0?1:0}
}
async function syncPhone(reset=false){
  if(!data?.direct||document.hidden)return
  const area=directArea
  const preview={rise:360,set:1080,weather:0,wind:0,temp:-999}
  await act('sync',0,{...localTime(),...(!area||reset?preview:{})})
  if(!area||area!==directArea)return
  try{
    const url='https://api.open-meteo.com/v1/forecast?latitude='+area[0]/10+'&longitude='+area[1]/10+
      '&current=temperature_2m,weather_code,wind_speed_10m&daily=sunrise,sunset&timezone=auto&temperature_unit=fahrenheit&wind_speed_unit=mph&forecast_days=2'
    const res=await fetch(url,{signal:AbortSignal.timeout(8000),referrerPolicy:'no-referrer',cache:'no-store',credentials:'omit'})
    if(!res.ok)return
    const {daily,current}=await res.json()
    if(area!==directArea||!data?.direct)return
    const code=current.weather_code
    const weather=code>=95?6:[71,73,75,77,85,86].includes(code)?5:code>=51?4:code>=45?3:code===3?2:code>0?1:0
    const minutes=iso=>Number(iso.slice(-5,-3))*60+Number(iso.slice(-2))
    await act('sync',0,{...localTime(),rise:minutes(daily.sunrise[0]),set:minutes(daily.sunset[0]),
       weather,wind:Math.round(current.wind_speed_10m),temp:Math.round(current.temperature_2m)})
  }catch{}
}
function clockHour(hour) {
  return String(hour%12||12)+(hour%24<12?' AM':' PM')
}
const intervals=[0,15,30,45,60,90,120]
function reminderSettings(rest){
  if(!live())return message('Connect Leaf first.')
  if(rest && data.board.breaks==null)return message('Update Leaf to use break reminders.')
  const pref=rest?data.board.breaks:(data.board.water??600920)
  const period=Math.floor(pref/10000),start=Math.floor(pref/100)%100,end=pref%100
  const hours=(name,first,last,selected)=>{
    const options=Array.from({length:last-first+1},(_,i)=>i+first)
    return '<select id="'+name+'">'+options.map(h=>'<option value="'+h+'" '+(h===selected?'selected':'')+'>'+clockHour(h)+'</option>').join('')+'</select>'
  }
  const options=intervals.map(n=>'<option value="'+n+'" '+(period===n?'selected':'')+'>'+(n?n+' min':'Off')+'</option>').join('')
  const awaiting=!!data.board.thirsty
  const hint=rest?'Local time. Leaf jumps for 15 seconds. Tap to dismiss.':'Local time. Tap the question on Leaf after you drink.'
  const saveId=rest?'save-breaks':'save-water'
  const tryId=rest?'try-break':'show-question'
  show(rest?'breaks':'drinks',rest?'Break reminders':'Drink water',rest?'bell':'drink',
    '<label class="setting">Every<select id="every">'+options+'</select></label>'+
    '<div class="flex"><label class="setting">From '+hours('from',0,23,start)+'</label><label class="setting">To '+hours('to',1,24,end)+'</label></div>'+
    '<p>'+hint+'</p>'+
    '<button class="primary" id="'+saveId+'">Save</button>'+
    '<button class="secondary" id="'+tryId+'">'+(rest?'Try on Leaf':awaiting?'I drank':'Remind me now')+'</button>')
  $('#'+tryId).onclick=async()=>{
    const ok=rest?await act('special',9):await act(awaiting?'drink':'remind')
    if(ok)sheet.close()
  }
  $('#'+saveId).onclick=async()=>{
    const open=Number($('#from').value),close=Number($('#to').value),every=Number($('#every').value)
    if(open>=close)return message('Choose an end time later that day.')
    if(await act(rest?'breaks':'water',every*10000+open*100+close)){
      sheet.close()
      setTimeout(()=>message(every?(rest?'Break':'Water')+' reminders saved':'New reminders off'),100)
    }
  }
}
function routineLabels(){
  const b=data?.board
  const waiting=live()&&!!b.thirsty, action=b?.action||0
  if(!b)return
  const left=Math.max(0,60-Math.floor((b.age+age()+(b.lag||0))/1000))
  $('#breathe span').textContent=action===6?'End · '+left+'s':'Breathe'
  $('#breathe').classList.toggle('engaged',action===6)
  $('#garden span').textContent=action===7?'Home':'Garden'
  $('#garden').classList.toggle('engaged',action===7)
  $('#garden b').textContent=b.flowers?String(b.flowers):''
  $('#garden b').hidden=!b.flowers
  $('#drink span').textContent='Drink'
  $('#drink').classList.toggle('engaged',!!b.water&&b.water>=10000)
  $('#drink').setAttribute('aria-label','Water reminders')
  $('#breaks').classList.toggle('engaged',b.breaks>=10000)
  if(action===9)$('#pet').setAttribute('aria-label','Hey, take a break! Tap to dismiss.')
  else if(waiting)$('#pet').setAttribute('aria-label','Did you drink water? Tap to confirm.')
  if(tab==='breathe'&&action===6)sheet.close()
}
$('#breathe').onclick=()=>{
  if(!live())return message('Connect Leaf first.')
  if(data.board.thirsty)return message('Tap the question after drinking.')
  if(data.board.action===6)return act('act',0)
  show('breathe','Breathe','breathe','<p>One minute with Leaf. Breathe in as the ring expands for four seconds and out as it settles for six.</p><button class="primary" id="begin-breath">Start</button>')
  $('#begin-breath').onclick=()=>act('special',6)
}
$('#drink').onclick=()=>reminderSettings(false)
$('#breaks').onclick=()=>reminderSettings(true)
$('#garden').onclick=async()=>{
  if(!live())return message('Connect Leaf first.')
  if(data.board.thirsty)return message('Tap the question after drinking.')
  if(data.board.action===7)return act('act',0)
  if(await act('special',7)){
    const n=data.board.flowers||0
    message(n?n+(n===1?' flower today':' flowers today'):'Finish a timer to grow a flower.')
  }
}

let pairingNow=false
function showLanding(visible){
  token=visible?'':'native'
  document.body.classList.toggle('seeking',visible)
  $('.onboarding').hidden=!visible
  if(visible){
    data=null
    $('#notice').hidden=true
    $('#pet').setAttribute('aria-label','Pet Leaf')
    $('#pet').classList.remove('dark')
  }
}
async function unpair(){
  directArea=null
  await app.call('forget')
  if(sheet.open)sheet.close()
  showLanding(true)
}
function addForget(){
  const b=document.createElement('button')
  b.className='text'
  b.textContent='Forget this Leaf'
  b.onclick=()=>{
    show('forget','Forget Leaf?','sprout','<p>Scan the code to pair again. Your timer and calendar stay on Leaf.</p><button class="primary" id="forget">Forget</button>')
    $('#forget').onclick=unpair
  }
  panel.append(b)
}
function reconnect(){
  show('retry','Reconnect','sprout','<p>Join the same Wi-Fi as Leaf. If the address changed, scan a fresh code.</p><button class="primary" id="retry">Scan code</button><button class="secondary" id="paste">Use pairing link</button>')
  $('#retry').onclick=scan
  $('#paste').onclick=manual
  addForget()
}
async function finishPairing(result){
  directArea=null
  if(result.cancelled)return
  if(!result.paired){
    message(result.invalid?'Scan Leaf’s website code or paste its full link.':
      result.permission?'Allow camera access or paste the pairing link.':'Check the Wi-Fi connection and try again.')
    return
  }
  if(sheet.open)sheet.close()
  showLanding(false)
  update(result.state,++serial)
  if(data?.board.pairing)await act('close')
  if(data?.direct)syncPhone()
}
async function pairApp(method,payload){
  if(pairingNow)return
  pairingNow=true
  $('#scan').disabled=true
  try{await finishPairing(await app.call(method,payload))}
  catch{message('Unable to pair. Please try again.')}
  finally{pairingNow=false;$('#scan').disabled=false}
}
function scan(){pairApp('scan')}
function manual(){
  show('link','Pairing link','sprout','<p>On your Mac, choose Pair a phone and copy the private link.</p><input type="password" id="address" autocomplete="off" autocapitalize="off" placeholder="Paste link" aria-label="Pairing link"><button id="join" class="primary">Pair</button>')
  $('#join').onclick=()=>pairApp('link',{url:$('#address').value.trim()})
}

async function boot(){
  animate().catch(()=>{ $('canvas').style.background='center/contain no-repeat url(/icon.png)' })
  if(app){
    document.body.classList.add('native')
    $('#scan').onclick=scan
    $('#manual').onclick=manual
    const saved=await app.call('saved')
    showLanding(!saved.paired)
  }
  if(local&&!app){
    try {token=(await (await fetch('/local')).json()).token}catch{}
  }
  await poll()
  if(fragment==='pair'&&local)pair()
  if(fragment==='calendar'&&local&&data)calendar()
  if(!local&&data?.board.pairing)await act('close')
  if(data?.direct)syncPhone()
  setInterval(syncPhone,900000)
  setInterval(poll,2000)
  setInterval(()=>{if(!document.hidden)labels()},250)
  document.addEventListener('visibilitychange',poll)
}
boot()

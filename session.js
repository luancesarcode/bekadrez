// Arquivo local. Cada lance substitui a versão anterior da mesma partida.
let gameId=null
const prefix='casa32.game.'
function recordGame(){
 try{
  if(!game.history().length){
   if(gameId)localStorage.removeItem(gameId)
   gameId=null
   return
  }
  if(!gameId)gameId=prefix+Date.now()
  game.setHeader('Event','Bekadrez')
  game.setHeader('Date',new Date(+gameId.slice(prefix.length)).toISOString().slice(0,10).replaceAll('-','.'))
  game.setHeader('White','Jogador')
  game.setHeader('Black','Bekadrez USB v'+version)
  game.setHeader('Result',game.isCheckmate()?(game.turn()==='w'?'0-1':'1-0'):game.isDraw()?'1/2-1/2':'*')
  localStorage.setItem(gameId,game.pgn())
 }catch{ $('engine').textContent='Falha ao salvar PGN' }
}
$('archive').onclick=()=>{
 const keys=Object.keys(localStorage).filter(k=>k.startsWith(prefix)).sort().reverse()
 show('<h3>Partidas salvas</h3><p>'+keys.length+' neste navegador, incluindo partidas incompletas.</p><button id="all">Baixar todas em PGN</button><div id="games" style="overflow:auto;max-height:48vh"></div>')
 function download(ids){
  const a=document.createElement('a')
  a.href=URL.createObjectURL(new Blob([ids.map(k=>localStorage.getItem(k)).join('\n\n')+'\n'],{type:'application/x-chess-pgn'}))
  a.download='bekadrez-'+ids.length+'-partidas.pgn'
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),1000)
 }
 $('all').disabled=!keys.length
 $('all').onclick=()=>download(keys)
 for(const key of keys){
  const button=document.createElement('button')
  button.textContent=new Date(+key.slice(prefix.length)).toLocaleString('pt-BR')+' ↓ PGN'
  button.onclick=()=>download([key])
  $('games').append(button)
 }
}

let version,port,reader,usbReady=false,seq=0,deadline,pending,ram
function cancelReply(){
 clearTimeout(deadline)
 pending=null
}
async function send(text){
 const writer=port.writable.getWriter()
 try{await writer.write(new TextEncoder().encode(text+'\n'))}
 finally{writer.releaseLock()}
}
function requestMove(){
 const moves=game.moves({verbose:true})
 const lines=moves.map(m=>{
  game.move(m)
  const line=m.lan+' '+(game.isCheckmate()?'M':game.isDraw()?'D':'N')+(Number(version)>=3?'':' '+game.fen().split(' ')[0])
  game.undo()
  return line
 })
 pending={id:++seq,moves}
 deadline=setTimeout(()=>disconnect('Sem resposta do motor.'),6000)
 const start=version!=='1'?['GO',seq,game.history().length,game.fen().split(' ')[0]].join(' '):'GO '+seq
 send([start,...lines,'END'].join('\n')).catch(()=>disconnect('Falha no envio.'))
}
function receive(line){
 const [type,id,arg,block]=line.trim().split(' ')
 if(type==='CASA32'&&['1','2','3','4'].includes(id)){
  if(usbReady||!port)return
  version=id
  $('rating').textContent=id==='4'?'v4 · 1752 interno':id==='3'?'v3 · 1558 interno':id==='2'?'v2 · 1446 interno':'v1 · 1000 base'
  usbReady=true
  ram=arg+' bytes livres · maior bloco '+block+' bytes'
  $('device').textContent='● ESP32 conectado'
  $('engine').textContent='Bekadrez USB'
  render()
  if(computer())timer=setTimeout(reply,REPLY_DELAY_MS)
 }
 if(type==='BEST'&&pending&&pending.id===Number(id)&&computer()){
  const m=pending.moves.find(m=>m.lan===arg)
  if(!m)return disconnect('O ESP32 retornou um lance inválido.')
  cancelReply()
  if(Number(version)>=3&&Number.isFinite(+block))$('engine').textContent='v'+version+' · rede '+(+block/1000).toFixed(1)+' ms'
  play(m)
 }
}
async function disconnect(reason){
 const old=port
 if(!old)return
 port=null
 usbReady=false
 $('rating').textContent='Ratings internos'
 clearTimeout(timer)
 selected=''
 if(modal.open)modal.close()
 cancelReply()
 $('device').textContent='ESP32 offline'
 $('engine').textContent='USB offline'
 render()
 try{await reader?.cancel()}catch{}
 try{await old.close()}catch{}
 if(reason)show('<h3>ESP32 offline</h3>'+reason+' Reconecte para continuar.')

}
async function connect(){
 modal.close()
 try{
  const link=await navigator.serial.requestPort()
  await link.open({baudRate:115200})
  port=link
  await link.setSignals({dataTerminalReady:false,requestToSend:true})
  await new Promise(resolve=>setTimeout(resolve,200))
  await link.setSignals({requestToSend:false})
  $('device').textContent='Conectando…'
  reader=link.readable.getReader()
  const stream=reader
  const decoder=new TextDecoder()
  let buffer=''
  async function listen(){
   try{
    while(port===link){
     const {value,done}=await stream.read()
     if(done)break
     buffer+=decoder.decode(value,{stream:true})
     const lines=buffer.split('\n')
     buffer=lines.pop().slice(-256)
     if(port===link)lines.forEach(receive)
    }
   }catch{}finally{
    stream.releaseLock()
    if(port===link)disconnect('Conexão interrompida.')
   }
  }
  listen()
  for(let i=0;i<8&&!usbReady&&port===link;i++){
   await send('HELLO')
   await new Promise(resolve=>setTimeout(resolve,500))
  }
  if(!usbReady&&port===link)disconnect('Firmware Bekadrez não identificado.')
 }catch(e){
  if(port)disconnect('Falha na conexão.')
  else if(e.name!=='NotFoundError')show('<h3>USB indisponível</h3>Verifique as permissões da porta e feche outros monitores seriais.')
 }
}
$('device').onclick=$('chip').onclick=()=>{
 if(!navigator.serial)return show('<h3>USB indisponível</h3>Use um navegador com suporte a Web Serial e abra o site por HTTPS.')
 show('<h3>ESP32</h3><p>'+(usbReady?ram:'Selecione a porta CP2102 com firmware Bekadrez. O ESP32 escolherá os lances das pretas.')+'</p><button id="link">'+(port?'Desconectar':'Conectar USB')+'</button>')
 $('link').onclick=port?()=>{modal.close();disconnect()}:connect
}

render()

$('rating').onclick=()=>show(`<h3>Rating interno · Bekadrez</h3>
<div class="ranking"><div><b>1. Bekadrez v4</b><strong>1752</strong></div>
<div><b>2. Bekadrez v3</b><strong>1558</strong></div>
<div><b>3. Bekadrez v2</b><strong>1446</strong></div>
<div><b>4. Bekadrez v1</b><strong>1000</strong></div></div>
<p>Escala local contra a v1, fixada em 1000. Os pontos não equivalem ao Lichess ou à FIDE.</p>
<p><b>v4 contra v3 · 1.000 partidas no PC</b><br>613 vitórias · 117 empates · 270 derrotas</p>
<a href="bench/v4-v3.pgn" download>Baixar PGN v4 × v3</a> · <a href="bench/v4-v1.pgn" download>v4 × v1</a>`)

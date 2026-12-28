const REPLY_DELAY_MS=1000
const $=id=>document.getElementById(id)
const paths={
 grid:'M3 3h18v18H3z M3 12h18 M12 3v18 M3 3h9v9H3z M12 12h9v9h-9z',
 cpu:'M5 5h14v14H5z M9 9h6v6H9z M9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3M19 9h3m-3 6h3',
 settings:'M2 7h5m4 0h11M2 17h11m4 0h5M7 7a2 2 0 1 0 4 0a2 2 0 1 0-4 0M13 17a2 2 0 1 0 4 0a2 2 0 1 0-4 0',
 play:'M6 3l14 9-14 9z',plus:'M4 12h16M12 4v16',
 history:'M3 4v6h6M3 10a9 9 0 1 1 1 7M12 7v6l4 2',
 save:'M12 3v12m-5-5 5 5 5-5M4 16v5h16v-5',
 undo:'M9 5l-6 6 6 6M3 11h11q7 0 7 8',
 flip:'M3 8h17l-4-4M21 16H4l4 4',
 list:'M4 5h1m4 0h11M4 12h1m4 0h11M4 19h1m4 0h11'
}
const icon=name=>'<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="'+paths[name]+'"/></svg>'
document.querySelectorAll('[data-i]').forEach(el=>el.insertAdjacentHTML('afterbegin',icon(el.dataset.i)))
const game=new exports.Chess(), modal=document.querySelector('dialog')
let selected='', flipped=false, coords=true, timer, hints=true
function show(html){
 $('content').innerHTML=html
 modal.showModal()
}
function computer(){return game.turn()==='b' && !game.isGameOver()}
function render(){
 const history=game.history({verbose:true}),last=history.at(-1)
 const options=selected?game.moves({square:selected,verbose:true}):[]
 const turn=game.turn(), side=turn==='w'?'Brancas':'Pretas'
 const state=game.isCheckmate()?'Xeque-mate · '+(turn==='w'?'pretas':'brancas')+' vencem':game.isDraw()?'Empate':!usbReady?'Conecte o ESP32':computer()?'Calculando…':game.inCheck()?'Xeque':'Vez das '+side.toLowerCase()
 $('status').textContent=state
 $('board').inert=!usbReady
 $('reset').innerHTML=usbReady?icon('plus')+'Nova partida':icon('cpu')+'Conectar ESP32'
 for(const c of ['w','b']) $(c+'c').textContent=c===turn?state:''
 $('board').replaceChildren()
 for(let i=0;i<64;i++){
  const j=flipped?63-i:i, x=j%8,y=Math.floor(j/8)
  const sq='abcdefgh'[x]+(8-y),p=game.get(sq),btn=document.createElement('button')
  btn.className=[(x+y)%2?'dark':'',last&&[last.from,last.to].includes(sq)?'last':'',selected===sq?'picked':'',hints&&options.some(m=>m.to===sq)?'dot':''].join(' ')
  btn.setAttribute('aria-label',sq)
  btn.innerHTML=(p?'<img draggable="false" alt="" src="assets/classic/'+p.color+p.type+'.svg">':'')+
   (coords&&i%8===0?'<em>'+sq[1]+'</em>':'')+(coords&&i>=56?'<b>'+sq[0]+'</b>':'')
  btn.onclick=()=>choose(sq,options)
  $('board').append(btn)
 }
 $('moves').innerHTML=history.length?'':'<div class="empty">'+icon('list')+'Nenhum lance ainda</div>'
 for(let i=0;i<history.length;i+=2) $('moves').insertAdjacentHTML('beforeend','<div class="row"><small>'+(i/2+1)+'.</small><span>'+history[i].san+'</span><span>'+(history[i+1]?.san||'')+'</span></div>')
 $('moves').scrollTop=$('moves').scrollHeight
 $('undo').disabled=$('save').disabled=!last
}
function choose(sq,options){
 if(!usbReady||computer()||game.isGameOver())return
 const moves=options.filter(m=>m.to===sq)
 if(moves.length>1){
  show('<h3>Promover peão</h3><div class="actions">'+moves.map(m=>'<button id="'+m.promotion+'"><img width="34" src="assets/classic/'+m.color+m.promotion+'.svg"></button>').join('')+'</div>')
  moves.forEach(m=>$(m.promotion).onclick=()=>{modal.close();play(m)})
 }else if(moves.length)play(moves[0])
 else{
  selected=selected!==sq&&game.get(sq)?.color===game.turn()?sq:''
  render()
 }
}
function reply(){
 if(usbReady&&computer()&&!pending)requestMove()
}
function play(move){
 game.move(move)
 recordGame()
 selected=''
 render()
 if(computer())timer=setTimeout(reply,REPLY_DELAY_MS)
}
$('undo').onclick=()=>{
 clearTimeout(timer)
 cancelReply()
 game.undo()
 if(computer())game.undo()
 recordGame()
 selected=''
 render()
}
$('flip').onclick=()=>{flipped=!flipped;render()}
$('reset').onclick=()=>{
 if(!usbReady)return $('device').click()
 if(game.history().length&&!confirm('Encerrar a partida atual e começar outra?'))return
 clearTimeout(timer)
 cancelReply()
 game.reset()
 gameId=null
 selected=''
 render()
}
$('save').onclick=()=>{
 const link=document.createElement('a')
 link.href=URL.createObjectURL(new Blob([game.pgn()],{type:'application/x-chess-pgn'}))
 link.download='bekadrez.pgn'
 link.click()
 setTimeout(()=>URL.revokeObjectURL(link.href),1000)
}
$('home').onclick=()=>$('board').scrollIntoView({block:'center'})
$('settings').onclick=()=>{
 show('<h3>Ajustes do tabuleiro</h3><label><input type="checkbox" id="labels"> Mostrar coordenadas</label><br><label><input type="checkbox" id="tips"> Destacar destinos possíveis</label>')
 $('labels').checked=coords
 $('tips').checked=hints
 $('labels').onchange=e=>{coords=e.target.checked;render()}
 $('tips').onchange=e=>{hints=e.target.checked;render()}
}

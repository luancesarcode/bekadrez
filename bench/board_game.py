"""Partida real por USB, v3 no PC contra v4 na placa."""
import chess,chess.pgn,serial,time,ctypes,random
engine=ctypes.CDLL('./bench/arena.so')
engine.add.argtypes=[ctypes.c_char_p,ctypes.c_char,ctypes.c_char_p,ctypes.c_int]
engine.pick.argtypes=[ctypes.c_uint,ctypes.c_int]
b=chess.Board()
rng=random.Random(32)
with serial.Serial('/dev/ttyUSB0',115200,timeout=4) as port:
    port.dtr=False
    port.rts=True
    time.sleep(.2)
    port.rts=False
    time.sleep(1.5)
    port.reset_input_buffer()
    port.write(b'HELLO\n')
    assert port.readline().startswith(b'CASA32 4 ')
    while not b.is_game_over() and b.ply()<240:
        lines=[f'GO {b.ply()} {b.ply()} {b.board_fen()}']
        moves=list(b.legal_moves)
        if b.turn:engine.start(3,b.board_fen().encode())
        for m in moves:
            b.push(m)
            flag='M' if b.is_checkmate() else 'D' if b.is_game_over() or b.is_repetition(3) or b.halfmove_clock>=100 else 'N'
            b.pop()
            if b.turn:engine.add(m.uci().encode(),flag.encode(),None,1)
            else:lines.append(f'{m.uci()} {flag}')
        if b.turn:b.push(moves[engine.pick(rng.getrandbits(32),b.ply())])
        else:
            port.write(('\n'.join(lines)+'\nEND\n').encode())
            reply=port.readline().decode().split()
            assert reply[:2]==['BEST',str(b.ply())]
            b.push_uci(reply[2])
        if b.is_repetition(3) or b.halfmove_clock>=100:break
g=chess.pgn.Game.from_board(b)
g.headers.update(Event='Bekadrez USB',White='Bekadrez v3 PC',Black='Bekadrez v4 ESP32',Result=b.result(claim_draw=True))
with open('bench/placa.pgn','w') as f:print(g,file=f)
print(g)

"""Compara a placa com o código C++ da arena sem a aleatoriedade de abertura."""
import chess, chess.pgn, serial, time, ctypes, statistics, sys, json
engine = ctypes.CDLL('./bench/arena.so')
engine.add.argtypes=[ctypes.c_char_p,ctypes.c_char,ctypes.c_char_p,ctypes.c_int]
version=int(sys.argv[1])
def response(prefix):
    deadline=time.monotonic()+6
    while time.monotonic()<deadline:
        s=port.readline().decode('utf-8','replace').strip()
        if s.startswith(prefix):return s.split()
    raise TimeoutError(prefix)
def positions():
    with open('bench/classic.pgn') as f:
        for i in range(80):
            g=chess.pgn.read_game(f)
            b=g.board()
            for m in g.mainline_moves():
                b.push(m)
                if b.ply()==17+i%22*2 and not b.is_game_over():
                    yield b
                    break
    for fen in ['4k3/8/8/8/3Pp3/8/8/4K3 b - d3 0 32','4k3/8/8/8/8/8/p7/4K3 b - - 0 32','r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 32']:
        yield chess.Board(fen)
with serial.Serial(sys.argv[2] if len(sys.argv)>2 else '/dev/ttyUSB0',115200,timeout=.35) as port:
    port.dtr=False
    port.rts=True
    time.sleep(.2)
    port.rts=False
    time.sleep(1.5)
    port.write(b'HELLO\n')
    info=response('CASA32 ')
    print(info,flush=True)
    assert info[1]==('3' if version==3 else '4')
    results=[]
    for i,b in enumerate(positions(),1):
        msg=[f'GO {i} {b.ply()} {b.board_fen()}']
        moves=list(b.legal_moves)
        engine.start(version,b.board_fen().encode())
        for m in moves:
            b.push(m)
            flag='M' if b.is_checkmate() else 'D' if b.is_game_over() or b.is_repetition(3) or b.halfmove_clock>=100 else 'N'
            b.pop()
            engine.add(m.uci().encode(),flag.encode(),None,1)
            msg.append(f'{m.uci()} {flag}')
        expected=moves[engine.pick(32,b.ply())].uci()
        start=time.monotonic()
        port.write(('\n'.join(msg)+'\nEND\n').encode())
        ans=response(f'BEST {i} ')
        elapsed=1000*(time.monotonic()-start)
        assert b.parse_uci(ans[2]) in moves
        results.append(dict(fen=b.fen(),usb=ans[2],cpu=expected,network_us=int(ans[3]),ms=round(elapsed,2)))
    print(len(results),sum(r['cpu']==r['usb'] for r in results),'iguais')
    for key in ['network_us','ms']:
        times=[r[key] for r in results]
        print(key,'mediana',statistics.median(times),'max',max(times))
    with open(f'bench/usb-{info[1]}.json','w') as f:json.dump(dict(info=info,tests=results),f,indent=2)

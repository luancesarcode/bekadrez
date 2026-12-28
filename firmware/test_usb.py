"""Teste da placa real: handshake, memória, posição inicial após e4 e mate."""
import sys, time, chess, serial

def wait_line(prefix):
    end=time.monotonic()+5
    while time.monotonic()<end:
        line=port.readline().decode(errors='replace').strip()
        if line.startswith(prefix):
            print(line)
            return line
    raise TimeoutError(prefix)

with serial.Serial(sys.argv[1] if len(sys.argv)>1 else '/dev/ttyUSB0',115200,timeout=.4) as port:
    port.dtr=False
    port.rts=True
    time.sleep(.2)
    port.rts=False
    time.sleep(2)
    port.write(b'HELLO\n')
    wait_line('CASA32 4 ')
    for i,moves in enumerate(['e4','f3 e5 g4'],1):
        b=chess.Board()
        for move in moves.split():
            b.push_san(move)
        lines=[f'GO {i} {b.ply()} {b.board_fen()}']
        for move in list(b.legal_moves):
            b.push(move)
            result='M' if b.is_checkmate() else 'D' if b.is_game_over() else 'N'
            lines.append(f'{move.uci()} {result}')
            b.pop()
        port.write(('\n'.join(lines)+'\nEND\n').encode())
        best=wait_line(f'BEST {i} ').split()[2]
        b.push_uci(best)
        if i==2: assert b.is_checkmate()

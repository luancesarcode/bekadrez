import chess,random,ctypes,subprocess
subprocess.run(['g++','-O3','-shared','-fPIC','bench/check.cpp','-o','bench/check.so'],check=True)
check=ctypes.CDLL('./bench/check.so').check
rng=random.Random(42)
count=0
for fen in ['r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1','4k3/P7/8/3pP3/8/8/8/4K3 w - d6 0 1']+[chess.STARTING_FEN]*20:
    b=chess.Board(fen)
    for _ in range(100):
        before=b.board_fen().encode()
        moves=list(b.legal_moves)
        if not moves:break
        for m in moves:
            b.push(m)
            assert check(before,m.uci().encode(),b.board_fen().encode()),(before,m)
            count+=1
            b.pop()
        b.push(rng.choice(moves))
print(count,'posições conferidas')

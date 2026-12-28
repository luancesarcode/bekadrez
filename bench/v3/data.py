import numpy as np,chess.pgn,ctypes,subprocess
from multiprocessing import Pool
subprocess.run(['g++','-O3','-shared','-fPIC','train/features.cpp','-o','train/features.so'],check=True)
encode=ctypes.CDLL('./train/features.so').encode
encode.restype=ctypes.c_bool

def examples(text):
    import io
    g=chess.pgn.read_game(io.StringIO('[Event '+text))
    b=g.board()
    rows=[]
    for node in g.mainline():
        if not node.comment:
            moves=list(b.legal_moves)
            if 1<len(moves)<=64:
                x=np.zeros((len(moves),64),'f')
                fen=b.board_fen().encode()
                for i,m in enumerate(moves):
                    b.push(m)
                    if not encode(fen if not i else None,m.uci().encode(),b.board_fen().encode(),ctypes.c_void_p(x[i].ctypes.data)):raise ValueError(m)
                    b.pop()
                rows.append((x,moves.index(node.move)))
        b.push(node.move)
    return rows
with Pool(7) as pool:
    games=pool.map(examples,(open('train/policy.pgn').read()+open('train/advanced.pgn').read()).split('[Event ')[1:])
rows=sum(games,[])
np.savez('train/examples.npz',X=np.concatenate([x for x,y in rows]),Y=[y for x,y in rows],N=[len(x) for x,y in rows],cut=sum(map(len,games[:-90])))

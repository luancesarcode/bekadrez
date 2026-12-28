import chess,chess.pgn,ctypes,random,sys,math
from multiprocessing import Pool
lib=ctypes.CDLL('./bench/arena.so')
lib.add.argtypes=[ctypes.c_char_p,ctypes.c_char,ctypes.c_char_p,ctypes.c_int]
lib.pick.argtypes=[ctypes.c_uint,ctypes.c_int]
A,B=map(int,sys.argv[1:3])
paircount=int(sys.argv[3])
openings=open('bench/openings.txt').read().splitlines()
def match(i):
    rng=random.Random(int(sys.argv[5])+i//2)
    white=i%2==0
    b=chess.Board()
    if 'classic' in sys.argv:
        for san in openings[i//2%len(openings)].split():b.push_san(san)
    else:
        for _ in range(6):b.push(rng.choice(list(b.legal_moves)))
    while not b.is_game_over() and b.ply()<240:
        moves=list(b.legal_moves)
        who=A if b.turn==white else B
        lib.start(who,b.board_fen().encode())
        for m in moves:
            b.push(m)
            flag=b'M' if b.is_checkmate() else b'D' if b.is_stalemate() or b.is_insufficient_material() or b.is_repetition(3) or b.halfmove_clock>=100 else b'N'
            lib.add(m.uci().encode(),flag,b.board_fen().encode() if who==1 else None,1 if not b.turn else -1)
            b.pop()
        b.push(moves[lib.pick(rng.getrandbits(32),b.ply())])
        if b.is_repetition(3) or b.halfmove_clock>=100:break
    outcome=b.outcome()
    winner=outcome.winner if outcome else None
    g=chess.pgn.Game.from_board(b)
    names=[{1:'Bekadrez v1',3:'Bekadrez v3',8:'Bekadrez v4'}.get(v,f'Experimento {v}') for v in (A,B)]
    if not white:names.reverse()
    g.headers.update(Event='Bekadrez CPU',Round=str(i+1),White=names[0],Black=names[1],Result=b.result() if outcome else '1/2-1/2',Termination=outcome.termination.name if outcome else 'limit/repetition')
    return (.5 if winner is None else int(winner==white)),str(g)
if __name__=='__main__':
    points=[]
    with Pool(8) as pool,open(sys.argv[4],'w') as f:
        for p,g in pool.imap(match,range(2*paircount)):
            points.append(p)
            print(g,file=f,end='\n\n',flush=True)
    s=sum(points)/len(points)
    print(A,B,points.count(1),points.count(.5),points.count(0),s,400*math.log10(s/(1-s)) if 0<s<1 else 'extreme')

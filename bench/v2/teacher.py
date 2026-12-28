import chess, chess.engine, chess.pgn, random, sys
from multiprocessing import Pool

def generate(i):
    rng=random.Random(1200+i)
    b=chess.Board()
    g=chess.pgn.Game()
    g.headers.update(Event='Bekadrez policy',Round=str(i+1),White='Stockfish 15.1 mix',Black='Stockfish 15.1 mix')
    n=g
    engine=chess.engine.SimpleEngine.popen_uci(sys.argv[1])
    engine.configure({'Use NNUE':False,'Hash':8})
    try:
        for ply in range(120):
            if b.is_game_over():break
            noise=rng.random() < (.35 if ply<10 else .08)
            m=rng.choice(list(b.legal_moves)) if noise else engine.play(b,chess.engine.Limit(nodes=1600)).move
            b.push(m)
            n=n.add_variation(m)
            if noise:n.comment='skip'
        g.headers['Result']=b.result()
        return str(g)
    finally:engine.quit()

if __name__=='__main__':
    with Pool(6) as pool,open('train/policy.pgn','w') as f:
        for g in pool.imap(generate,range(260)): print(g,file=f,end='\n\n',flush=True)

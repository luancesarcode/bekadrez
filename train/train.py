"""Treino local de avaliação posicional. Executar a partir da raiz."""
from pathlib import Path
import chess, chess.pgn, random, numpy as np, argparse
args=argparse.ArgumentParser()
args.add_argument('--games',type=int,default=160)
args.add_argument('--pgn',type=Path)
args.add_argument('--seed',type=int,default=32)
a=args.parse_args()
random.seed(a.seed)
rng=np.random.default_rng(a.seed)
values=[0,1,3.2,3.3,5,9,0]
def score(b):
    total=0
    for sq,p in b.piece_map().items():
        x,y=sq%8,sq//8 if p.color else 7-sq//8
        center=7-abs(x-3.5)-abs(y-3.5)
        t=p.piece_type
        bonus=[0,.055*y+.02*center,.065*center,.04*center,.01*y,.01*center,-.045*center][t]
        total+=(values[t]+bonus)*(1 if p.color else -1)
    return total

def generate():
    b=chess.Board()
    while not b.is_game_over() and b.ply()<140:
        moves=list(b.legal_moves)
        def priority(m):
            gain=values[b.piece_type_at(m.to_square) or 0]+values[m.promotion or 0]
            cost=values[b.piece_type_at(m.from_square)] if b.is_attacked_by(not b.turn,m.to_square) else 0
            return gain-cost+random.random()*2+.4*b.gives_check(m)
        b.push(random.choice(moves) if random.random()<.23 else max(moves,key=priority))
    g=chess.pgn.Game.from_board(b)
    g.headers.update(Event='Bekadrez treino',White='Gerador A',Black='Gerador B')
    return g

path=a.pgn or Path(f'train/treino-{a.seed}-{a.games}.pgn')
if not path.exists() and not a.pgn:
    with path.open('x') as f:
        for i in range(a.games):
            print(generate(),file=f,end='\n\n')
xs,ys,ends=[],[],[]
with path.open() as f:
    count=0
    while (g:=chess.pgn.read_game(f)):
        if g.errors: raise ValueError(g.errors)
        count+=1
        b=g.board()
        for m in g.mainline_moves():
            b.push(m)
            if b.ply()%2:continue
            s=score(b)
            for pos,target in [(b,s),(b.mirror(),-s)]:
                row=np.zeros(768,np.float32)
                for sq,p in pos.piece_map().items():
                    row[64*(p.piece_type-1+6*int(not p.color))+sq]=1
                xs.append(row)
                ys.append(target)
        ends.append(len(xs))
if count<2:raise ValueError('Use pelo menos duas partidas')
cut=ends[max(1,int(count*.9))-1]
if not 0<cut<len(xs):raise ValueError("Use partidas com pelo menos dois meios-lances em cada grupo")
X=np.array(xs)
Y=np.array(ys,np.float32)
# Inicialização com material. A rede aprende correções posicionais.
W=rng.normal(0,.04,(768,16)).astype('f')
V=rng.normal(0,.08,16).astype('f')
base=np.repeat(values[1:]+[-v for v in values[1:]],64).astype('f')
Y-=X@base
def mae():
    return np.abs(np.maximum(0,X[cut:]@W)@V-Y[cut:]).mean()
print(count,'partidas',len(X),'amostras. MAE inicial',mae())
for epoch in range(30):
    for ids in np.array_split(rng.permutation(cut),max(1,cut//128)):
        x=X[ids]
        h=np.maximum(0,x@W)
        e=(h@V-Y[ids])*.025/len(ids)
        W-=x.T@((e[:,None]*V)*(h>0))
        V-=h.T@e
print('MAE final',mae())
with open('firmware/src/model.h','w') as out:
    for name,data in [('material',base),('hidden',W),('outputWeights',V)]:
        print('static const float '+name+'[]={'+','.join(f'{v:.8g}' for v in data.flat)+'};',file=out)

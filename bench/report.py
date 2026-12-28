"""Diferença logística de rating. Reamostragem por pares de abertura."""
import re,sys,numpy as np
for path in sys.argv[1:]:
    scores=[]
    for game in open(path).read().split('[Event ')[1:]:
        outcome=re.search(r'\[Result "(.*?)"\]',game)[1]
        score={'1-0':1,'0-1':0,'1/2-1/2':.5}[outcome]
        scores.append(1-score if len(scores)%2 else score)
    pairs=np.array(scores).reshape(-1,2).mean(axis=1)
    samples=np.random.default_rng(32).choice(pairs,(10000,len(pairs))).mean(1)
    p=np.array([np.mean(scores),*np.quantile(samples,[.025,.975])])
    print(path,scores.count(1),scores.count(.5),scores.count(0),p,400*np.log10(p/(1-p)))
